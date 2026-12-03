/**
 * zone_fsm.c - Zone warning state machine with hysteresis (see zone_fsm.h).
 */
#include "zone_fsm.h"

#define L_CLEAR 0
#define L_FAR   1
#define L_NEAR  2
#define L_CLOSE 3
#define L_STOP  4
#define L_UNKNOWN 5

void zfsm_reset(zfsm_t *z)
{
  z->dist_level = L_CLEAR; z->ttc_latched = 0; z->state = L_CLEAR;
  z->fault = 0; z->valid_count = 0;
}

static uint8_t level_for(float d, const zfsm_cfg_t *c, float h)
{
  if (d < c->th_stop + h)  return L_STOP;
  if (d < c->th_close + h) return L_CLOSE;
  if (d < c->th_near + h)  return L_NEAR;
  if (d < c->th_far + h)   return L_FAR;
  return L_CLEAR;
}

uint8_t zfsm_update(zfsm_t *z, const zfsm_cfg_t *c, int confirmed, float d, float ttc)
{
  if (z->fault) { z->state = L_UNKNOWN; return z->state; }

  if (!confirmed) {
    z->dist_level = L_CLEAR;
    z->ttc_latched = 0;
    z->state = L_CLEAR;
    return z->state;
  }

  /* distance level: move up immediately, move down only past threshold + hysteresis */
  uint8_t up = level_for(d, c, 0.0f);
  if (up >= z->dist_level) {
    z->dist_level = up;
  } else {
    uint8_t down = level_for(d, c, c->hyst);
    z->dist_level = (down < z->dist_level) ? down : z->dist_level;
  }

  /* TTC-driven STOP with its own hysteresis (enter < 1.0 s, leave > 1.5 s) */
  int has_ttc = ttc >= 0.0f;
  if (has_ttc && ttc < c->ttc_stop) z->ttc_latched = 1;
  else if (!has_ttc || ttc > c->ttc_stop_exit) z->ttc_latched = 0;

  uint8_t s = z->dist_level;
  if (has_ttc && ttc < c->ttc_raise && s < L_STOP) s++;    /* early warning */
  if (z->ttc_latched) s = L_STOP;
  z->state = s;
  return s;
}

void zfsm_set_fault(zfsm_t *z)
{
  z->fault = 1; z->valid_count = 0; z->state = L_UNKNOWN;
  z->dist_level = L_CLEAR; z->ttc_latched = 0;
}

int zfsm_valid_reading(zfsm_t *z, const zfsm_cfg_t *c)
{
  if (!z->fault) return 0;
  if (++z->valid_count >= c->recover) {
    z->fault = 0; z->valid_count = 0; z->state = L_CLEAR;
    return 1;
  }
  return 0;
}
