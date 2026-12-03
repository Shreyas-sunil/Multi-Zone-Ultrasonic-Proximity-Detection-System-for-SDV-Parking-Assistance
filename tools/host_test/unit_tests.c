/*
 * unit_tests.c - unit tests of the firmware's HAL-free modules, run on a PC.
 *   make -C tools/host_test test
 * Exit code 0 = all passed. Each test prints PASS/FAIL with its name.
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "ctcc.h"
#include "ida.h"
#include "zone_fsm.h"
#include "drivers.h"
#include "simtwo.h"

static int n_pass, n_fail;
#define CHECK(name, cond) do { if (cond) { n_pass++; printf("PASS  %s\n", name); } \
                               else { n_fail++; printf("FAIL  %s  (%s:%d)\n", name, __FILE__, __LINE__); } } while (0)

static ctcc_track_cfg_t tcfg(uint8_t mode)
{
  ctcc_track_cfg_t c = { .vmax = 2.0f, .ec = 0.02f, .gate = 0.06f, .alpha = 0.5f, .beta = 0.1f, .miss_drop = 3 };
  ctcc_preset(NULL, &c, mode);
  return c;
}

static void test_consistency(void)
{
  ctcc_track_cfg_t c = tcfg(CM_CTCC);
  ctcc_track_t t; ctcc_track_reset(&t);
  /* static target: confirm on the third reading */
  ctcc_track_update(&t, &c, 1000000, 1, 1.50f);
  ctcc_track_update(&t, &c, 1060000, 1, 1.50f);
  CHECK("consistency: no track after 2 readings", !t.conf);
  CHECK("consistency: 3 equal readings confirm", ctcc_track_update(&t, &c, 1115000, 1, 1.501f) == CTCC_CONFIRMED);
  /* a reading 10 cm short (crosstalk) fails the gate but keeps the track */
  CHECK("gate: crosstalk reading rejected", ctcc_track_update(&t, &c, 1170000, 1, 1.40f) == CTCC_REJECTED && t.conf);
  CHECK("gate: track estimate untouched by rejection", fabsf(t.dhat - 1.501f) < 0.005f);
  ctcc_track_update(&t, &c, 1225000, 1, 1.40f);
  CHECK("track: dropped after 3 misses", ctcc_track_update(&t, &c, 1280000, 1, 1.40f) == CTCC_LOST && !t.conf);

  /* three readings that jump (ghosts) never confirm */
  ctcc_track_reset(&t);
  ctcc_track_update(&t, &c, 1000000, 1, 0.80f);
  ctcc_track_update(&t, &c, 1055000, 1, 1.30f);
  CHECK("consistency: jumping readings rejected (speed)", ctcc_track_update(&t, &c, 1110000, 1, 0.95f) == CTCC_CANDIDATE);
  /* moving target 1 m/s: consistent */
  ctcc_track_reset(&t);
  ctcc_track_update(&t, &c, 1000000, 1, 2.000f);
  ctcc_track_update(&t, &c, 1050000, 1, 1.950f);
  CHECK("consistency: 1 m/s approach confirms", ctcc_track_update(&t, &c, 1110000, 1, 1.890f) == CTCC_CONFIRMED);
  CHECK("consistency: speed estimate from fit", fabsf(t.vhat + 1.0f) < 0.05f);
  /* faster than v_max (2 m/s) is refused */
  ctcc_track_reset(&t);
  ctcc_track_update(&t, &c, 1000000, 1, 2.00f);
  ctcc_track_update(&t, &c, 1050000, 1, 1.85f);
  CHECK("consistency: 3 m/s exceeds v_max", ctcc_track_update(&t, &c, 1100000, 1, 1.70f) == CTCC_CANDIDATE);
  /* no echo clears a candidate */
  ctcc_track_reset(&t);
  ctcc_track_update(&t, &c, 1000000, 1, 1.0f);
  ctcc_track_update(&t, &c, 1050000, 0, -1.0f);
  CHECK("candidate: cleared by a no-echo reading", t.nh == 0);
}

