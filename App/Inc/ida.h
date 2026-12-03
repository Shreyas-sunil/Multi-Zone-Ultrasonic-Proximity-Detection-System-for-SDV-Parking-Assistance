/**
 * ida.h - Interference Detect-and-Avoid (IDA) for trigger-only ultrasonic modules.
 *
 * ======================  NOVEL CONTRIBUTION OF THIS PROJECT  ======================
 * Prior work rejects ultrasonic crosstalk by randomising or coding the transmit
 * pulses and then filtering what comes back (Shin, Kim and Choi, IEEE TIM 2019,
 * doi 10.1109/TIM.2018.2863999; EERUF, Borenstein and Koren 1995; random trigger
 * timing, Singh et al. 2020). It never looks at WHEN the interference arrives.
 * IDA does, on a plain HC-SR04 that only reports the first pulse it hears:
 * it learns the periodic interferers from the module's idle listening tail,
 * then moves its own trigger so their pulses miss the range window.
 * Cost on the STM32F407: about 2 kB flash, 300 B RAM per zone.
 * ==================================================================================
 *
 * Plain C, no HAL: the same file runs on the STM32 and in tools/host_test.
 *
 * Idea. A neighbouring sensor that fires periodically (period P, unknown phase)
 * produces pulses at our receiver at times a_k = a_0 + k P. An HC-SR04 reports
 * the FIRST pulse it hears after its own trigger, and it keeps listening until
 * its own timeout (about 38 ms), well beyond the 2.5 m working range (14.6 ms).
 *
 *  1. Observe.  Every reading tells us (a) whether a pulse was heard and when
 *     (trigger time + echo width) and (b) for how long the receiver listened
 *     and heard nothing. Pulses that land in the "listening tail" beyond the
 *     working range are harmless to ranging but still observable.
 *  2. Estimate. Pairwise hypothesis voting: every pair of unexplained arrivals
 *     (i, j) proposes periods P = (a_j - a_i)/n inside [pmin, pmax]. Each
 *     hypothesis is scored as  hits - lambda * conflicts,  where a hit is an
 *     arrival within tol of the predicted pulse train and a conflict is a
 *     predicted pulse that fell inside a stretch where the receiver listened
 *     and heard nothing. Conflicts reject sub-harmonics (P/2, P/3), which
 *     would otherwise fit every arrival. The winner is refined by least squares.
 *  3. Track.    Each new reading re-anchors a lock when its arrival matches the
 *     prediction; predicted pulses that should have been heard but were not
 *     count as misses and release the lock.
 *  4. Avoid.    The scheduler redraws the chaotic trigger offset until no
 *     predicted pulse falls inside the working-range window. The pulse then
 *     lands in the listening tail, where it keeps the lock alive. If no clean
 *     offset is found the random draw is kept (never a fixed one).
 *  5. Erase.    A reading whose echo matches a predicted pulse is not passed
 *     to the tracker.
 */
#ifndef IDA_H
#define IDA_H
#include <stdint.h>

#define IDA_NOBS  32   /* readings kept per zone */
#define IDA_MAXI  3    /* periodic interferers tracked per zone */

typedef struct {
  uint32_t t;        /* trigger time [us] */
  uint16_t end;      /* receiver stopped listening at t + end [us] */
  uint8_t  heard;    /* 1 = a pulse ended the window at t + end (not our track) */
  uint8_t  expl;     /* 1 = arrival explained by a lock (not used for new estimates) */
} ida_obs_t;

typedef struct {
  float    P;        /* period [us] */
  uint32_t anchor;   /* time of a recent pulse arrival [us] */
  uint8_t  locked;
  uint8_t  miss;
  uint16_t hits;
} ida_lock_t;

typedef struct {
  ida_obs_t  o[IDA_NOBS];
  uint8_t    head, n, nnew;
  ida_lock_t L[IDA_MAXI];
  uint32_t   n_lock, n_unlock;      /* statistics */
} ida_t;

typedef struct {
  float   pmin_us, pmax_us;   /* period search range, default 25..100 ms */
  float   tol_us;             /* arrival match tolerance, default 300 us */
  float   listen0_us;         /* receiver blind time after trigger, default 600 us */
  float   tail_us;            /* widths above this are module time-outs, default 30 ms */
  float   lambda;             /* conflict weight, default 1.0 */
  uint8_t min_hits;           /* arrivals needed to lock, default 6 */
  uint8_t miss_unlock;        /* missed predicted pulses that release a lock, default 6 */
} ida_cfg_t;

/* Snapshot handed to the scheduler (safe to copy into an ISR) */
typedef struct {
  uint8_t  n;
  float    P[IDA_MAXI];
  uint32_t anchor[IDA_MAXI];
} ida_avoid_t;

void  ida_default_cfg(ida_cfg_t *c);
void  ida_reset(ida_t *s);
/* One reading. echo = an echo edge ended the window; width_us = its width;
 * track_echo = the tracker accepted this echo as the real target. */
void  ida_observe(ida_t *s, const ida_cfg_t *c, uint32_t t_trig, int echo, uint32_t width_us, int track_echo);
/* Try to lock new interferers from unexplained arrivals; returns locks held.
 * Cost: a few thousand multiply-adds, run at most a few times per second. */
int   ida_estimate(ida_t *s, const ida_cfg_t *c);
void  ida_snapshot(const ida_t *s, ida_avoid_t *a);
/* 1 if a locked interferer predicts a pulse within tol of width w: the reading
 * is then erased (not given to the tracker), because it says nothing about the
 * zone: either it is the interferer itself or the interferer masked the echo. */
int   ida_explains(const ida_avoid_t *a, uint32_t t_trig, uint32_t w, float tol);
/* First predicted arrival in [lo, hi] us after t_trig, or a value > hi if none. */
float ida_first_arrival(const ida_avoid_t *a, uint32_t t_trig, float lo, float hi);

#endif
