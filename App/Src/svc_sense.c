/**
 * svc_sense.c - Sensing pipeline, run once per reading for the zone that
 * produced it (report Fig. 3 and "Proposed sensing algorithm" Steps 3-5).
 *   raw echo width -> temperature-compensated distance (Step 3)
 *   -> CTCC consistency test / gate / alpha-beta (ctcc.c, Steps 4-5)
 *   -> zone warning FSM (zone_fsm.c) -> boost request to the scheduler
 *   -> fault detection (no echo edge / blocked) -> CSV log
 * CTCC-DA adds Step 6 per zone (ida.c): lock-aware erasure before the tracker,
 * observation of every reading (including the listening tail beyond 2.5 m),
 * the lock estimate (at most every 200 ms per zone) and the hand-over of the
 * locks to the scheduler, which steers the trigger offsets around them.
 * Bench experiments (CLI EXP) count ghost and correct-track frames here.
 */
#include "services.h"
#include "ctcc.h"
#include "ida.h"
#include "perf.h"
#include "zone_fsm.h"
#include "params.h"
#include "sched.h"
#include "drivers.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <string.h>
#include <math.h>

extern QueueHandle_t g_raw_q;

static ctcc_track_t s_tr[NZ];
static zfsm_t       s_zf[NZ];
static uint8_t      s_noedge[NZ], s_blocked[NZ];
static uint8_t      s_mode = 0xFF;
static uint32_t     s_last_t[NZ];
static ida_t        s_ida[NZ];
static ida_avoid_t  s_av[NZ];
static uint32_t     s_ida_last_est[NZ];

volatile perf_t g_perf[PERF_COUNT];
const char *const g_perf_name[PERF_COUNT] = { "plan_slot (ISR)", "track_update", "ida_observe", "ida_estimate", "reading pipeline" };
void perf_reset(void) { taskENTER_CRITICAL(); memset((void *)g_perf, 0, sizeof(g_perf)); taskEXIT_CRITICAL(); }

/* bench experiment counters (CLI EXP) */
volatile uint32_t g_exp_frames, g_exp_ghost[NZ], g_exp_good, g_exp_wrong;
void exp_reset(void)
{
  taskENTER_CRITICAL();
  g_exp_frames = 0; g_exp_good = 0; g_exp_wrong = 0;
  for (int z = 0; z < NZ; z++) g_exp_ghost[z] = 0;
  taskEXIT_CRITICAL();
}
void sense_ida_stats(uint8_t z, uint8_t *nlock, float *P_ms, uint32_t *nl, uint32_t *nu)
{
  *nlock = s_av[z].n; *P_ms = s_av[z].n ? s_av[z].P[0] * 1e-3f : 0.0f;
  *nl = s_ida[z].n_lock; *nu = s_ida[z].n_unlock;
}

float speed_of_sound(float t) { return 331.3f + 0.606f * t; }

static void reset_all(void)
{
  for (int z = 0; z < NZ; z++) {
    uint8_t f = s_zf[z].fault;
    ctcc_track_reset(&s_tr[z]);
    zfsm_reset(&s_zf[z]);
    s_zf[z].fault = f;
    if (f) s_zf[z].state = ZS_UNKNOWN;
    s_noedge[z] = s_blocked[z] = 0;
    ida_reset(&s_ida[z]);
    memset(&s_av[z], 0, sizeof(s_av[z]));
    sched_set_avoid((uint8_t)z, &s_av[z]);
  }
}

static void publish(uint8_t z, const zone_out_t *o)
{
  taskENTER_CRITICAL();
  uint8_t old = g_zone[z].state;
  memcpy((void *)&g_zone[z], o, sizeof(*o));
  if (old != o->state) g_state_changed = 1;
  taskEXIT_CRITICAL();
  if (old != o->state) can_notify_change();
}

static void update_boost(void)
{
  uint8_t m = 0;
  for (int z = 0; z < NZ; z++) {
    uint8_t s = s_zf[z].state;
    if ((s == ZS_CLOSE || s == ZS_STOP) || ctcc_has_candidate(&s_tr[z])) m |= (uint8_t)(1u << z);
  }
  sched_set_boost(m);
}

