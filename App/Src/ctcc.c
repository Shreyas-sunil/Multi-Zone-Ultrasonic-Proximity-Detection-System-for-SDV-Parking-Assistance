/**
 * ctcc.c - the novel CTCC / CTCC-DA ranging pipeline, plus the literature
 * baselines it is compared with (sequential, median-3, base paper, EERUF,
 * M-of-N, random trigger).
 *
 *   planner  : ctcc_plan_slot()    paired slots, chaotic offsets, detect-and-avoid
 *   filter   : ctcc_track_update() consistency test, gate, alpha-beta tracker, TTC
 *   baseline : baseline_update()   the comparison filters
 *
 * Idea and citations: ctcc.h (method) and ida.h (detect-and-avoid). No HAL.
 */
#include "ctcc.h"
#include <math.h>
#include <string.h>

/* Zones: 0 RL, 1 RCL, 2 RCR, 3 RR, 4 FL, 5 FR.  Report Step 1. */
const uint8_t ctcc_pairs[3][2] = { {0, 3}, {1, 4}, {2, 5} };

const char *const ctcc_result_name[] = {
  "NONE", "CAND", "CONF", "ACC", "REJ", "MISS", "LOST", "RAW"
};

const char *const ctcc_mode_name[CM_COUNT] = {
  "CTCC", "SEQ", "SEQ-M", "BASE", "CTCC-DA", "EERUF", "MofN", "RAND"
};

void ctcc_preset(ctcc_sched_cfg_t *sc, ctcc_track_cfg_t *tc, uint8_t mode)
{
  /*                       paired ofs            avoid boost flt          trk    */
  static const uint8_t T[CM_COUNT][6] = {
    /* CTCC     */ { 1, OFS_LOGISTIC,  0, 1, FLT_CTCC,    TRK_AB },
    /* SEQ      */ { 0, OFS_NONE,      0, 0, FLT_RAW,     TRK_AB },
    /* SEQ-M    */ { 0, OFS_NONE,      0, 0, FLT_MEDIAN3, TRK_AB },
    /* BASE     */ { 1, OFS_LOGISTIC,  0, 0, FLT_RAW,     TRK_AB },
    /* CTCC-DA  */ { 1, OFS_LOGISTIC,  1, 1, FLT_CTCC,    TRK_AB },
    /* EERUF    */ { 1, OFS_ALTERNATE, 0, 0, FLT_EERUF,   TRK_AB },
    /* M-of-N   */ { 1, OFS_LOGISTIC,  0, 0, FLT_MOFN,    TRK_AB },
    /* RAND     */ { 1, OFS_UNIFORM,   0, 0, FLT_RAW,     TRK_AB },
  };
  if (mode >= CM_COUNT) mode = CM_CTCC_DA;
  if (sc) {
    sc->mode = mode; sc->paired = T[mode][0]; sc->ofs = T[mode][1];
    sc->avoid = T[mode][2]; sc->boost_modes = T[mode][3];
    if (sc->avoid_hi_us <= 0.0f) sc->avoid_hi_us = 14900.0f;  /* 2.5 m + 300 us */
    if (sc->yield_p <= 0.0f) sc->yield_p = 1.0f;              /* yield rule off */
  }
  if (tc) {
    tc->mode = mode; tc->flt = T[mode][4]; tc->trk = T[mode][5];
    if (tc->kf_q <= 0.0f)     tc->kf_q = 0.02f;
    if (tc->kf_r <= 0.0f)     tc->kf_r = 0.005f;
    if (tc->kf_gamma <= 0.0f) tc->kf_gamma = 9.0f;
    if (tc->gate_min <= 0.0f) tc->gate_min = 0.02f;
    if (tc->gate_max <= 0.0f) tc->gate_max = 0.06f;
    if (tc->eeruf_tol <= 0.0f) tc->eeruf_tol = 0.03f;
    if (!tc->mofn_m) tc->mofn_m = 3;
    if (!tc->mofn_n || tc->mofn_n > 5) tc->mofn_n = 5;
    if (tc->mofn_tol <= 0.0f) tc->mofn_tol = 0.05f;
  }
}

/* ------------------------------------------------------------------ */
/* Step 2: chaotic sequences and offset generators                     */
/* ------------------------------------------------------------------ */

static uint32_t xs32(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }

static float seed01(ctcc_chaos_t *c)
{
  /* uniform in (0.05, 0.95): stays clear of the fixed points 0 and 1 */
  uint32_t v = c->rng ? c->rng(c->ctx) : xs32(&c->ps);
  return 0.05f + 0.9f * (float)(v >> 8) * (1.0f / 16777216.0f);
}

