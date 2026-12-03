/**
 * ida.c - Interference Detect-and-Avoid (IDA), the novel part of CTCC-DA.
 * The method is described in ida.h; this file is HAL-free and runs unchanged on
 * the STM32F407 and in tools/host_test.
 *
 * Speed: floorf/ceilf are library calls on a Cortex-M4F, so the hot loops use
 * the inline float<->int versions below (exact for |x| < 2^31). Hypothesis
 * scoring stops early when the hit count alone cannot beat the best score so
 * far (a conflict can only lower a score), which gives identical results.
 */
#include "ida.h"
#include <math.h>
#include <string.h>

void ida_default_cfg(ida_cfg_t *c)
{
  c->pmin_us = 25000.0f;
  c->pmax_us = 100000.0f;
  c->tol_us = 300.0f;
  c->listen0_us = 600.0f;
  c->tail_us = 30000.0f;
  c->lambda = 1.0f;
  c->min_hits = 6;
  c->miss_unlock = 6;
}

void ida_reset(ida_t *s) { memset(s, 0, sizeof(*s)); }

static inline float ffloor(float x) { float t = (float)(int32_t)x; return t > x ? t - 1.0f : t; }
static inline float fceil(float x)  { float t = (float)(int32_t)x; return t < x ? t + 1.0f : t; }

static inline float wrapP(float x, float P) { return x - P * ffloor(x / P + 0.5f); }

/* first arrival of the train (P, a0) at or after rel time x0 (all floats, same origin) */
static inline float next_arrival(float P, float a0, float x0)
{
  return a0 + fceil((x0 - a0) / P) * P;
}

float ida_first_arrival(const ida_avoid_t *a, uint32_t t, float lo, float hi)
{
  float best = hi + 1.0f;
  for (uint8_t i = 0; i < a->n; i++) {
    float d = (float)(int32_t)(t - a->anchor[i]);       /* t relative to anchor */
    float r = next_arrival(a->P[i], 0.0f, d + lo) - d;  /* relative to t */
    if (r <= hi && r < best) best = r;
  }
  return best;
}

int ida_explains(const ida_avoid_t *a, uint32_t t, uint32_t w, float tol)
{
  if (!a || a->n == 0) return 0;
  float lo = (float)w - tol;
  if (lo < 0.0f) lo = 0.0f;
  return ida_first_arrival(a, t, lo, (float)w + tol) <= (float)w + tol;
}

void ida_snapshot(const ida_t *s, ida_avoid_t *a)
{
  a->n = 0;
  for (int i = 0; i < IDA_MAXI; i++)
    if (s->L[i].locked) { a->P[a->n] = s->L[i].P; a->anchor[a->n] = s->L[i].anchor; a->n++; }
}

void ida_observe(ida_t *s, const ida_cfg_t *c, uint32_t t, int echo, uint32_t w, int track_echo)
{
  float end;
  uint8_t heard;
  if (echo && (float)w <= c->tail_us) { end = (float)w; heard = (uint8_t)!track_echo; }
  else { end = c->tail_us; heard = 0; }          /* time-out: listened the whole tail */

  uint8_t expl = 0;
  for (int i = 0; i < IDA_MAXI; i++) {
    ida_lock_t *L = &s->L[i];
    if (!L->locked) continue;
    float d = (float)(int32_t)(t - L->anchor);
    float a = next_arrival(L->P, 0.0f, d + c->listen0_us) - d;   /* predicted, rel. to t */
    if (heard && fabsf(a - end) <= c->tol_us) {
      /* hit: re-anchor on the measured arrival and nudge the period */
      float k = ffloor((d + end) / L->P + 0.5f);
      if (k >= 1.0f) L->P += 0.5f * (end - a) / k;
      L->anchor = t + (uint32_t)end;
      L->miss = 0;
      if (L->hits < 0xFFFF) L->hits++;
      expl = 1;
    } else if (a < end - c->tol_us) {
      /* the receiver listened through the predicted pulse and heard nothing
       * (or heard something later): the lock is wrong or the source stopped */
      if (++L->miss >= c->miss_unlock) { L->locked = 0; s->n_unlock++; }
    }
  }

  ida_obs_t *o = &s->o[s->head];
  o->t = t; o->end = (uint16_t)end; o->heard = heard; o->expl = expl;
  s->head = (uint8_t)((s->head + 1u) % IDA_NOBS);
  if (s->n < IDA_NOBS) s->n++;
  if (heard && !expl && s->nnew < 255) s->nnew++;
}