static void test_ttc_and_kalman(void)
{
  ctcc_track_cfg_t c = tcfg(CM_CTCC);
  ctcc_track_t t; ctcc_track_reset(&t);
  float d = 2.0f; uint32_t tu = 1000000;
  for (int i = 0; i < 40; i++) { ctcc_track_update(&t, &c, tu, 1, d); tu += 55000; d -= 0.5f * 0.055f; }
  float ttc = ctcc_ttc(&t), truth = (d + 0.5f * 0.055f) / 0.5f;
  CHECK("alpha-beta: TTC within 5 % at 0.5 m/s", ttc > 0 && fabsf(ttc - truth) / truth < 0.05f);
  ctcc_track_cfg_t k = c; k.trk = TRK_KF;
  ctcc_track_reset(&t); d = 2.0f; tu = 1000000;
  for (int i = 0; i < 40; i++) { ctcc_track_update(&t, &k, tu, 1, d); tu += (i % 3) ? 55000 : 110000; d -= 0.5f * ((i % 3) ? 0.055f : 0.110f); }
  CHECK("kalman: irregular intervals, speed within 5 %", fabsf(t.vhat + 0.5f) < 0.025f);
  CHECK("kalman: covariance stays positive", t.P11 > 0 && t.P22 > 0 && t.P11 * t.P22 >= t.P12 * t.P12);
  ctcc_track_reset(&t);
  CHECK("ttc: none without a track", ctcc_ttc(&t) < 0);
}

static void test_baselines(void)
{
  ctcc_track_cfg_t m = tcfg(CM_SEQ_MEDIAN);
  ctcc_track_t t; ctcc_track_reset(&t);
  ctcc_track_update(&t, &m, 1000000, 1, 1.0f);
  ctcc_track_update(&t, &m, 1360000, 1, 0.3f);           /* isolated ghost */
  ctcc_track_update(&t, &m, 1720000, 1, 1.0f);
  CHECK("median-3: isolated ghost removed", t.conf && fabsf(t.dhat - 1.0f) < 1e-4f);

  ctcc_track_cfg_t e = tcfg(CM_EERUF);
  ctcc_track_reset(&t);
  CHECK("EERUF: first reading not accepted", ctcc_track_update(&t, &e, 1000000, 1, 1.0f) != CTCC_RAW);
  CHECK("EERUF: agreeing reading accepted", ctcc_track_update(&t, &e, 1165000, 1, 1.01f) == CTCC_RAW);
  CHECK("EERUF: disagreeing reading rejected", ctcc_track_update(&t, &e, 1330000, 1, 0.40f) == CTCC_REJECTED && !t.conf);

  ctcc_track_cfg_t n = tcfg(CM_MOFN);
  ctcc_track_reset(&t);
  ctcc_track_update(&t, &n, 1000000, 1, 1.0f);
  ctcc_track_update(&t, &n, 1165000, 1, 0.4f);
  CHECK("M-of-N: 1 of 2 not enough", !t.conf);
  ctcc_track_update(&t, &n, 1330000, 1, 1.0f);
  CHECK("M-of-N: 3 agreeing of 5 reported", ctcc_track_update(&t, &n, 1495000, 1, 1.005f) == CTCC_RAW && t.conf);
}

static uint32_t fixed_rng(void *ctx) { (void)ctx; static uint32_t s = 12345; s = s * 1664525u + 1013904223u; return s; }

