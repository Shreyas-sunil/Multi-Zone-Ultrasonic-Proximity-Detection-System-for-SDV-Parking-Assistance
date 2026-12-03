/*
 * experiments.c - Monte Carlo test suite (software in the loop).
 *
 *   ./experiments <name> [runs]  > results/<name>.csv
 *
 * Each row is ONE independent run (own seed: interferer phase, chaotic seed,
 * range noise). tools/analysis/analyse.py turns rows into means with 95 %
 * confidence intervals (Student t over runs) and the figures.
 * All results are SIMULATED with the model in simcore.c.
 *
 * Experiments
 *   sweep     E1  ghost rate vs interferer period 40..75 ms, all 8 methods
 *   nint      E2  ghost rate and detection vs number of interferers (0..4)
 *   types     E3  interferer type: periodic, jittered, random, CTCC car
 *   detect    E4  static target at 0.5..2.4 m under 0/1/2 interferers
 *   noise     E5  range noise 1..20 mm and echo drop-out 0..30 %
 *   moving    E6  approaching target 0.3..1.5 m/s: TTC error, STOP lateness
 *   ablation  E7  CTCC-DA with one component removed at a time
 *   roc       E8  ghost rate vs missed detection while sweeping each
 *                 method's own threshold
 *   offsets   E9  statistics of the trigger-offset generators
 *   dist      E10 interferer distance 0.3..4 m (with a target at 1.5 m)
 *   twocar    E11 two cars that both run the firmware, yield rule p = 1, 1/2, 1/4
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "simcore.h"
#include "simtwo.h"
/* Common random numbers: the seed depends on the condition and run, never on the
 * method, so every method meets the same interferers, phases and noise. */
#include "ctcc.h"

typedef struct { simcfg_t c; char lab[96]; simres_t r; } job_t;
static job_t *J; static int NJ, CAPJ;

static job_t *add(const simcfg_t *c, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));
#include <stdarg.h>
static job_t *add(const simcfg_t *c, const char *fmt, ...)
{
  if (NJ == CAPJ) { CAPJ = CAPJ ? CAPJ * 2 : 1024; J = realloc(J, CAPJ * sizeof *J); }
  job_t *j = &J[NJ++];
  j->c = *c;
  va_list ap; va_start(ap, fmt); vsnprintf(j->lab, sizeof j->lab, fmt, ap); va_end(ap);
  return j;
}

static void run_all(const char *hdr)
{
#pragma omp parallel for schedule(dynamic, 1)
  for (int i = 0; i < NJ; i++) sim_run(&J[i].c, &J[i].r);
  printf("%s,ghost,avail,wrong,conf_delay,ttc_rmse,ttc_n,d_rmse,stop_late,refresh_hz,lock_frac,avoid_fail,readings\n", hdr);
  for (int i = 0; i < NJ; i++) {
    simres_t *r = &J[i].r;
    printf("%s,%.6f,%.6f,%.6f,%.4f,%.5f,%.0f,%.5f,%.4f,%.3f,%.4f,%.5f,%ld\n", J[i].lab, r->ghost_rate, r->avail,
           r->wrong_rate, r->conf_delay, r->ttc_rel_rmse, r->ttc_n, r->d_rmse, r->stop_late, r->refresh_hz,
           r->lock_frac, r->avoid_fail, r->readings);
  }
}

static const int ALL[8] = { CM_SEQ_RAW, CM_SEQ_MEDIAN, CM_BASE, CM_RANDTRIG, CM_EERUF, CM_MOFN, CM_CTCC, CM_CTCC_DA };
static uint32_t sd(int a, int b, int c) { return (uint32_t)(1000003u * a + 7919u * b + 104729u * c + 17u); }

static intf_t periodic(double P, double dist) { intf_t i = { INTF_PERIODIC, P, 0, dist, 1.0 }; return i; }

static double urand(uint32_t *s) { *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return (*s >> 8) / 16777216.0; }

