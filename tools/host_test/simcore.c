/*
 * simcore.c - see simcore.h. Every number produced here is SIMULATED.
 */
#include "simcore.h"
#include "ctcc.h"
#include "ida.h"
#include "zone_fsm.h"
#include <math.h>
#include <string.h>

#define C_SOUND 343.4
#define RANGE   2.5
#define L0      0.6e-3
#define TOUT    38e-3
#define ZT      0          /* zone under test (RL) */

/* ---------- per-run random numbers (thread safe) ---------- */
typedef struct { uint64_t s; } rng_t;
static uint32_t rnext(rng_t *r) { r->s ^= r->s << 13; r->s ^= r->s >> 7; r->s ^= r->s << 17; return (uint32_t)(r->s >> 16); }
static double runi(rng_t *r) { return (rnext(r) + 0.5) / 4294967296.0; }
static double rgauss(rng_t *r) { double u = runi(r), v = runi(r); return sqrt(-2.0 * log(u)) * cos(6.283185307179586 * v); }
static uint32_t rng_cb(void *ctx) { return rnext((rng_t *)ctx); }

/* ---------- interferer pulse trains, generated lazily ---------- */
typedef struct { intf_t p; double e[8]; int n; long cnt; double base; double slot; rng_t *r; } itrain_t;

static double gen_next(itrain_t *t, double last)
{
  switch (t->p.type) {
    case INTF_PERIODIC: return last + t->p.P;
    case INTF_JITTER:   t->base += t->p.P; return t->base + (2.0 * runi(t->r) - 1.0) * t->p.jit;
    case INTF_RANDOM:   return last + 0.040 + 0.035 * runi(t->r);
    default: {          /* CTCC car: two sensors per 55 ms slot, random offsets */
      if (t->cnt++ % 2 == 0) t->slot += 0.055;
      return t->slot + 0.015 * runi(t->r);
    }
  }
}

/* Emissions are kept sorted; return the first detected arrival in [lo, hi] or -1. */
static double first_arrival(itrain_t *t, double lo, double hi)
{
  const double dly = t->p.dist / C_SOUND;
  double best = -1;
  for (;;) {
    /* make sure the buffer covers up to hi */
    while (t->n == 0 || t->e[t->n - 1] + dly <= hi) {
      double last = t->n ? t->e[t->n - 1] : t->base;
      double nx = gen_next(t, last);
      if (t->n == 8) { memmove(t->e, t->e + 1, 7 * sizeof(double)); t->n = 7; }
      t->e[t->n++] = nx;
      if (t->p.type == INTF_CTCCCAR && t->n >= 2 && t->e[t->n - 1] < t->e[t->n - 2]) {
        double x = t->e[t->n - 1]; t->e[t->n - 1] = t->e[t->n - 2]; t->e[t->n - 2] = x;
      }
    }
    for (int i = 0; i < t->n; i++) {
      double a = t->e[i] + dly;
      if (a < lo || a > hi) continue;
      if (runi(t->r) < t->p.pdet) { best = a; break; }
    }
    return best;
  }
}

/* target motion: 2 = constant speed v; 3 = braking from v at accel a to v/4, then constant */
static double truth_v(const simcfg_t *c, double tau)
{
  if (c->target != 3) return c->v;
  double vmin = 0.25 * c->v, tb = (c->v - vmin) / c->acc;
  return tau < tb ? c->v - c->acc * tau : vmin;
}
static double truth_d(const simcfg_t *c, double tau)
{
  if (c->target != 3) return c->d0 - c->v * tau;
  double vmin = 0.25 * c->v, tb = (c->v - vmin) / c->acc;
  if (tau < tb) return c->d0 - c->v * tau + 0.5 * c->acc * tau * tau;
  return c->d0 - c->v * tb + 0.5 * c->acc * tb * tb - vmin * (tau - tb);
}

void sim_default(simcfg_t *c, int mode)
{
  memset(c, 0, sizeof(*c));
  c->mode = mode;
  c->ofs = c->avoid = c->flt = c->trk = c->boost = -1;
  c->sigma = 0.003;
  c->pdrop = 0.0;
  c->frames = 3000;
  c->seed = 1;
}