static void test_offsets_and_planner(void)
{
  ctcc_sched_cfg_t sc = { .slot_ms = 55, .jitter_ms = 15, .r = 3.99f, .seq_slot_ms = 60, .boost_enable = 1, .reseed_every = 1000 };
  ctcc_preset(&sc, NULL, CM_CTCC_DA);
  ctcc_chaos_t ch; ctcc_chaos_init(&ch, fixed_rng, NULL);
  int ok = 1;
  for (int i = 0; i < 100000; i++) {
    float x = ctcc_chaos_next(&ch, 0, 3.99f, 1000);
    if (!(x >= 0.0f && x <= 1.0f)) ok = 0;
  }
  CHECK("logistic: stays in [0, 1] over 100k steps (reseeding)", ok);
  ch.x[1] = 0.0f;  /* collapsed */
  CHECK("logistic: collapse to 0 is reseeded", ctcc_chaos_next(&ch, 1, 3.99f, 1000) > 0.01f);
  sc.ofs = OFS_EQUAL; ok = 1;
  for (int i = 0; i < 10000; i++) { float y = ctcc_offset_frac(&ch, &sc, 2); if (!(y >= 0 && y <= 1)) ok = 0; }
  CHECK("equalised offsets in [0, 1]", ok);
  sc.ofs = OFS_LOGISTIC;

  ctcc_slot_plan_t p;
  ctcc_plan_slot(&sc, &ch, 0, 0, 0, NULL, &p);
  CHECK("planner: slot 0 fires RL and RR", p.n == 2 && ((p.zone[0] == 0 && p.zone[1] == 3) || (p.zone[0] == 3 && p.zone[1] == 0)));
  CHECK("planner: offsets sorted and <= J", p.offset_us[0] <= p.offset_us[1] && p.offset_us[1] <= 15000u);
  CHECK("planner: slot length 55 ms", p.slot_len_us == 55000u);
  ctcc_plan_slot(&sc, &ch, 1, (1u << 0), 0, NULL, &p);
  CHECK("planner: boosted zone added to another slot", p.n == 3);
  ctcc_sched_cfg_t sq = sc; ctcc_preset(&sq, NULL, CM_SEQ_RAW);
  ctcc_plan_slot(&sq, &ch, 4, 0x3F, 0, NULL, &p);
  CHECK("planner: sequential fires one zone at offset 0, 60 ms", p.n == 1 && p.zone[0] == 4 && p.offset_us[0] == 0 && p.slot_len_us == 60000u);

  /* avoidance: a locked train with period 50 ms, a pulse at t = 1,000,000 us */
  ida_avoid_t av[CTCC_NZ]; memset(av, 0, sizeof av);
  av[0].n = 1; av[0].P[0] = 50000.0f; av[0].anchor[0] = 1000000u;
  int clean = 0, N = 2000;
  for (int i = 0; i < N; i++) {
    uint32_t ts = 1000000u + (uint32_t)i * 55000u;
    ctcc_plan_slot(&sc, &ch, 0, 0, ts, av, &p);
    for (int k = 0; k < p.n; k++) if (p.zone[k] == 0) {
      float a = ida_first_arrival(&av[0], ts + p.offset_us[k], 300.0f, 14900.0f);
      if (a > 14900.0f) clean++;
    }
  }
  printf("      avoidance: %d of %d triggers clean (n_avoid %lu, fail %lu)\n", clean, N,
         (unsigned long)ch.n_avoid, (unsigned long)ch.n_avoid_fail);
  CHECK("avoid: >= 85 % of triggers keep the range window clean", clean >= (int)(0.85 * N));
  CHECK("avoid: failures are counted", (uint32_t)(N - clean) == ch.n_avoid_fail);
}

/* synthetic receiver: periodic interferer with period P and phase ph, triggers every 55 ms with jitter */
static void feed(ida_t *s, const ida_cfg_t *c, float P, float ph, int n, uint32_t t0, int with_hits)
{
  uint32_t st = 777;
  for (int i = 0; i < n; i++) {
    st = st * 1103515245u + 12345u;
    uint32_t t = t0 + (uint32_t)i * 55000u + (st >> 16) % 15000u;
    /* first pulse after t + 600 us */
    float d = (float)(int32_t)(t - (uint32_t)ph);
    float k = ceilf((d + 600.0f) / P);
    float a = k * P - d;
    if (with_hits && a <= c->tail_us) ida_observe(s, c, t, 1, (uint32_t)a, 0);
    else ida_observe(s, c, t, 0, 38000, 0);
    ida_estimate(s, c);
  }
}

