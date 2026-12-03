/**
 * app.h - Types and shared state used across the application.
 */
#ifndef APP_H
#define APP_H
#include <stdint.h>
#include "board.h"

enum { Z_RL = 0, Z_RCL, Z_RCR, Z_RR, Z_FL, Z_FR };
extern const char *const g_zone_name[NZ];

/* Zone warning states (report Table 8) */
typedef enum { ZS_CLEAR = 0, ZS_FAR, ZS_NEAR, ZS_CLOSE, ZS_STOP, ZS_UNKNOWN } zstate_t;
/* System states (report Table 7) */
typedef enum { SYS_INIT = 0, SYS_SELFTEST, SYS_STANDBY, SYS_ACTIVE, SYS_DEGRADED, SYS_SAFE } sysstate_t;
/* Measurement method (A/B switch, parameter "mode") */
typedef enum { MODE_PROPOSED = 0, MODE_SEQ_RAW = 1, MODE_SEQ_MEDIAN = 2, MODE_BASE = 3,
               MODE_CTCC_DA = 4, MODE_EERUF = 5, MODE_MOFN = 6, MODE_RAND = 7, MODE_COUNT = 8 } pa_mode_t;

extern const char *const g_zstate_name[];
extern const char *const g_sys_name[];
extern const char *const g_mode_name[];

/* Raw event produced by the capture/scheduler interrupts */
typedef enum { RD_ECHO = 0, RD_TIMEOUT, RD_NOEDGE, RD_FRAME } rd_kind_t;
typedef struct {
  uint8_t  zone;
  uint8_t  kind;      /* rd_kind_t */
  uint8_t  slot;
  uint8_t  mode;      /* pa_mode_t latched for the frame */
  uint32_t t_trig_us; /* TIM5 time of the trigger (or of frame start for RD_FRAME) */
  uint32_t width_us;  /* echo pulse width, RD_ECHO only */
  uint32_t frame;
} raw_reading_t;

/* Published per-zone result */
typedef struct {
  uint8_t  state;      /* zstate_t */
  uint8_t  confirmed;  /* track confirmed */
  uint8_t  candidate;  /* unconfirmed candidate exists */
  uint8_t  fault;
  float    d;          /* tracked distance [m] */
  float    v;          /* closing speed [m/s], negative = approaching */
  float    ttc;        /* [s], <0 when not approaching */
  float    raw_d;      /* last raw distance [m], <0 when none */
  uint32_t t_us;       /* time of last reading */
  uint32_t n_read;     /* readings so far */
  uint32_t last_dt_us; /* interval between the last two readings (refresh) */
} zone_out_t;

/* Shared state (written by one task, read by others; copied under critical section) */
extern volatile zone_out_t g_zone[NZ];
extern volatile sysstate_t g_sys;
extern volatile uint8_t    g_reverse;
extern volatile float      g_temp_c;
extern volatile uint8_t    g_temp_ok;
extern volatile uint32_t   g_frame;
extern volatile uint8_t    g_zone_fault_mask; /* bit z = sensor fault */
extern volatile uint8_t    g_state_changed;   /* set when any zone state changes (CAN event) */

void app_start(void);           /* creates tasks, starts the kernel */
void app_get_zones(zone_out_t out[NZ]);
float speed_of_sound(float temp_c);
uint32_t now_us(void);
void delay_us(uint32_t us);

#endif
