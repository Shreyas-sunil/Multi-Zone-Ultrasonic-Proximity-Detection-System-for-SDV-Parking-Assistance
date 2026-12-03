/**
 * params.h - Run-time parameter table (report: "CAN message and parameter
 * service", requirement R9). Every constant of the method is here so it can
 * be tuned over UART or CAN without reflashing (SDV-style service).
 * Edits go to a pending copy and take effect at the next frame boundary.
 * COMMIT stores the table with a version number and a hardware CRC32 in
 * flash sector 11 (0x080E0000).
 */
#ifndef PARAMS_H
#define PARAMS_H
#include <stdint.h>

typedef struct {
  float mode;            /* 0 CTCC v1, 1 sequential raw, 2 sequential median-3, 3 base paper (chaotic only),
                            4 CTCC-DA (default), 5 EERUF, 6 3-of-5, 7 random trigger */
  float slot_ms;         /* proposed slot length */
  float jitter_ms;       /* J, max chaotic offset */
  float logistic_r;      /* r of the logistic map */
  float vmax;            /* m/s, consistency test */
  float ec_m;            /* m, straight-line tolerance */
  float gate_m;          /* m, prediction gate */
  float miss_drop;       /* misses that drop a track */
  float alpha;
  float beta;
  float range_max_m;     /* readings beyond this count as "no echo" */
  float th_far;          /* zone thresholds, m */
  float th_near;
  float th_close;
  float th_stop;
  float hyst_m;          /* downward hysteresis */
  float ttc_raise_s;     /* TTC below this raises the zone one level */
  float ttc_stop_s;      /* TTC below this -> STOP */
  float ttc_stop_exit_s; /* STOP exit needs TTC above this */
  float seq_slot_ms;     /* baseline slot per sensor */
  float intf_mask;       /* bit0 interferer A (PE5), bit1 B (PE6) */
  float intf_period_ms;  /* interferer firing period */
  float log_level;       /* 0 off, 1 readings + frames, 2 frames only */
  float fault_frames;    /* no-edge readings in a row that flag a fault */
  float recover_frames;  /* valid readings in a row that clear it */
  float temp_default_c;  /* used when the DS18B20 is missing */
  float temp_comp;       /* 1 = use DS18B20, 0 = fixed 20 C */
  float boost;           /* 1 = read CLOSE/STOP/candidate zones every slot */
  float slot_dither_ms;  /* extra random slot length (0 = off) */
  float blocked_m;       /* readings shorter than this count as blocked sensor */
  float cli_crc;         /* 1 = UART commands must end with *HH (CRC-8) */
  float can_period_ms;   /* status frame period */
  float auto_reverse;    /* 1 = go ACTIVE right after self-test (bench use) */
  float oled_period_ms;
  /* ---- added with CTCC-DA (ids 34..) ---- */
  float ofs_kind;        /* -1 mode default, 0 none, 1 logistic, 2 equalised, 3 uniform PRNG, 4 alternate */
  float tracker;         /* -1 mode default, 0 alpha-beta, 1 Kalman */
  float ida_enable;      /* 1 = detect-and-avoid active in CTCC-DA */
  float ida_tol_us;      /* arrival match tolerance */
  float kf_q;            /* Kalman white-acceleration PSD */
  float hil_mode;        /* 1 = inject synthetic echoes on PC6 for zone hil_zone */
  float hil_zone;
  float hil_d_m;         /* virtual target distance at HIL start (>= 4 = none) */
  float hil_v_mps;       /* virtual approach speed (positive = closing) */
  float hil_intf_ms;     /* virtual periodic interferer period (0 = none) */
  float hil_intf_dist_m; /* virtual interferer path length */
  float yield_p;         /* two-car yield rule: probability of moving on a conflict (1 = always move) */
} params_t;

#define PARAM_COUNT ((int)(sizeof(params_t) / sizeof(float)))

typedef struct {
  const char *name;
  float def, min, max;
  uint8_t is_int;
} pdesc_t;

extern const pdesc_t g_pdesc[];
extern params_t g_p;            /* active table (read by all modules) */
extern uint32_t g_param_version;

void  params_init(void);                    /* load from flash or defaults */
int   params_find(const char *name_or_id);  /* -1 if unknown */
int   params_set(int id, float v);          /* 0 ok, 1 bad id, 2 out of range */
float params_get(int id);                   /* pending value */
void  params_apply_pending(void);           /* called at a frame boundary */
int   params_pending(void);
int   params_commit(void);                  /* 0 ok, else flash error */
void  params_defaults(void);
uint8_t params_loaded_from_flash(void);

#endif