void ctcc_chaos_init(ctcc_chaos_t *c, uint32_t (*rng)(void *), void *ctx)
{
  memset(c, 0, sizeof(*c));
  c->rng = rng; c->ctx = ctx;
  c->ps = rng ? (rng(ctx) | 1u) : 0x9E3779B9u;
  for (int z = 0; z < CTCC_NZ; z++) c->x[z] = seed01(c);
}

float ctcc_chaos_next(ctcc_chaos_t *c, uint8_t z, float r, uint16_t reseed_every)
{
  float x = c->x[z];
  /* reseed periodically and on collapse (floating-point logistic maps can fall
   * into short cycles or onto a fixed point) */
  if (++c->iter[z] >= reseed_every || !(x > 1e-4f && x < 0.9999f)) {
    x = seed01(c);
    c->iter[z] = 0;
  }
  x = r * x * (1.0f - x);
  c->x[z] = x;
  return x;
}

float ctcc_offset_frac(ctcc_chaos_t *c, const ctcc_sched_cfg_t *cfg, uint8_t z)
{
  switch (cfg->ofs) {
    case OFS_LOGISTIC: return ctcc_chaos_next(c, z, cfg->r, cfg->reseed_every);
    case OFS_EQUAL: {
      /* invariant density of x -> 4x(1-x) is 1/(pi sqrt(x(1-x))); its CDF
       * (2/pi) asin(sqrt(x)) maps the sequence to a uniform one */
      float x = ctcc_chaos_next(c, z, cfg->r, cfg->reseed_every);
      if (x < 0.0f) x = 0.0f;
      if (x > 1.0f) x = 1.0f;
      return 0.63661977f * asinf(sqrtf(x));
    }
    case OFS_UNIFORM:   return (float)(xs32(&c->ps) >> 8) * (1.0f / 16777216.0f);
    case OFS_ALTERNATE: c->alt[z] ^= 1u; return c->alt[z] ? 1.0f : 0.0f;
    default:            return 0.0f;
  }
}

/* ------------------------------------------------------------------ */
/* Steps 1 and 6: slot planner                                         */
/* ------------------------------------------------------------------ */

uint8_t ctcc_slots_per_frame(const ctcc_sched_cfg_t *cfg)
{
  return cfg->paired ? 3u : (uint8_t)CTCC_NZ;
}

static uint32_t choose_offset(const ctcc_sched_cfg_t *cfg, ctcc_chaos_t *c, uint8_t z,
                              uint32_t t_slot, const ida_avoid_t *av)
{
  const float J = cfg->jitter_ms * 1000.0f;
  float off = J * ctcc_offset_frac(c, cfg, z);
  if (!cfg->avoid || !av || av[z].n == 0) return (uint32_t)off;

  const float hi = cfg->avoid_hi_us;
  if (ida_first_arrival(&av[z], t_slot + (uint32_t)off, 300.0f, hi) > hi) return (uint32_t)off;
  /* Step 7, yield rule: with probability 1 - p keep the conflicting offset this time */
  if (cfg->yield_p < 1.0f && (float)(xs32(&c->ps) >> 8) * (1.0f / 16777216.0f) >= cfg->yield_p) {
    c->n_yield++;
    return (uint32_t)off;
  }
  /* redraw from the same chaotic sequence: the offset stays unpredictable */
  for (int k = 0; k < 3; k++) {
    off = J * ctcc_offset_frac(c, cfg, z);
    if (ida_first_arrival(&av[z], t_slot + (uint32_t)off, 300.0f, hi) > hi) { c->n_avoid++; return (uint32_t)off; }
  }
  /* No clean offset found: keep the last chaotic draw. A deterministic "best"
   * offset would fix the interferer's delay relative to our trigger and let its
   * pulses line up into a stationary ghost; a random one leaves them to the
   * consistency test and to the lock-aware erasure in the caller. */
  c->n_avoid_fail++;
  return (uint32_t)off;
}

