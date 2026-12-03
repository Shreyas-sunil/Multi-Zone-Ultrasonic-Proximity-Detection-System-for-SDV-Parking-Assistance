/*
 * simcore.h - Software-in-the-loop model used for every simulated result in the
 * report. It drives the firmware's own App/Src/ctcc.c, ida.c and zone_fsm.c
 * (compiled for the PC) with a timing model of the HC-SR04 and its surroundings.
 *
 * Receiver model (one zone, RL): after a trigger at t the module is blind for
 * L0 = 0.6 ms, then reports the FIRST pulse it hears before its own time-out
 * (38 ms): the target echo at t + 2 D / c (+ Gaussian range noise, dropped with
 * probability p_drop) or any interferer pulse that arrives and is detected
 * (probability p_det per pulse). All results from this model are SIMULATED.
 */
#ifndef SIMCORE_H
#define SIMCORE_H
#include <stdint.h>

enum { INTF_PERIODIC = 0, INTF_JITTER = 1, INTF_RANDOM = 2, INTF_CTCCCAR = 3 };

typedef struct {
  int    type;
  double P;        /* s, period (periodic, jitter) */
  double jit;      /* s, +- uniform jitter (type 1) */
  double dist;     /* m, path length to our receiver */
  double pdet;     /* probability that a pulse in the window is detected */
} intf_t;

typedef struct {
  int    mode;                  /* CM_* */
  /* ablation overrides, -1 = keep the mode's preset */
  int    ofs, avoid, flt, trk, boost;
  float  ec, gate, eeruf_tol, mofn_tol, jitter_ms, kf_q, yield_p;   /* <=0 keep default */
  /* world */
  int    nint;
  intf_t in[4];
  int    target;                /* 0 none, 1 static, 2 approaching, 3 approaching and braking */
  double d0, v, acc;            /* m, m/s (approach speed), m/s^2 (braking) */
  double sigma;                 /* m, range noise std */
  double pdrop;                 /* probability that the target echo is missed */
  int    frames;
  uint32_t seed;
} simcfg_t;

typedef struct {
  double ghost_rate;      /* empty zone: frames reporting an obstacle */
  double avail;           /* target: frames with a track within 10 cm of truth */
  double wrong_rate;      /* target: frames with a track > 10 cm from truth */
  double conf_delay;      /* s, first correct confirmation (static target) */
  double ttc_rel_rmse;    /* moving: RMS relative TTC error, 2.0 .. 0.5 m */
  double ttc_n;
  double d_rmse;          /* m, tracked distance error while correct */
  double stop_late;       /* s, STOP warning time minus ideal (TTC 1 s or 0.3 m) */
  double refresh_hz;      /* readings of the zone per second */
  double lock_frac;       /* share of readings with an IDA lock held */
  double avoid_fail;      /* share of planned triggers where no clean offset existed */
  long   readings;
} simres_t;

void sim_default(simcfg_t *c, int mode);
void sim_run(const simcfg_t *c, simres_t *r);

#endif