static void test_ida(void)
{
  ida_cfg_t c; ida_default_cfg(&c);
  ida_t s; ida_reset(&s);
  feed(&s, &c, 47300.0f, 1000123.0f, 32, 1000000u, 1);
  ida_avoid_t a; ida_snapshot(&s, &a);
  CHECK("IDA: locks a 47.3 ms interferer", a.n == 1);
  CHECK("IDA: period within 20 us", a.n == 1 && fabsf(a.P[0] - 47300.0f) < 20.0f);
  /* sub-harmonic check: a 30 ms train must not be locked as 15 ms or 60 ms */
  ida_t s2; ida_reset(&s2);
  feed(&s2, &c, 30000.0f, 1000500.0f, 32, 1000000u, 1);
  ida_snapshot(&s2, &a);
  CHECK("IDA: 30 ms train locked at 30 ms (no harmonic)", a.n >= 1 && fabsf(a.P[0] - 30000.0f) < 50.0f);
  /* the source stops: the lock is released */
  feed(&s, &c, 47300.0f, 1000123.0f, 20, 1000000u + 32u * 55000u, 0);
  ida_snapshot(&s, &a);
  CHECK("IDA: lock released when the interferer stops", a.n == 0 && s.n_unlock >= 1);
  /* aperiodic arrivals never lock */
  ida_t s3; ida_reset(&s3);
  uint32_t st = 99;
  for (int i = 0; i < 64; i++) {
    st = st * 1103515245u + 12345u;
    ida_observe(&s3, &c, 1000000u + (uint32_t)i * 55000u, 1, 1000u + (st >> 8) % 20000u, 0);
    ida_estimate(&s3, &c);
  }
  ida_snapshot(&s3, &a);
  CHECK("IDA: random arrivals do not lock", a.n == 0);
  /* erasure */
  ida_avoid_t e = { 1, { 50000.0f }, { 2000000u } };
  CHECK("erase: reading on a predicted pulse is erased", ida_explains(&e, 2000000u - 6000u, 6000u, 300.0f));
  CHECK("erase: reading away from it is kept", !ida_explains(&e, 2000000u - 6000u, 9000u, 300.0f));
}

static void test_zone_fsm(void)
{
  zfsm_cfg_t c = { 2.5f, 1.2f, 0.6f, 0.3f, 0.05f, 1.5f, 1.0f, 1.5f, 10 };
  zfsm_t z; zfsm_reset(&z);
  CHECK("zone: no track = CLEAR", zfsm_update(&z, &c, 0, 0, -1) == 0);
  CHECK("zone: 2.0 m = FAR", zfsm_update(&z, &c, 1, 2.0f, -1) == 1);
  CHECK("zone: 1.0 m = NEAR", zfsm_update(&z, &c, 1, 1.0f, -1) == 2);
  CHECK("zone: 1.22 m stays NEAR (hysteresis)", zfsm_update(&z, &c, 1, 1.22f, -1) == 2);
  CHECK("zone: 1.26 m back to FAR", zfsm_update(&z, &c, 1, 1.26f, -1) == 1);
  CHECK("zone: TTC 1.2 s raises FAR to NEAR", zfsm_update(&z, &c, 1, 2.0f, 1.2f) == 2);
  CHECK("zone: TTC 0.8 s = STOP", zfsm_update(&z, &c, 1, 2.0f, 0.8f) == 4);
  CHECK("zone: STOP latched until TTC > 1.5 s", zfsm_update(&z, &c, 1, 2.0f, 1.3f) == 4);
  zfsm_set_fault(&z);
  CHECK("zone: fault = UNKNOWN", zfsm_update(&z, &c, 1, 1.0f, -1) == 5);
  int rec = 0; for (int i = 0; i < 10; i++) rec |= zfsm_valid_reading(&z, &c);
  CHECK("zone: recovers after 10 valid readings", rec && !z.fault);
}

static void test_crc8(void)
{
  const uint8_t v[] = "123456789";
  CHECK("CRC-8 SAE J1850 check value 0x4B", crc8_j1850(v, 9) == 0x4B);
}


/* Step 7, two-car yield rule */
static uint32_t rngf(void *ctx) { uint32_t *s = ctx; *s = *s * 1664525u + 1013904223u; return *s >> 3; }

