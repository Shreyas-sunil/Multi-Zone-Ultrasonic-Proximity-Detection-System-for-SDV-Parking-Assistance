/* simtwo.c - see simtwo.h */
#include "simtwo.h"
#include "ctcc.h"
#include "ida.h"
#include "zone_fsm.h"
#include <string.h>
#include <math.h>

typedef struct {
  ctcc_sched_cfg_t sc; ctcc_track_cfg_t tc; ctcc_chaos_t ch; ctcc_track_t tr;
  ida_t ida; ida_cfg_t icfg; ida_avoid_t av[CTCC_NZ]; uint64_t rs; uint32_t base, ts, tt;
} car_t;

static uint64_t xr(uint64_t *s) { *s ^= *s << 13; *s ^= *s >> 7; *s ^= *s << 17; return *s; }
static uint32_t cb(void *ctx) { return (uint32_t)(xr((uint64_t *)ctx) >> 16); }

void sim_twocar(int mode, float yield_p, uint32_t seed, int slots, double dist_m, twocar_res_t *res)
{
  car_t c[2]; memset(c, 0, sizeof c); memset(res, 0, sizeof *res);
  for (int a = 0; a < 2; a++) {
    car_t *k = &c[a];
    k->rs = 0x9E3779B97F4A7C15ull ^ ((uint64_t)(seed * 2u + (uint32_t)a + 1u) * 0x2545F4914F6CDD1Dull);
    for (int i = 0; i < 4; i++) xr(&k->rs);
    k->sc = (ctcc_sched_cfg_t){ .slot_ms = 55, .jitter_ms = 15, .r = 3.99f, .seq_slot_ms = 60,
                                .boost_enable = 0, .reseed_every = 1000, .yield_p = yield_p };
    k->tc = (ctcc_track_cfg_t){ .vmax = 2.0f, .ec = 0.02f, .gate = 0.06f, .alpha = 0.5f, .beta = 0.1f, .miss_drop = 3 };
    ctcc_preset(&k->sc, &k->tc, (uint8_t)mode);
    ctcc_chaos_init(&k->ch, cb, &k->rs);
    ctcc_track_reset(&k->tr);
    ida_reset(&k->ida); ida_default_cfg(&k->icfg);
    k->base = 1000000u + (uint32_t)(xr(&k->rs) % 55000u);       /* free-running clocks */
  }
  const uint32_t dly = (uint32_t)llround(dist_m / 343.0 * 1e6);
  long ghost = 0, hit = 0, lock = 0, n = 0, yields = 0, planned = 0;
  for (int s = 0; s < slots; s++) {
    for (int a = 0; a < 2; a++) {
      car_t *k = &c[a];
      k->ts = k->base + (uint32_t)llround((double)s * 55000.0 * (1.0 + (a ? 4e-4 : -4e-4)));  /* clocks drift apart */
      ctcc_slot_plan_t p; uint32_t y0 = k->ch.n_yield;
      ctcc_plan_slot(&k->sc, &k->ch, 0, 0, k->ts, k->av, &p);
      k->tt = k->ts;
      for (int i = 0; i < p.n; i++) if (p.zone[i] == 0) k->tt = k->ts + p.offset_us[i];
      yields += k->ch.n_yield - y0; planned++;
    }
    for (int a = 0; a < 2; a++) {
      car_t *k = &c[a], *o = &c[1 - a];
      int32_t w = (int32_t)(o->tt + dly - k->tt);
      int heard = w >= 600 && w <= 38000;
      uint32_t wu = heard ? (uint32_t)w : 38000u;
      float d = (float)(343.0 * wu * 0.5e-6);
      int valid = heard && d >= 0.02f && d <= 2.5f;
      hit += valid; n++;
      int erased = k->sc.avoid && valid && ida_explains(&k->av[0], k->tt, wu, k->icfg.tol_us);
      ctcc_result_t rr = erased ? CTCC_NONE : ctcc_track_update(&k->tr, &k->tc, k->tt, valid, d);
      if (k->sc.avoid) {
        int trk = (rr == CTCC_ACCEPTED || rr == CTCC_CONFIRMED);
        ida_observe(&k->ida, &k->icfg, k->tt, 1, wu, trk);
        if (k->ida.nnew >= 3) ida_estimate(&k->ida, &k->icfg);
        ida_snapshot(&k->ida, &k->av[0]);
        lock += k->av[0].n > 0;
      }
      ghost += k->tr.conf;
    }
  }
  res->ghost = (double)ghost / n; res->hit = (double)hit / n;
  res->lock_frac = (double)lock / n; res->yield_frac = planned ? (double)yields / planned : 0;
}