/* Score of the pulse train (P, a0): hits - lambda * conflicts. Returns early
 * with a score below `need` when the hits alone cannot reach it. */
static float score(const ida_t *s, const ida_cfg_t *c, const float *A, int m,
                   const float *To, float P, float a0, float need, int *hits_out)
{
  int hits = 0, conf = 0;
  for (int i = 0; i < m; i++)
    if (fabsf(wrapP(A[i] - a0, P)) <= c->tol_us) hits++;
  *hits_out = hits;
  if ((float)hits < need) return -1e9f;
  for (int k = 0; k < s->n; k++) {
    const ida_obs_t *o = &s->o[(s->head + IDA_NOBS - s->n + k) % IDA_NOBS];
    float clear_end = (float)o->end - (o->heard || o->expl ? c->tol_us : 0.0f);
    float a = next_arrival(P, a0, To[k] + c->listen0_us) - To[k];
    if (a < clear_end) conf++;
  }
  return (float)hits - c->lambda * (float)conf;
}

int ida_estimate(ida_t *s, const ida_cfg_t *c)
{
  int nlock = 0, slot = -1;
  for (int i = 0; i < IDA_MAXI; i++) { if (s->L[i].locked) nlock++; else if (slot < 0) slot = i; }
  if (slot < 0 || s->nnew < 3 || s->n < c->min_hits) return nlock;

  /* chronological copy, times relative to the newest trigger */
  float A[IDA_NOBS], To[IDA_NOBS];
  uint8_t idx[IDA_NOBS];
  int m = 0;
  const uint32_t ref = s->o[(s->head + IDA_NOBS - 1u) % IDA_NOBS].t;
  for (int k = 0; k < s->n; k++) {
    int j = (s->head + IDA_NOBS - s->n + k) % IDA_NOBS;
    const ida_obs_t *o = &s->o[j];
    To[k] = (float)(int32_t)(o->t - ref);
    if (o->heard && !o->expl) { A[m] = To[k] + (float)o->end; idx[m] = (uint8_t)j; m++; }
  }
  s->nnew = 0;
  if (m < c->min_hits) return nlock;

  /* pairwise hypothesis voting on the most recent arrivals */
  float bestS = -1e9f, bestP = 0.0f, bestA0 = 0.0f;
  int bestH = 0;
  int i0 = m > 8 ? m - 8 : 0;
  for (int i = i0; i < m - 1; i++) {
    for (int j = i + 1; j < m && j <= i + 2; j++) {
      float D = A[j] - A[i];
      if (D < c->pmin_us * 0.5f) continue;
      int nmin = (int)fceil(D / c->pmax_us), nmax = (int)ffloor(D / c->pmin_us);
      if (nmin < 1) nmin = 1;
      if (nmax > nmin + 60) nmax = nmin + 60;
      for (int n = nmin; n <= nmax; n++) {
        float P = D / (float)n;
        int h;
        float sc = score(s, c, A, m, To, P, A[i], bestS, &h);
        if (sc > bestS || (sc == bestS && P > bestP)) { bestS = sc; bestP = P; bestA0 = A[i]; bestH = h; }
      }
    }
  }
  if (bestH < c->min_hits || bestS < 0.67f * (float)bestH) return nlock;

  /* least-squares refinement on the hits: A = a + P * n */
  double sx = 0, sy = 0, sxx = 0, sxy = 0; int nh = 0; float last = -1e30f;
  for (int i = 0; i < m; i++) {
    if (fabsf(wrapP(A[i] - bestA0, bestP)) > c->tol_us) continue;
    double x = (double)ffloor((A[i] - bestA0) / bestP + 0.5f), y = A[i];
    sx += x; sy += y; sxx += x * x; sxy += x * y; nh++;
    if (A[i] > last) last = A[i];
    s->o[idx[i]].expl = 1;
  }
  double den = nh * sxx - sx * sx;
  float P = (den > 1e-9) ? (float)((nh * sxy - sx * sy) / den) : bestP;
  if (!(P > c->pmin_us * 0.9f && P < c->pmax_us * 1.1f)) P = bestP;

  ida_lock_t *L = &s->L[slot];
  L->P = P;
  L->anchor = ref + (uint32_t)(int32_t)lroundf(last);
  L->locked = 1; L->miss = 0; L->hits = (uint16_t)nh;
  s->n_lock++;
  return nlock + 1;
}