void ctcc_plan_slot(const ctcc_sched_cfg_t *cfg, ctcc_chaos_t *c, uint8_t slot,
                    uint8_t boost_mask, uint32_t t_slot, const ida_avoid_t *av,
                    ctcc_slot_plan_t *p)
{
  p->n = 0;
  if (!cfg->paired) {
    /* Baseline: one sensor per slot, fired at the slot start, no jitter. */
    p->zone[0] = (uint8_t)(slot % CTCC_NZ);
    p->offset_us[0] = 0;
    p->n = 1;
    p->slot_len_us = (uint32_t)(cfg->seq_slot_ms * 1000.0f);
    return;
  }

  uint8_t fire = (uint8_t)((1u << ctcc_pairs[slot % 3][0]) | (1u << ctcc_pairs[slot % 3][1]));
  if (cfg->boost_enable && cfg->boost_modes)
    fire |= (uint8_t)(boost_mask & 0x3Fu);

  for (uint8_t z = 0; z < CTCC_NZ; z++) {
    if (!(fire & (1u << z))) continue;
    uint32_t off = choose_offset(cfg, c, z, t_slot, av);
    uint8_t i = p->n;
    while (i > 0 && p->offset_us[i - 1] > off) {
      p->offset_us[i] = p->offset_us[i - 1];
      p->zone[i] = p->zone[i - 1];
      i--;
    }
    p->offset_us[i] = off;
    p->zone[i] = z;
    p->n++;
  }

  float len = cfg->slot_ms;
  if (cfg->dither_ms > 0.0f)
    len += cfg->dither_ms * (float)(xs32(&c->ps) >> 8) * (1.0f / 16777216.0f);
  p->slot_len_us = (uint32_t)(len * 1000.0f);
}

/* ------------------------------------------------------------------ */
/* Steps 4 and 5: consistency test, gates, trackers                    */
/* ------------------------------------------------------------------ */

void ctcc_track_reset(ctcc_track_t *t) { memset(t, 0, sizeof(*t)); }

static inline float dt_s(uint32_t a, uint32_t b) { return (float)(int32_t)(b - a) * 1e-6f; }

static int consistent(const ctcc_track_t *t, const ctcc_track_cfg_t *cfg)
{
  float d1 = t->hd[0], d2 = t->hd[1], d3 = t->hd[2];
  float t12 = dt_s(t->ht[0], t->ht[1]);
  float t23 = dt_s(t->ht[1], t->ht[2]);
  float t13 = dt_s(t->ht[0], t->ht[2]);
  if (t12 <= 0.0f || t23 <= 0.0f) return 0;
  float s1 = (d2 - d1) / t12;
  float s2 = (d3 - d2) / t23;
  if (fabsf(s1) > cfg->vmax || fabsf(s2) > cfg->vmax) return 0;
  return fabsf(d3 - (d1 + s1 * t13)) <= cfg->ec;
}

static void miss(ctcc_track_t *t, const ctcc_track_cfg_t *cfg, ctcc_result_t *res)
{
  if (++t->miss >= cfg->miss_drop) {
    t->conf = 0; t->nh = 0; t->miss = 0;
    *res = CTCC_LOST;
  }
}

static float median3(float a, float b, float c)
{
  if (a > b) { float x = a; a = b; b = x; }
  if (b > c) { float x = b; b = c; c = x; }
  if (a > b) { float x = a; a = b; b = x; }
  return b;
}

static void out_raw(ctcc_track_t *t, uint32_t t_us, float d)
{
  if (t->conf) {
    float dt = dt_s(t->tlast, t_us);
    if (dt > 0.0f) t->vhat += 0.3f * ((d - t->dhat) / dt - t->vhat);  /* light smoothing for TTC */
  } else {
    t->vhat = 0.0f;
  }
  t->dhat = d; t->tlast = t_us; t->conf = 1;
}

#define NO_ECHO 9.9f

static ctcc_result_t baseline_update(ctcc_track_t *t, const ctcc_track_cfg_t *cfg,
                                     uint32_t t_us, int valid, float d)
{
  switch (cfg->flt) {
    case FLT_MEDIAN3:
      t->med[0] = t->med[1]; t->med[1] = t->med[2]; t->med[2] = valid ? d : NO_ECHO;
      if (t->nmed < 3) t->nmed++;
      if (t->nmed < 3) valid = 0;
      else { d = median3(t->med[0], t->med[1], t->med[2]); valid = d < NO_ECHO; }
      break;

    case FLT_EERUF: {
      /* accept only if it agrees with the previous reading of the same sensor */
      int ok = 0;
      if (valid && t->prev_ok) {
        float dt = dt_s(t->tprev, t_us);
        ok = fabsf(d - t->dprev) <= cfg->eeruf_tol + cfg->vmax * dt;
      }
      t->prev_ok = (uint8_t)valid; t->dprev = d; t->tprev = t_us;
      if (!ok) { t->conf = 0; return valid ? CTCC_REJECTED : CTCC_NONE; }
      break;
    }

    case FLT_MOFN: {
      uint8_t N = cfg->mofn_n;
      for (int i = 0; i < N - 1; i++) { t->med[i] = t->med[i + 1]; t->mt[i] = t->mt[i + 1]; }
      t->med[N - 1] = valid ? d : NO_ECHO; t->mt[N - 1] = t_us;
      if (t->nmed < N) t->nmed++;
      int bestc = 0;
      const int i0 = N - t->nmed;
      for (int i = i0; i < N; i++) {
        if (t->med[i] >= NO_ECHO) continue;
        int cnt = 0;
        for (int j = i0; j < N; j++)
          if (t->med[j] < NO_ECHO &&
              fabsf(t->med[j] - t->med[i]) <= cfg->mofn_tol + cfg->vmax * fabsf(dt_s(t->mt[i], t->mt[j])))
            cnt++;
        if (cnt > bestc) bestc = cnt;
      }
      if (bestc < cfg->mofn_m || t->med[N - 1] >= NO_ECHO) { t->conf = 0; return CTCC_NONE; }
      out_raw(t, t_us, t->med[N - 1]);   /* newest reading, confirmed by M of the last N */
      return CTCC_RAW;
    }
    default: break;
  }
  if (!valid) { t->conf = 0; return CTCC_NONE; }
  out_raw(t, t_us, d);
  return CTCC_RAW;
}

