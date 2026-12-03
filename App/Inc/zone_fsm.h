/**
 * zone_fsm.h - Zone warning state machine (report Fig. 6, Table 8).
 *  CLEAR -> FAR (<2.5 m) -> NEAR (<1.2 m) -> CLOSE (<0.6 m) -> STOP (<0.3 m or TTC<1 s)
 *  Downward moves need 5 cm of hysteresis; STOP exit also needs TTC > 1.5 s.
 *  TTC < 1.5 s raises the zone by one level. UNKNOWN on sensor fault,
 *  back to CLEAR after 10 valid readings.
 */
#ifndef ZONE_FSM_H
#define ZONE_FSM_H
#include <stdint.h>

typedef struct {
  float th_far, th_near, th_close, th_stop, hyst;
  float ttc_raise, ttc_stop, ttc_stop_exit;
  uint8_t recover;
} zfsm_cfg_t;

typedef struct {
  uint8_t dist_level;   /* 0 CLEAR .. 4 STOP, distance only, with hysteresis */
  uint8_t ttc_latched;  /* TTC-driven STOP latch */
  uint8_t state;        /* zstate_t output */
  uint8_t fault;
  uint8_t valid_count;
} zfsm_t;

void    zfsm_reset(zfsm_t *z);
/* confirmed: track exists; d metres; ttc seconds (<0 none). Returns state. */
uint8_t zfsm_update(zfsm_t *z, const zfsm_cfg_t *c, int confirmed, float d, float ttc);
void    zfsm_set_fault(zfsm_t *z);
/* call for every reading with an echo edge while in fault; returns 1 when recovered */
int     zfsm_valid_reading(zfsm_t *z, const zfsm_cfg_t *c);

#endif
