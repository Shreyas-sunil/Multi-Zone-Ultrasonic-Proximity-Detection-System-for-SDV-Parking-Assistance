/**
 * svc_system.c - System state machine (report Fig. 5, Table 7), the blue
 * user button and the DS18B20 temperature service.
 *
 * Blue button (PA0):
 *   short press (< 1 s)  : next method: sequential -> base paper -> novel CTCC -> sequential
 *                          (blue LED = sequential, orange = base paper, green = CTCC)
 *   long press (>= 1.5 s): reverse gear on/off (ACTIVE <-> STANDBY);
 *                          in SAFE STATE: re-run power-on init and self-test
 */
#include "services.h"
#include "params.h"
#include "sched.h"
#include "drivers.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

extern QueueHandle_t g_raw_q;

static volatile uint8_t s_retest_req;
static uint8_t s_prev_faults;

void sys_request_retest(void) { s_retest_req = 1; }
void sys_set_reverse(uint8_t on) { g_reverse = on ? 1 : 0; }

const char *sys_mode_text(void) { return g_mode_name[(int)g_p.mode]; }

void sys_set_mode(uint8_t mode)
{
  if (mode >= MODE_COUNT) return;
  params_set(0, (float)mode);
  if (!sched_running()) params_apply_pending();   /* else applied at the next frame */
  hmi_event_mode(mode);
  log_printf("# mode -> %s\r\n", g_mode_name[mode]);
}

static void send_cmd(uint8_t kind, uint32_t mask)
{
  raw_reading_t r = {0};
  r.kind = kind; r.zone = 0xFF; r.width_us = mask;
  xQueueSend(g_raw_q, &r, pdMS_TO_TICKS(50));
}

static void enter(sysstate_t s)
{
  if (g_sys != s) log_printf("# system %s -> %s\r\n", g_sys_name[g_sys], g_sys_name[s]);
  g_sys = s;
}

/* ---- button ---- */
typedef enum { BTN_NONE, BTN_SHORT, BTN_LONG } btn_ev_t;

static btn_ev_t button_poll(void)   /* called every 10 ms */
{
  static uint8_t stable, cnt;
  static uint32_t held_ms;
  static uint8_t long_sent;
  uint8_t raw = (BTN_PORT->IDR & BTN_PIN) ? 1 : 0;
  if (raw != stable) { if (++cnt >= 3) { stable = raw; cnt = 0; } }   /* 30 ms debounce */
  else cnt = 0;

  if (stable) {
    held_ms += 10;
    if (!long_sent && held_ms >= 1500) { long_sent = 1; return BTN_LONG; }
    return BTN_NONE;
  }
  btn_ev_t ev = BTN_NONE;
  if (held_ms > 0 && !long_sent && held_ms < 1000) ev = BTN_SHORT;
  held_ms = 0;
  long_sent = 0;
  return ev;
}

/* ---- temperature: every 5 s, conversion takes 750 ms ---- */
static void temp_service(uint32_t now_ms)
{
  static uint32_t t_next = 0, t_read = 0;
  static uint8_t converting = 0;
  if (!converting && (int32_t)(now_ms - t_next) >= 0) {
    if (ds18b20_start() == 0) { converting = 1; t_read = now_ms + 800; }
    else { g_temp_ok = 0; g_temp_c = g_p.temp_default_c; }
    t_next = now_ms + 5000;
  }
  if (converting && (int32_t)(now_ms - t_read) >= 0) {
    float t;
    converting = 0;
    if (ds18b20_read(&t) == 0 && t > -40.0f && t < 85.0f) { g_temp_c = t; g_temp_ok = 1; }
    else { g_temp_ok = 0; g_temp_c = g_p.temp_default_c; }
  }
}