/* Gate and update of a confirmed track. Returns 1 if the reading was accepted. */
static int track_step(ctcc_track_t *t, const ctcc_track_cfg_t *cfg, uint32_t t_us, float d)
{
  float dt = dt_s(t->tlast, t_us);
  if (dt < 0.0f) dt = 0.0f;
  float pred = t->dhat + t->vhat * dt;
  float y = d - pred;

  if (cfg->trk == TRK_KF) {
    /* predict covariance over the true interval (white-acceleration model) */
    float q = cfg->kf_q, dt2 = dt * dt;
    float P11 = t->P11 + dt * (2.0f * t->P12 + dt * t->P22) + q * dt2 * dt / 3.0f;
    float P12 = t->P12 + dt * t->P22 + q * dt2 / 2.0f;
    float P22 = t->P22 + q * dt;
    float R = cfg->kf_r * cfg->kf_r;
    float S = P11 + R;
    float g = sqrtf(cfg->kf_gamma * S);
    if (g < cfg->gate_min) g = cfg->gate_min;
    if (g > cfg->gate_max) g = cfg->gate_max;
    if (fabsf(y) > g) return 0;
    float k1 = P11 / S, k2 = P12 / S;
    t->dhat = pred + k1 * y;
    t->vhat += k2 * y;
    t->P11 = (1.0f - k1) * P11;
    t->P12 = (1.0f - k1) * P12;
    t->P22 = P22 - k2 * P12;
  } else {
    if (fabsf(y) > cfg->gate) return 0;
    t->dhat = pred + cfg->alpha * y;
    if (dt > 1e-4f) t->vhat += (cfg->beta / dt) * y;
  }
  t->tlast = t_us;
  return 1;
}

ctcc_result_t ctcc_track_update(ctcc_track_t *t, const ctcc_track_cfg_t *cfg,
                                uint32_t t_us, int valid, float d)
{
  if (cfg->flt != FLT_CTCC)
    return baseline_update(t, cfg, t_us, valid, d);

  ctcc_result_t res;
  if (!valid) {
    t->nh = 0;                       /* a candidate needs three readings in a row */
    if (!t->conf) return CTCC_NONE;
    res = CTCC_MISS;
    miss(t, cfg, &res);
    return res;
  }

  if (t->conf) {
    if (track_step(t, cfg, t_us, d)) { t->miss = 0; return CTCC_ACCEPTED; }
    /* a crosstalk pulse that arrives before the real echo shortens the reading:
     * it fails the gate and is dropped without touching the track */
    res = CTCC_REJECTED;
    miss(t, cfg, &res);
    return res;
  }

  if (t->nh == 3) {
    t->ht[0] = t->ht[1]; t->hd[0] = t->hd[1];
    t->ht[1] = t->ht[2]; t->hd[1] = t->hd[2];
    t->nh = 2;
  }
  t->ht[t->nh] = t_us; t->hd[t->nh] = d; t->nh++;
  if (t->nh == 3 && consistent(t, cfg)) {
    float t13 = dt_s(t->ht[0], t->ht[2]);
    t->conf = 1;
    t->dhat = t->hd[2];
    t->vhat = (t13 > 0.0f) ? (t->hd[2] - t->hd[0]) / t13 : 0.0f;
    float R = cfg->kf_r * cfg->kf_r;
    t->P11 = R; t->P12 = (t13 > 0.0f) ? R / t13 : 0.0f;
    t->P22 = (t13 > 0.0f) ? 2.0f * R / (t13 * t13) : 1.0f;
    t->tlast = t->ht[2];
    t->miss = 0; t->nh = 0;
    return CTCC_CONFIRMED;
  }
  return CTCC_CANDIDATE;
}

float ctcc_ttc(const ctcc_track_t *t)
{
  if (!t->conf || t->vhat >= -0.05f) return -1.0f;
  return t->dhat / -t->vhat;
}