static void test_yield(void)
{
  /* a lock with P = 2 ms predicts a pulse inside every possible range window: every draw conflicts */
  ida_avoid_t av[CTCC_NZ]; memset(av, 0, sizeof av);
  for (int z = 0; z < CTCC_NZ; z++) { av[z].n = 1; av[z].P[0] = 2000.0f; av[z].anchor[0] = 1000000u; }
  const float ps[3] = { 1.0f, 0.5f, 0.25f };
  double frac[3];
  for (int k = 0; k < 3; k++) {
    ctcc_sched_cfg_t sc = { .slot_ms = 55, .jitter_ms = 15, .r = 3.99f, .reseed_every = 1000, .yield_p = ps[k] };
    ctcc_preset(&sc, NULL, CM_CTCC_DA);
    uint32_t seed = 12345u + (uint32_t)k;
    ctcc_chaos_t ch; ctcc_chaos_init(&ch, rngf, &seed);
    int N = 4000;
    for (int i = 0; i < N; i++) { ctcc_slot_plan_t p; ctcc_plan_slot(&sc, &ch, 0, 0, 2000000u + 55000u * (uint32_t)i, av, &p); }
    frac[k] = (double)ch.n_yield / (2.0 * N);          /* two zones planned per slot */
  }
  CHECK("yield: p = 1 never holds a conflicting offset", frac[0] == 0.0);
  CHECK("yield: p = 0.5 holds about half of the conflicts", fabs(frac[1] - 0.5) < 0.04);
  CHECK("yield: p = 0.25 holds about three quarters", fabs(frac[2] - 0.75) < 0.04);

  /* default: preset leaves the rule off */
  ctcc_sched_cfg_t d = {0}; ctcc_preset(&d, NULL, CM_CTCC_DA);
  CHECK("yield: off by default (p = 1)", d.yield_p == 1.0f);

  /* no conflict, no yielding */
  ctcc_sched_cfg_t sc = { .slot_ms = 55, .jitter_ms = 15, .r = 3.99f, .reseed_every = 1000, .yield_p = 0.5f };
  ctcc_preset(&sc, NULL, CM_CTCC_DA);
  uint32_t seed = 777; ctcc_chaos_t ch; ctcc_chaos_init(&ch, rngf, &seed);
  ctcc_slot_plan_t p;
  for (int i = 0; i < 500; i++) ctcc_plan_slot(&sc, &ch, 0, 0, 2000000u + 55000u * (uint32_t)i, NULL, &p);
  CHECK("yield: nothing to yield to without locks", ch.n_yield == 0);

  /* closed form of the plan: two cars in conflict, each moves with probability p and a new offset
   * is clean with probability s; the conflict clears in 1/(2 p (1-p) s) frames on average */
  double s_clean = 0.5; uint32_t r = 99u; double sum[3] = { 0, 0, 0 };
  const float pp[3] = { 0.5f, 0.25f, 0.9f };
  for (int k = 0; k < 3; k++) {
    int T = 60000;
    for (int t = 0; t < T; t++) {
      int n = 0;
      for (;;) {
        n++;
        int ma = (rngf(&r) & 0xFFFFF) < pp[k] * 1048576.0, mb = (rngf(&r) & 0xFFFFF) < pp[k] * 1048576.0;
        if (ma != mb && (rngf(&r) & 0xFFFFF) < s_clean * 1048576.0) break;   /* exactly one moved, and landed clean */
      }
      sum[k] += n;
    }
    sum[k] /= T;
  }
  CHECK("yield: p = 1/2 clears a conflict in 2/s = 4 frames", fabs(sum[0] - 4.0) < 0.15);
  CHECK("yield: p = 1/2 is faster than p = 1/4 and p = 0.9", sum[0] < sum[1] && sum[0] < sum[2]);
  CHECK("yield: matches 1/(2p(1-p)s) for p = 1/4", fabs(sum[1] - 1.0 / (2 * 0.25 * 0.75 * s_clean)) < 0.2);

  /* two cars that both run the firmware: CTCC-DA does not make things worse, with or without the rule */
  twocar_res_t a, b, c1;
  double ga = 0, gb = 0, gc = 0;
  for (uint32_t sd = 1; sd <= 12; sd++) {
    sim_twocar(CM_CTCC, 1.0f, sd, 2000, 1.0, &a);  ga += a.ghost;
    sim_twocar(CM_CTCC_DA, 1.0f, sd, 2000, 1.0, &b); gb += b.ghost;
    sim_twocar(CM_CTCC_DA, 0.5f, sd, 2000, 1.0, &c1); gc += c1.ghost;
  }
  CHECK("two cars: CTCC-DA ghost rate below 1 %", gb / 12 < 0.01);
  CHECK("two cars: CTCC-DA not worse than CTCC v1 (within 0.3 %)", gb / 12 <= ga / 12 + 0.003);
  CHECK("two cars: yield rule not worse than always moving (within 0.3 %)", gc / 12 <= gb / 12 + 0.003);
}

int main(void)
{
  test_consistency();
  test_ttc_and_kalman();
  test_baselines();
  test_offsets_and_planner();
  test_ida();
  test_yield();
  test_zone_fsm();
  test_crc8();
  printf("\n%d passed, %d failed\n", n_pass, n_fail);
  return n_fail ? 1 : 0;
}