int main(int argc, char **argv)
{
  if (argc < 2) { fprintf(stderr, "usage: %s sweep|nint|types|detect|noise|moving|ablation|roc|offsets|dist|twocar [runs]\n", argv[0]); return 1; }
  const char *e = argv[1];
  int R = argc > 2 ? atoi(argv[2]) : 10;
  simcfg_t c;

  if (!strcmp(e, "sweep")) {
    for (int m = 0; m < 8; m++)
      for (int k = 0; k <= 140; k++)
        for (int s = 0; s < R; s++) {
          double P = 0.040 + 0.00025 * k;
          sim_default(&c, ALL[m]); c.frames = 2000; c.seed = sd(0, k, s);
          c.nint = 1; c.in[0] = periodic(P, 1.0);
          add(&c, "%s,%.2f,%d", ctcc_mode_name[ALL[m]], P * 1e3, s);
        }
    for (int v = 0; v < 2; v++)
      for (int k = 0; k <= 140; k++)
        for (int s = 0; s < R; s++) {
          double P = 0.040 + 0.00025 * k;
          sim_default(&c, CM_CTCC); c.frames = 2000; c.seed = sd(0, k, s);
          c.ofs = v ? OFS_UNIFORM : OFS_EQUAL;
          c.nint = 1; c.in[0] = periodic(P, 1.0);
          add(&c, "%s,%.2f,%d", v ? "CTCC+uniform" : "CTCC+equalised", P * 1e3, s);
        }
    run_all("method,period_ms,run");
  }
  else if (!strcmp(e, "nint")) {
    for (int tgt = 0; tgt <= 1; tgt++)
      for (int m = 0; m < 8; m++)
        for (int K = 0; K <= 4; K++)
          for (int s = 0; s < R; s++) {
            sim_default(&c, ALL[m]); c.frames = 2000; c.seed = sd(0, K, s + 100 * tgt);
            uint32_t q = sd(K, s, 7) | 1u;      /* same interferers for every method */
            c.nint = K;
            for (int i = 0; i < K; i++) c.in[i] = periodic(0.040 + 0.035 * urand(&q), 0.5 + 2.5 * urand(&q));
            if (tgt) { c.target = 1; c.d0 = 1.5; }
            add(&c, "%s,%d,%d,%d", ctcc_mode_name[ALL[m]], tgt, K, s);
          }
    run_all("method,target,K,run");
  }
  else if (!strcmp(e, "types")) {
    const char *tn[4] = { "periodic", "jittered", "random", "ctcc_car" };
    for (int tgt = 0; tgt <= 1; tgt++)
      for (int m = 0; m < 8; m++)
        for (int ty = 0; ty < 4; ty++)
          for (int s = 0; s < R; s++) {
            sim_default(&c, ALL[m]); c.frames = 2000; c.seed = sd(0, ty, s + 100 * tgt);
            uint32_t q = sd(ty, s, 9) | 1u;
            c.nint = 1;
            c.in[0] = periodic(0.040 + 0.035 * urand(&q), 1.0);
            c.in[0].type = ty; c.in[0].jit = 0.002;
            if (tgt) { c.target = 1; c.d0 = 1.5; }
            add(&c, "%s,%d,%s,%d", ctcc_mode_name[ALL[m]], tgt, tn[ty], s);
          }
    run_all("method,target,type,run");
  }
  else if (!strcmp(e, "detect")) {
    const double Ds[5] = { 0.5, 1.0, 1.5, 2.0, 2.4 };
    for (int m = 0; m < 8; m++)
      for (int K = 0; K <= 2; K++)
        for (int di = 0; di < 5; di++)
          for (int s = 0; s < R; s++) {
            sim_default(&c, ALL[m]); c.frames = 600; c.seed = sd(0, K * 10 + di, s);
            uint32_t q = sd(K, s, 11) | 1u;
            c.nint = K;
            for (int i = 0; i < K; i++) c.in[i] = periodic(0.040 + 0.035 * urand(&q), 0.5 + 1.5 * urand(&q));
            c.target = 1; c.d0 = Ds[di];
            add(&c, "%s,%d,%.1f,%d", ctcc_mode_name[ALL[m]], K, Ds[di], s);
          }
    run_all("method,K,D,run");
  }
  else if (!strcmp(e, "noise")) {
    const double sig[7] = { 0.001, 0.002, 0.003, 0.005, 0.008, 0.012, 0.020 };
    const double pd[4] = { 0.0, 0.1, 0.2, 0.3 };
    for (int m = 0; m < 8; m++)
      for (int a = 0; a < 7; a++)
        for (int b = 0; b < 4; b++)
          for (int s = 0; s < R; s++) {
            sim_default(&c, ALL[m]); c.frames = 600; c.seed = sd(0, a * 10 + b, s);
            c.target = 1; c.d0 = 1.5; c.sigma = sig[a]; c.pdrop = pd[b];
            add(&c, "%s,%.3f,%.1f,%d", ctcc_mode_name[ALL[m]], sig[a], pd[b], s);
          }
    run_all("method,sigma,pdrop,run");
  }
  else if (!strcmp(e, "moving")) {
    /* constant approach (profile 2) and braking approach at 0.6 m/s^2 to v/4 (profile 3) */
    const double vs[4] = { 0.3, 0.5, 1.0, 1.5 };
    for (int prof = 2; prof <= 3; prof++)
      for (int m = 0; m < 9; m++)
        for (int a = 0; a < 4; a++)
          for (int K = 0; K <= 1; K++)
            for (int s = 0; s < R; s++) {
              int mode = m < 8 ? ALL[m] : CM_CTCC_DA;
              sim_default(&c, mode); c.frames = 100000; c.seed = sd(20 * prof, a * 10 + K, s);
              if (m == 8) c.trk = TRK_KF;
              c.target = prof; c.d0 = 2.4; c.v = vs[a]; c.acc = 0.6;
              uint32_t q = sd(a, s, 13) | 1u;
              c.nint = K; if (K) c.in[0] = periodic(0.040 + 0.035 * urand(&q), 1.0);
              add(&c, "%s,%s,%.1f,%d,%d", m < 8 ? ctcc_mode_name[mode] : "CTCC-DA(KF)",
                  prof == 2 ? "constant" : "braking", vs[a], K, s);
            }
    run_all("method,profile,v,K,run");
  }
  else if (!strcmp(e, "ablation")) {
    /* variant: name, ofs, avoid, trk, flt, boost */
    struct { const char *n; int ofs, avoid, trk, flt, boost; } V[] = {
      { "full CTCC-DA",          -1, -1, -1, -1, -1 },
      { "- detect-and-avoid",    -1,  0, -1, -1, -1 },
      { "+ equalised offsets",   OFS_EQUAL, -1, -1, -1, -1 },
      { "chaos -> uniform PRNG", OFS_UNIFORM, -1, -1, -1, -1 },
      { "- jitter (fixed offset)", OFS_NONE, -1, -1, -1, -1 },
      { "- consistency test (raw)", -1, -1, -1, FLT_RAW, -1 },
      { "alpha-beta -> Kalman",  -1, -1, TRK_KF, -1, -1 },
      { "- boost",               -1, -1, -1, -1, 0 },
    };
    const int NV = (int)(sizeof V / sizeof V[0]);
    for (int v = 0; v < NV; v++)
      for (int K = 1; K <= 3; K++)
        for (int tgt = 0; tgt <= 1; tgt++)
          for (int s = 0; s < R; s++) {
            sim_default(&c, CM_CTCC_DA); c.frames = 2000; c.seed = sd(0, K * 10 + tgt, s);
            c.ofs = V[v].ofs; c.avoid = V[v].avoid; c.trk = V[v].trk; c.flt = V[v].flt; c.boost = V[v].boost;
            uint32_t q = sd(K, s, 17) | 1u;
            c.nint = K;
            for (int i = 0; i < K; i++) c.in[i] = periodic(0.040 + 0.035 * urand(&q), 0.5 + 1.5 * urand(&q));
            if (tgt) { c.target = 1; c.d0 = 1.5; }
            add(&c, "%s,%d,%d,%d", V[v].n, K, tgt, s);
          }
    run_all("variant,K,target,run");
  }
  else if (!strcmp(e, "roc")) {
    /* each method's own knob; ghost from empty zone, misses from a target at 1.5 m,
     * both with two periodic interferers and 8 mm range noise */
    struct { int m; const char *knob; float vals[6]; } K[] = {
      { CM_CTCC_DA, "ec", { 0.005f, 0.01f, 0.02f, 0.04f, 0.08f, 0.16f } },
      { CM_CTCC,    "ec", { 0.005f, 0.01f, 0.02f, 0.04f, 0.08f, 0.16f } },
      { CM_EERUF,   "tol", { 0.005f, 0.01f, 0.02f, 0.04f, 0.08f, 0.16f } },
      { CM_MOFN,    "tol", { 0.005f, 0.01f, 0.02f, 0.04f, 0.08f, 0.16f } },
    };
    for (int k = 0; k < 4; k++)
      for (int v = 0; v < 6; v++)
        for (int tgt = 0; tgt <= 1; tgt++)
          for (int s = 0; s < R; s++) {
            sim_default(&c, K[k].m); c.frames = 1500; c.seed = sd(0, v * 10 + tgt, s);
            c.sigma = 0.008;
            if (K[k].m == CM_CTCC_DA || K[k].m == CM_CTCC) c.ec = K[k].vals[v];
            else if (K[k].m == CM_EERUF) c.eeruf_tol = K[k].vals[v];
            else c.mofn_tol = K[k].vals[v];
            uint32_t q = sd(v, s, 19) | 1u;
            c.nint = 2;
            for (int i = 0; i < 2; i++) c.in[i] = periodic(0.040 + 0.035 * urand(&q), 0.5 + 1.5 * urand(&q));
            if (tgt) { c.target = 1; c.d0 = 1.5; }
            add(&c, "%s,%s,%.3f,%d,%d", ctcc_mode_name[K[k].m], K[k].knob, K[k].vals[v], tgt, s);
          }
    run_all("method,knob,value,target,run");
  }
  else if (!strcmp(e, "dist")) {
    const double ds[6] = { 0.3, 0.6, 1.0, 2.0, 3.0, 4.0 };
    for (int m = 0; m < 8; m++)
      for (int a = 0; a < 6; a++)
        for (int s = 0; s < R; s++) {
          sim_default(&c, ALL[m]); c.frames = 1500; c.seed = sd(0, a, s);
          uint32_t q = sd(a, s, 23) | 1u;
          c.nint = 1; c.in[0] = periodic(0.040 + 0.035 * urand(&q), ds[a]);
          c.target = 1; c.d0 = 1.5;
          add(&c, "%s,%.1f,%d", ctcc_mode_name[ALL[m]], ds[a], s);
        }
    run_all("method,intf_dist,run");
  }
  else if (!strcmp(e, "twocar")) {
    /* symmetric coexistence: two cars, each with an empty zone hearing the other (SIMULATED) */
    static const struct { const char *n; int mode; float p; } V[] = {
      { "CTCC v1", CM_CTCC, 1.0f }, { "CTCC-DA p=1", CM_CTCC_DA, 1.0f },
      { "CTCC-DA p=0.5", CM_CTCC_DA, 0.5f }, { "CTCC-DA p=0.25", CM_CTCC_DA, 0.25f } };
    printf("variant,dist_m,run,ghost,hit,lock_frac,yield_frac\n");
    for (int v = 0; v < 4; v++)
      for (int d = 0; d < 3; d++) {
        static const double dm[3] = { 0.5, 1.0, 2.0 };
        for (int run = 0; run < R; run++) {
          twocar_res_t r; sim_twocar(V[v].mode, V[v].p, sd(0, d, run), 3000, dm[d], &r);
          printf("%s,%.1f,%d,%.6f,%.6f,%.4f,%.4f\n", V[v].n, dm[d], run, r.ghost, r.hit, r.lock_frac, r.yield_frac);
        }
      }
  }
  else if (!strcmp(e, "offsets")) {
    /* histogram (20 bins), lag-1 autocorrelation and KS distance from uniform */
    const char *on[4] = { "logistic", "equalised", "uniform_prng", "alternate" };
    const int ok[4] = { OFS_LOGISTIC, OFS_EQUAL, OFS_UNIFORM, OFS_ALTERNATE };
    printf("generator,stat,bin,value\n");
    for (int g = 0; g < 4; g++) {
      ctcc_sched_cfg_t sc = { .r = 3.99f, .reseed_every = 1000, .ofs = (uint8_t)ok[g] };
      ctcc_chaos_t ch; ctcc_chaos_init(&ch, NULL, NULL);
      const int N = 200000; static float x[200000];
      int h[20] = { 0 };
      for (int i = 0; i < N; i++) { x[i] = ctcc_offset_frac(&ch, &sc, 0); int b = (int)(x[i] * 20); if (b > 19) b = 19; if (b < 0) b = 0; h[b]++; }
      double m = 0, v = 0, c1 = 0;
      for (int i = 0; i < N; i++) m += x[i];
      m /= N;
      for (int i = 0; i < N; i++) v += (x[i] - m) * (x[i] - m);
      for (int i = 1; i < N; i++) c1 += (x[i] - m) * (x[i - 1] - m);
      /* KS from the histogram CDF at bin edges (fine enough for 20 bins) */
      double cdf = 0, ks = 0;
      for (int b = 0; b < 20; b++) { cdf += (double)h[b] / N; double d = fabs(cdf - (b + 1) / 20.0); if (d > ks) ks = d; }
      for (int b = 0; b < 20; b++) printf("%s,hist,%d,%.5f\n", on[g], b, h[b] * 20.0 / N);
      printf("%s,lag1,0,%.4f\n%s,ks,0,%.4f\n", on[g], c1 / v, on[g], ks);
    }
  }
  else { fprintf(stderr, "unknown experiment %s\n", e); return 1; }
  return 0;
}