static void cfgs(ctcc_track_cfg_t *tc, zfsm_cfg_t *zc, uint8_t mode)
{
  memset(tc, 0, sizeof(*tc));
  tc->vmax = g_p.vmax; tc->ec = g_p.ec_m; tc->gate = g_p.gate_m;
  tc->alpha = g_p.alpha; tc->beta = g_p.beta; tc->miss_drop = (uint8_t)g_p.miss_drop;
  tc->kf_q = g_p.kf_q;
  ctcc_preset(NULL, tc, mode);                       /* filter / tracker of the method */
  if (g_p.tracker >= 0.0f) tc->trk = (uint8_t)g_p.tracker;
  zc->th_far = g_p.th_far; zc->th_near = g_p.th_near; zc->th_close = g_p.th_close;
  zc->th_stop = g_p.th_stop; zc->hyst = g_p.hyst_m; zc->ttc_raise = g_p.ttc_raise_s;
  zc->ttc_stop = g_p.ttc_stop_s; zc->ttc_stop_exit = g_p.ttc_stop_exit_s;
  zc->recover = (uint8_t)g_p.recover_frames;
}

static void on_frame(const raw_reading_t *r)
{
  if (r->mode != s_mode) {            /* A/B switch: start every zone fresh */
    s_mode = r->mode;
    reset_all();
    for (int z = 0; z < NZ; z++) {
      zone_out_t o = {0};
      o.state = s_zf[z].state; o.fault = s_zf[z].fault; o.ttc = -1; o.raw_d = -1;
      publish((uint8_t)z, &o);
    }
  }
  g_frame = r->frame;
  /* bench experiment counters: an empty zone with a track is a ghost frame;
   * the HIL zone is scored against the virtual target */
  g_exp_frames++;
  for (int z = 0; z < NZ; z++) {
    int hz = (g_p.hil_mode >= 0.5f) && z == (int)g_p.hil_zone;
    if (!s_tr[z].conf) continue;
    if (!hz || g_p.hil_d_m >= 4.0f) g_exp_ghost[z]++;
    else if (fabsf(s_tr[z].dhat - sched_hil_truth(s_tr[z].tlast)) <= 0.10f) g_exp_good++;
    else g_exp_wrong++;
  }
  if ((int)g_p.log_level >= 1) {
    char st[NZ + 1];
    uint8_t conf = 0;
    for (int z = 0; z < NZ; z++) { st[z] = (char)('0' + s_zf[z].state); if (s_tr[z].conf) conf |= (uint8_t)(1u << z); }
    st[NZ] = 0;
    log_printf("F,%lu,%lu,%u,%u,%s,%02X,%d,%lu\r\n", (unsigned long)xTaskGetTickCount(),
               (unsigned long)r->frame, s_mode, (unsigned)g_sys, st, conf,
               (int)(g_temp_c * 10.0f), (unsigned long)r->t_trig_us);
  }
}

static ida_cfg_t s_icfg;
static void s_icfg_update(void)
{
  ida_default_cfg(&s_icfg);
  s_icfg.tol_us = g_p.ida_tol_us;
}

