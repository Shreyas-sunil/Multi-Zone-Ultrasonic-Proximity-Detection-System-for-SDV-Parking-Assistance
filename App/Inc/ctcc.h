/**
 * ctcc.h - Chaotic-Trigger Consistency-Checked ranging (CTCC) and CTCC-DA
 *
 * ======================  NOVEL CONTRIBUTION OF THIS PROJECT  ======================
 *  CTCC     adapts the base paper to a trigger-only sensor (chaos moves from the
 *           pulse to the trigger instant; correlation becomes a 3-reading test).
 *  CTCC-DA  adds Interference Detect-and-Avoid (ida.h): the sensor learns the
 *           periodic interferers around it and steers its own trigger away
 *           from them, then erases what it could not avoid.
 *  Both run on stock HC-SR04 modules and an STM32F407, no extra hardware.
 * ==================================================================================
 *
 * Base paper: Shin et al. (IEEE TIM 2019, doi 10.1109/TIM.2018.2863999) reject crosstalk by
 * placing ultrasonic pulses at chaotic positions in time (CPPM) and correlating
 * the received waveform. An HC-SR04 gives no waveform, so CTCC moves the chaos
 * to the trigger instant and replaces correlation with a test across readings.
 *
 *  Step 1  Paired slots       : three 55 ms slots per frame, two far-apart
 *                               sensors per slot (RL+RR, RCL+FL, RCR+FR);
 *                               close / candidate zones also fire in every slot.
 *  Step 2  Chaotic offset     : t = t_slot + J * x,  x <- r x (1 - x).
 *                               Option (param "ofs_kind" = 2): y = (2/pi) asin(sqrt(x))
 *                               maps the map's arcsine-shaped density to a uniform
 *                               one. Tested in simulation (E1, E3, E7): it does NOT
 *                               help, so the raw logistic offsets stay the default.
 *  Step 3  Temperature        : d = c(T) t / 2 (done by the caller).
 *  Step 4  Consistency test   : 3 readings, speeds <= v_max, third within e_c
 *                               of the line through the first two.
 *  Step 5  Tracker + TTC      : fixed-gain alpha-beta with a 6 cm gate (default).
 *                               Option (param "tracker" = 1): constant-velocity
 *                               Kalman filter over the true, irregular reading
 *                               interval with a chi-square gate clamped to
 *                               [gate_min, gate_max]. In simulation it tracks a
 *                               braking target better at >= 1 m/s but gives a
 *                               noisier TTC at 0.3 m/s, so it is not the default.
 *  Step 6  Detect-and-avoid   : CTCC-DA only, see ida.h. The planner moves a
 *                               zone's chaotic offset so that no pulse of a
 *                               locked periodic interferer lands in its range
 *                               window.
 *  Step 7  Yield rule         : two CTCC-DA cars. On a detected conflict a car
 *                               moves its trigger with probability p ("yield_p")
 *                               and otherwise holds it, so two cars that react
 *                               to each other cannot keep chasing one another.
 *                               With s the chance that a new offset is clean, a
 *                               conflict clears in 1/(2 p (1-p) s) frames on
 *                               average, minimal at p = 1/2 (2/s frames).
 *
 * Comparison modes on the same hardware (parameter "mode"):
 *   0 CTCC (v1)    1 sequential raw    2 sequential median-3
 *   3 base paper adapted (chaotic offsets, raw readings)
 *   4 CTCC-DA (this version, default)
 *   5 EERUF  (Borenstein and Koren 1995: alternating trigger delays, a reading is
 *             accepted only if it agrees with the previous one, allowing v_max motion)
 *   6 M-of-N (paired chaotic slots, report when 3 of the last 5 readings agree
 *             within mofn_tol + v_max * dt; industry-style persistence filter)
 *   7 Random trigger (Singh et al. 2020: uniform random offsets, raw readings)
 *
 * No HAL dependency: tools/host_test builds this file on a PC.
 */
#ifndef CTCC_H
#define CTCC_H
#include <stdint.h>
#include "ida.h"

#define CTCC_NZ        6
#define CTCC_MAX_FIRE  6

enum { CM_CTCC = 0, CM_SEQ_RAW = 1, CM_SEQ_MEDIAN = 2, CM_BASE = 3, CM_CTCC_DA = 4,
       CM_EERUF = 5, CM_MOFN = 6, CM_RANDTRIG = 7, CM_COUNT = 8 };

/* trigger-offset generators */
enum { OFS_NONE = 0, OFS_LOGISTIC = 1, OFS_EQUAL = 2, OFS_UNIFORM = 3, OFS_ALTERNATE = 4 };
/* reading filters */
enum { FLT_RAW = 0, FLT_MEDIAN3 = 1, FLT_EERUF = 2, FLT_MOFN = 3, FLT_CTCC = 4 };
/* trackers used by FLT_CTCC */
enum { TRK_AB = 0, TRK_KF = 1 };

/* ---------- Steps 1, 2, 6: slot planner ---------- */