void sim_run(const simcfg_t *c, simres_t *res)
{
  memset(res, 0, sizeof(*res));
  rng_t r = { 0x9E3779B97F4A7C15ull ^ ((uint64_t)c->seed * 0x2545F4914F6CDD1Dull) };
  for (int i = 0; i < 4; i++) rnext(&r);
  rng_t rchaos = { r.s ^ 0xA5A5A5A5DEADBEEFull };

  ctcc_sched_cfg_t sc = { .slot_ms = 55, .jitter_ms = 15, .r = 3.99f, .seq_slot_ms = 60,
                          .dither_ms = 0, .boost_enable = 1, .reseed_every = 1000 };
  ctcc_track_cfg_t tc = { .vmax = 2.0f, .ec = 0.02f, .gate = 0.06f, .alpha = 0.5f, .beta = 0.1f,
                          .miss_drop = 3 };
  if (c->kf_q > 0) tc.kf_q = c->kf_q;
  if (c->eeruf_tol > 0) tc.eeruf_tol = c->eeruf_tol;
  if (c->mofn_tol > 0) tc.mofn_tol = c->mofn_tol;
  ctcc_preset(&sc, &tc, (uint8_t)c->mode);
  if (c->ofs >= 0) sc.ofs = (uint8_t)c->ofs;
  if (c->avoid >= 0) sc.avoid = (uint8_t)c->avoid;
  if (c->boost >= 0) sc.boost_enable = (uint8_t)c->boost;
  if (c->flt >= 0) tc.flt = (uint8_t)c->flt;
  if (c->trk >= 0) tc.trk = (uint8_t)c->trk;
  if (c->ec > 0) tc.ec = c->ec;
  if (c->gate > 0) tc.gate = c->gate;
  if (c->jitter_ms > 0) sc.jitter_ms = c->jitter_ms;
  if (c->yield_p > 0) sc.yield_p = c->yield_p;

  ctcc_chaos_t ch; ctcc_chaos_init(&ch, rng_cb, &rchaos);
  ctcc_track_t tr; ctcc_track_reset(&tr);
  ida_t ida; ida_reset(&ida);
  ida_cfg_t icfg; ida_default_cfg(&icfg);
  ida_avoid_t av[CTCC_NZ]; memset(av, 0, sizeof av);
  zfsm_cfg_t zc = { 2.5f, 1.2f, 0.6f, 0.3f, 0.05f, 1.5f, 1.0f, 1.5f, 10 };
  zfsm_t zf; zfsm_reset(&zf);

  itrain_t it[4];
  for (int i = 0; i < c->nint; i++) {
    memset(&it[i], 0, sizeof it[i]);
    it[i].p = c->in[i]; it[i].r = &r;
    double ph = runi(&r) * (c->in[i].P > 0 ? c->in[i].P : 0.055);
    it[i].base = ph - (c->in[i].P > 0 ? c->in[i].P : 0.06);
    it[i].slot = ph - 0.055;
  }

  const int nslots = ctcc_slots_per_frame(&sc);
  const double t0 = 1.0;             /* start at 1 s so the uint32 clock is far from 0 */
  double t = t0;
  long ghost = 0, good = 0, wrong = 0, nfr = 0, nin = 0, lockr = 0, nplan = 0;
  double first_ok = -1, se_ttc = 0, n_ttc = 0, se_d = 0, n_d = 0, stop_t = -1, ideal_stop = -1;

  for (int f = 0; f < c->frames; f++) {
    for (int s = 0; s < nslots; s++) {
      uint8_t boost = (ctcc_has_candidate(&tr) || zf.state >= 3) ? (1u << ZT) : 0;
      ctcc_slot_plan_t p;
      uint32_t ts = (uint32_t)llround(t * 1e6);
      uint32_t fail_before = ch.n_avoid_fail;
      ctcc_plan_slot(&sc, &ch, (uint8_t)s, boost, ts, av, &p);
      for (int i = 0; i < p.n; i++) {
        if (p.zone[i] != ZT) continue;
        nplan++;
        if (ch.n_avoid_fail != fail_before) res->avoid_fail += 1;
        uint32_t tt_us = ts + p.offset_us[i];
        double tt = tt_us * 1e-6;
        /* true target distance at this trigger */
        double D = -1;
        if (c->target == 1) D = c->d0;
        else if (c->target >= 2) { D = truth_d(c, tt - t0); if (D < 0.25) goto done; }
        /* receiver: first pulse heard in [tt + L0, tt + TOUT] */
        double arr = -1;
        if (D > 0 && D < 4.0 && runi(&r) >= c->pdrop) {
          double Dm = D + c->sigma * rgauss(&r);
          arr = tt + 2.0 * Dm / C_SOUND;
          if (arr < tt + L0) arr = -1;
        }
        double hi = arr > 0 ? arr : tt + TOUT;
        for (int k = 0; k < c->nint; k++) {
          double a = first_arrival(&it[k], tt + L0, hi);
          if (a > 0 && (arr < 0 || a < arr)) { arr = a; hi = a; }
        }
        uint32_t w = arr > 0 ? (uint32_t)llround((arr - tt) * 1e6) : (uint32_t)(TOUT * 1e6);
        float d = (float)(C_SOUND * w * 0.5e-6);
        int valid = d >= 0.02f && d <= RANGE;
        /* Step 6, erasure: a reading explained by a locked interferer is not used */
        int erased = sc.avoid && valid && ida_explains(&av[ZT], tt_us, w, icfg.tol_us);
        ctcc_result_t rr = erased ? CTCC_NONE : ctcc_track_update(&tr, &tc, tt_us, valid, d);
        res->readings++;
        if (sc.avoid) {
          int trk = (rr == CTCC_ACCEPTED || rr == CTCC_CONFIRMED);
          ida_observe(&ida, &icfg, tt_us, 1, w, trk);
          if (ida.nnew >= 3) ida_estimate(&ida, &icfg);
          ida_snapshot(&ida, &av[ZT]);
          if (av[ZT].n) lockr++;
        }
        float ttc = ctcc_ttc(&tr);
        uint8_t st = zfsm_update(&zf, &zc, tr.conf, tr.dhat, ttc);
        if (c->target >= 2) {
          double ttc_true = D / truth_v(c, tt - t0);
          if (ideal_stop < 0 && (ttc_true < 1.0 || D < 0.3)) ideal_stop = tt;
          if (stop_t < 0 && st == 4) stop_t = tt;
          if (tr.conf && D <= 2.0 && D >= 0.5 && fabs(tr.dhat - D) <= 0.10) {
            double e = (ttc > 0 ? (ttc - ttc_true) / ttc_true : -1.0);
            se_ttc += e * e; n_ttc++;
          }
        }
        if (D > 0 && tr.conf && fabs(tr.dhat - D) <= 0.10) {
          if (first_ok < 0) first_ok = tt - t0;
          se_d += (tr.dhat - D) * (tr.dhat - D); n_d++;
        }
      }
      t += p.slot_len_us * 1e-6;
    }
    /* frame-level outcome */
    nfr++;
    {
      /* truth at the time of the track's last update (the output a display would show) */
      double tl = tr.conf ? (double)tr.tlast * 1e-6 : t;
      if (tl > t) tl = t;
      double D = c->target == 1 ? c->d0 : (c->target >= 2 ? truth_d(c, tl - t0) : -1);
      if (c->target == 0) { if (tr.conf) ghost++; }
      else if (D > 0 && D <= RANGE) {
        nin++;
        if (tr.conf && fabs(tr.dhat - D) <= 0.10) good++;
        else if (tr.conf) wrong++;
      }
    }
  }
done:
  {
    double T = t - t0;
    long nfr_t = nin;
    res->ghost_rate = nfr ? (double)ghost / nfr : 0;
    res->avail = nfr_t ? (double)good / nfr_t : 0;
    res->wrong_rate = nfr_t ? (double)wrong / nfr_t : 0;
    res->conf_delay = first_ok;
    res->ttc_rel_rmse = n_ttc ? sqrt(se_ttc / n_ttc) : -1;
    res->ttc_n = n_ttc;
    res->d_rmse = n_d ? sqrt(se_d / n_d) : -1;
    res->stop_late = (stop_t > 0 && ideal_stop > 0) ? stop_t - ideal_stop : (ideal_stop > 0 ? 99 : -1);
    res->refresh_hz = T > 0 ? res->readings / T : 0;
    res->lock_frac = res->readings ? (double)lockr / res->readings : 0;
    res->avoid_fail = nplan ? res->avoid_fail / nplan : 0;
  }
}