static void on_reading(const raw_reading_t *r)
{
  const uint32_t p0 = perf_now();
  const uint8_t z = r->zone;
  ctcc_track_cfg_t tc; zfsm_cfg_t zc;
  cfgs(&tc, &zc, s_mode == 0xFF ? r->mode : s_mode);

  /* Step 3: temperature-compensated distance */
  float T = (g_p.temp_comp >= 0.5f) ? g_temp_c : 20.0f;
  float c = speed_of_sound(T);
  int edge_ok = (r->kind != RD_NOEDGE);
  int valid = 0;
  float d = -1.0f;
  if (r->kind == RD_ECHO) {
    d = c * (float)r->width_us * 0.5e-6f;
    valid = (d >= 0.02f && d <= g_p.range_max_m);
  }

  /* Fault detection (R8): no echo edge, or blocked face, for fault_frames readings */
  s_noedge[z] = edge_ok ? 0 : (uint8_t)(s_noedge[z] < 255 ? s_noedge[z] + 1 : 255);
  s_blocked[z] = (r->kind == RD_ECHO && d < g_p.blocked_m) ? (uint8_t)(s_blocked[z] < 255 ? s_blocked[z] + 1 : 255) : 0;
  if (!s_zf[z].fault && (s_noedge[z] >= (uint8_t)g_p.fault_frames || s_blocked[z] >= (uint8_t)g_p.fault_frames)) {
    zfsm_set_fault(&s_zf[z]);
    ctcc_track_reset(&s_tr[z]);
    taskENTER_CRITICAL(); g_zone_fault_mask |= (uint8_t)(1u << z); taskEXIT_CRITICAL();
  } else if (s_zf[z].fault && edge_ok && s_blocked[z] == 0) {
    if (zfsm_valid_reading(&s_zf[z], &zc)) {
      taskENTER_CRITICAL(); g_zone_fault_mask &= (uint8_t)~(1u << z); taskEXIT_CRITICAL();
    }
  }

  /* Steps 4-6: erasure (CTCC-DA), CTCC or baseline filter, IDA observation */
  ctcc_result_t res = CTCC_NONE;
  float ttc = -1.0f;
  const int use_ida = ((s_mode == 0xFF ? r->mode : s_mode) == MODE_CTCC_DA) && g_p.ida_enable >= 0.5f;
  if (!s_zf[z].fault) {
    s_icfg_update();
    int erased = use_ida && valid && ida_explains(&s_av[z], r->t_trig_us, r->width_us, s_icfg.tol_us);
    uint32_t c0 = perf_now();
    if (!erased) res = ctcc_track_update(&s_tr[z], &tc, r->t_trig_us, valid, d);
    perf_add(PERF_TRACK, c0);
    ttc = ctcc_ttc(&s_tr[z]);
    if (use_ida && edge_ok) {
      c0 = perf_now();
      int trk = (res == CTCC_ACCEPTED || res == CTCC_CONFIRMED);
      ida_observe(&s_ida[z], &s_icfg, r->t_trig_us, r->kind == RD_ECHO, r->width_us, trk);
      perf_add(PERF_IDA_OBS, c0);
      if (s_ida[z].nnew >= 3 && (uint32_t)(r->t_trig_us - s_ida_last_est[z]) > 200000u) {
        s_ida_last_est[z] = r->t_trig_us;
        c0 = perf_now();
        ida_estimate(&s_ida[z], &s_icfg);
        perf_add(PERF_IDA_EST, c0);
      }
      ida_snapshot(&s_ida[z], &s_av[z]);
      sched_set_avoid(z, &s_av[z]);
    }
  }
  uint8_t st = zfsm_update(&s_zf[z], &zc, s_tr[z].conf, s_tr[z].dhat, ttc);

  zone_out_t o;
  o.state = st; o.confirmed = s_tr[z].conf; o.candidate = (uint8_t)ctcc_has_candidate(&s_tr[z]);
  o.fault = s_zf[z].fault; o.d = s_tr[z].dhat; o.v = s_tr[z].vhat; o.ttc = ttc;
  o.raw_d = valid ? d : -1.0f; o.t_us = r->t_trig_us;
  o.n_read = g_zone[z].n_read + 1u;
  o.last_dt_us = s_last_t[z] ? (r->t_trig_us - s_last_t[z]) : 0u;
  s_last_t[z] = r->t_trig_us;
  publish(z, &o);
  update_boost();
  perf_add(PERF_PIPE, p0);

  if ((int)g_p.log_level == 1) {
    /* R,tick_ms,frame,zone,mode,kind,width_us,raw_mm,result,conf,d_mm,v_mm_s,ttc_ms,state,t_trig_us */
    log_printf("R,%lu,%lu,%u,%u,%u,%lu,%d,%s,%u,%d,%d,%d,%u,%lu\r\n",
               (unsigned long)xTaskGetTickCount(), (unsigned long)r->frame, z, r->mode, r->kind,
               (unsigned long)r->width_us, valid ? (int)(d * 1000.0f) : -1, ctcc_result_name[res],
               o.confirmed, (int)(o.d * 1000.0f), (int)(o.v * 1000.0f),
               ttc >= 0 ? (int)(ttc * 1000.0f) : -1, st, (unsigned long)r->t_trig_us);
  }
}

void sense_task(void *arg)
{
  (void)arg;
  raw_reading_t r;
  for (int z = 0; z < NZ; z++) { ctcc_track_reset(&s_tr[z]); zfsm_reset(&s_zf[z]); }
  for (;;) {
    if (xQueueReceive(g_raw_q, &r, portMAX_DELAY) != pdTRUE) continue;
    switch (r.kind) {
      case RD_FRAME:    on_frame(&r); break;
      case RD_SETFAULT:
        for (int z = 0; z < NZ; z++) if (r.width_us & (1u << z)) { zfsm_set_fault(&s_zf[z]); ctcc_track_reset(&s_tr[z]); }
        taskENTER_CRITICAL(); g_zone_fault_mask = (uint8_t)r.width_us; taskEXIT_CRITICAL();
        for (int z = 0; z < NZ; z++) { zone_out_t o = {0}; o.state = s_zf[z].state; o.fault = s_zf[z].fault; o.ttc = -1; o.raw_d = -1; publish((uint8_t)z, &o); }
        update_boost();
        break;
      case RD_RESET:
        reset_all();
        for (int z = 0; z < NZ; z++) { zone_out_t o = {0}; o.state = s_zf[z].state; o.fault = s_zf[z].fault; o.ttc = -1; o.raw_d = -1; publish((uint8_t)z, &o); }
        update_boost();
        break;
      default:          on_reading(&r); break;
    }
  }
}