typedef struct {
  uint8_t  mode;
  float    slot_ms;       /* 55 */
  float    jitter_ms;     /* J, 15 */
  float    r;             /* 3.99 */
  float    seq_slot_ms;   /* 60 */
  float    dither_ms;     /* 0 */
  uint8_t  boost_enable;
  uint16_t reseed_every;  /* 1000 */
  /* filled by ctcc_preset(), may be overridden for ablation */
  uint8_t  paired;        /* 1 paired slots, 0 sequential */
  uint8_t  ofs;           /* OFS_* */
  uint8_t  avoid;         /* use IDA locks */
  uint8_t  boost_modes;   /* boost allowed in this mode */
  float    avoid_hi_us;   /* window kept free of predicted pulses, 15000 */
  float    yield_p;       /* two-car yield rule: probability of moving on a conflict (0.05..1, 1 = always) */
} ctcc_sched_cfg_t;

typedef struct {
  float    x[CTCC_NZ];
  uint16_t iter[CTCC_NZ];
  uint8_t  alt[CTCC_NZ];
  uint32_t ps;                     /* xorshift state (uniform offsets, dither) */
  uint32_t (*rng)(void *ctx);      /* seeding source (hardware RNG on the board) */
  void    *ctx;
  uint32_t n_avoid, n_avoid_fail, n_yield;  /* statistics */
} ctcc_chaos_t;

typedef struct {
  uint8_t  n;
  uint8_t  zone[CTCC_MAX_FIRE];
  uint32_t offset_us[CTCC_MAX_FIRE];  /* sorted ascending */
  uint32_t slot_len_us;
} ctcc_slot_plan_t;

extern const uint8_t ctcc_pairs[3][2];
extern const char *const ctcc_mode_name[CM_COUNT];

void     ctcc_chaos_init(ctcc_chaos_t *c, uint32_t (*rng)(void *), void *ctx);
float    ctcc_chaos_next(ctcc_chaos_t *c, uint8_t zone, float r, uint16_t reseed_every);
float    ctcc_offset_frac(ctcc_chaos_t *c, const ctcc_sched_cfg_t *cfg, uint8_t zone);
uint8_t  ctcc_slots_per_frame(const ctcc_sched_cfg_t *cfg);
/* t_slot_us: absolute slot start (needed only when avoiding);
 * av: per-zone IDA snapshots or NULL. */
void     ctcc_plan_slot(const ctcc_sched_cfg_t *cfg, ctcc_chaos_t *c, uint8_t slot,
                        uint8_t boost_mask, uint32_t t_slot_us, const ida_avoid_t *av,
                        ctcc_slot_plan_t *out);

/* ---------- Steps 4, 5: filters and trackers ---------- */

typedef struct {
  uint8_t mode;
  float   vmax, ec, gate, alpha, beta;
  uint8_t miss_drop;
  /* filled by ctcc_preset() */
  uint8_t flt, trk;
  float   kf_q;        /* white-acceleration PSD [m^2/s^3], 0.02 */
  float   kf_r;        /* reading noise std [m], 0.005 */
  float   kf_gamma;    /* chi-square gate, 9 (3 sigma) */
  float   gate_min, gate_max;  /* 0.02, 0.10 m */
  float   eeruf_tol;   /* m, 0.03 */
  uint8_t mofn_m, mofn_n;      /* 3, 5 */
  float   mofn_tol;    /* m, 0.05 */
} ctcc_track_cfg_t;

typedef struct {
  uint32_t ht[3];
  float    hd[3];
  uint8_t  nh;
  uint8_t  conf;
  float    dhat, vhat;
  float    P11, P12, P22;    /* Kalman covariance */
  uint32_t tlast;
  uint8_t  miss;
  float    med[5];           /* median-3 / M-of-N buffer */
  uint32_t mt[5];            /* M-of-N reading times */
  uint8_t  nmed;
  float    dprev; uint32_t tprev; uint8_t prev_ok;   /* EERUF */
} ctcc_track_t;

typedef enum {
  CTCC_NONE = 0, CTCC_CANDIDATE, CTCC_CONFIRMED, CTCC_ACCEPTED,
  CTCC_REJECTED, CTCC_MISS, CTCC_LOST, CTCC_RAW
} ctcc_result_t;

extern const char *const ctcc_result_name[];

/* Fill paired/ofs/avoid/flt/trk and method defaults for mode. */
void          ctcc_preset(ctcc_sched_cfg_t *sc, ctcc_track_cfg_t *tc, uint8_t mode);
void          ctcc_track_reset(ctcc_track_t *t);
ctcc_result_t ctcc_track_update(ctcc_track_t *t, const ctcc_track_cfg_t *cfg,
                                uint32_t t_us, int valid, float d);
float         ctcc_ttc(const ctcc_track_t *t);
static inline int ctcc_has_candidate(const ctcc_track_t *t) { return !t->conf && t->nh > 0; }

#endif