void system_task(void *arg)
{
  (void)arg;
  TickType_t last = xTaskGetTickCount();
  uint32_t t_state = 0;
  g_temp_c = g_p.temp_default_c;
  enter(SYS_INIT);

  for (;;) {
    xTaskDelayUntil(&last, pdMS_TO_TICKS(10));
    uint32_t now = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
    btn_ev_t ev = button_poll();

    /* short press works in every state: A/B method switch */
    if (ev == BTN_SHORT) {
      int m = (int)g_p.mode;
      /* SEQ -> BASE -> CTCC -> CTCC-DA -> SEQ (other modes only from the CLI) */
      sys_set_mode(m == MODE_SEQ_RAW ? MODE_BASE : m == MODE_BASE ? MODE_PROPOSED :
                   m == MODE_PROPOSED ? MODE_CTCC_DA : MODE_SEQ_RAW);
    }

    if (g_sys != SYS_SELFTEST && g_sys != SYS_INIT) temp_service(now);

    switch (g_sys) {
    case SYS_INIT:                                   /* S0 */
      sched_stop();
      g_temp_ok = (uint8_t)ds18b20_present();
      if (!g_temp_ok) { g_temp_c = g_p.temp_default_c; log_printf("# DS18B20 missing, using %d C\r\n", (int)g_p.temp_default_c); }
      send_cmd(RD_SETFAULT, 0);
      sched_update_interferer();
      sched_start(SCHED_SELFTEST);
      t_state = now;
      enter(SYS_SELFTEST);
      break;

    case SYS_SELFTEST: {                             /* S1 */
      if (!sched_selftest_done() && now - t_state < 3000) break;
      sched_stop();
      uint8_t bad = 0, n_ok = 0;
      for (uint8_t z = 0; z < NZ; z++) {
        uint8_t p = sched_selftest_pass(z);
        if (p >= SELFTEST_SHOTS) n_ok++; else bad |= (uint8_t)(1u << z);
        log_printf("# selftest %s %u/%u\r\n", g_zone_name[z], p, (unsigned)SELFTEST_SHOTS);
      }
      send_cmd(RD_SETFAULT, bad);
      s_prev_faults = bad;
      if (g_p.auto_reverse >= 0.5f) g_reverse = 1;
      if (n_ok == NZ) enter(SYS_STANDBY);
      else if (n_ok > 0) { enter(SYS_DEGRADED); hmi_event_degraded(); }
      else enter(SYS_SAFE);
      break;
    }

    case SYS_STANDBY:                                /* S2 */
      if (ev == BTN_LONG) g_reverse = 1;
      if (sched_running()) sched_stop();
      if (g_reverse) { send_cmd(RD_RESET, 0); sched_start(SCHED_RUN); enter(SYS_ACTIVE); }
      break;

    case SYS_ACTIVE:                                 /* S3 */
    case SYS_DEGRADED: {                             /* S4 */
      if (ev == BTN_LONG) g_reverse = !g_reverse;
      uint8_t f = g_zone_fault_mask;
      if (f == 0x3F) { sched_stop(); enter(SYS_SAFE); break; }
      if (!g_reverse) {
        if (sched_running()) sched_stop();
        if (g_sys == SYS_ACTIVE) enter(SYS_STANDBY);   /* S4 holds its fault display */
        break;
      }
      if (!sched_running()) { send_cmd(RD_RESET, 0); sched_start(SCHED_RUN); }
      if (f && g_sys == SYS_ACTIVE) { enter(SYS_DEGRADED); hmi_event_degraded(); }
      else if (!f && g_sys == SYS_DEGRADED) enter(SYS_ACTIVE);
      else if (f & ~s_prev_faults) hmi_event_degraded();
      s_prev_faults = f;
      break;
    }

    case SYS_SAFE:                                   /* S5 */
      if (sched_running()) sched_stop();
      if (ev == BTN_LONG) s_retest_req = 1;
      break;
    }

    if (s_retest_req) { s_retest_req = 0; sched_stop(); enter(SYS_INIT); }
  }
}
