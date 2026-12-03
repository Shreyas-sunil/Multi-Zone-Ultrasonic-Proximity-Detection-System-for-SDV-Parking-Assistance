/**
 * svc_hmi.c - Buzzer and the four on-board LEDs (5 ms loop, so a zone state
 * change reaches the buzzer within 5 ms, requirement R7).
 *
 * LED meaning (STM32F407G-DISC1), one LED per method + one for warnings:
 *   PD12 green  : novel CTCC method          } the LED of the running method is
 *   PD13 orange : base paper (chaotic only)   } solid in ACTIVE, blinks briefly once
 *   PD15 blue   : sequential baseline         } per second in STANDBY / DEGRADED
 *                 (raw or median-3; the OLED shows SEQ or SEQ-M)
 *   PD14 red    : warning and fault: blinks with the buzzer (2/4/8 Hz), solid in
 *                 STOP; double blip each second in DEGRADED (sensor fault) when
 *                 there is no warning; fast 10 Hz blink in SAFE STATE
 *   During power-on init and self-test the four LEDs run in a circle.
 * After a button press all four LEDs flash once, then the buzzer gives
 * 1 beep (sequential), 2 beeps (base paper) or 3 beeps (novel CTCC).
 *
 * Buzzer (report Table 8): FAR 2 Hz, NEAR 4 Hz, CLOSE 8 Hz, STOP continuous,
 * three beeps once when entering DEGRADED. It follows the most severe zone.
 */
#include "services.h"
#include "params.h"
#include "FreeRTOS.h"
#include "task.h"

static volatile uint32_t s_ev_start;
static volatile uint8_t  s_ev_kind;

/* event kinds: 1/2/3/5 = n confirmation beeps after a method change
 * (SEQ 1, BASE 2, CTCC 3, CTCC-DA 5, other comparison modes 1), 4 = degraded */
void hmi_event_mode(uint8_t mode)
{
  s_ev_start = xTaskGetTickCount();
  s_ev_kind = (mode == MODE_CTCC_DA) ? 5 : (mode == MODE_PROPOSED) ? 3 : (mode == MODE_BASE ? 2 : 1);
}
void hmi_event_degraded(void)     { s_ev_start = xTaskGetTickCount(); s_ev_kind = 4; }

static inline void led(uint16_t pin, int on) { LED_PORT->BSRR = on ? pin : ((uint32_t)pin << 16); }
static inline void buz(int on) { BUZ_PORT->BSRR = on ? BUZ_PIN : ((uint32_t)BUZ_PIN << 16); }

/* n beeps of on_ms with off_ms gaps, starting at t=0; returns -1 when finished */
static int beeps(uint32_t t, uint8_t n, uint32_t on_ms, uint32_t off_ms)
{
  uint32_t per = on_ms + off_ms;
  if (t >= n * per) return -1;
  return (t % per) < on_ms;
}

void hmi_task(void *arg)
{
  (void)arg;
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    xTaskDelayUntil(&last, pdMS_TO_TICKS(5));
    uint32_t t = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
    sysstate_t sys = g_sys;

    /* most severe zone */
    uint8_t worst = ZS_CLEAR;
    if (sys == SYS_ACTIVE || sys == SYS_DEGRADED)
      for (int z = 0; z < NZ; z++) { uint8_t s = g_zone[z].state; if (s != ZS_UNKNOWN && s > worst) worst = s; }

    int warn = 0;
    switch (worst) {
      case ZS_FAR:   warn = (t % 500) < 250; break;
      case ZS_NEAR:  warn = (t % 250) < 125; break;
      case ZS_CLOSE: warn = (t % 125) < 62;  break;
      case ZS_STOP:  warn = 1; break;
      default: break;
    }

    int b = warn;
    int flash_all = 0;
    if (s_ev_kind) {
      uint32_t e = (uint32_t)((xTaskGetTickCount() - s_ev_start) * portTICK_PERIOD_MS);
      int r;
      if (s_ev_kind == 4) r = beeps(e, 3, 150, 100);
      else {
        flash_all = e < 200;
        r = (e < 250) ? 0 : beeps(e - 250, s_ev_kind, 80, 80);
      }
      if (r < 0) s_ev_kind = 0; else if (!warn || worst != ZS_STOP) b = r;
    }
    buz(b);

    int mode = (int)g_p.mode;
    int on;                                       /* pattern of the method LED */
    switch (sys) {
      case SYS_ACTIVE: on = 1; break;
      case SYS_SAFE:   on = 0; break;
      default:         on = (t % 1000) < 120; break;  /* STANDBY / DEGRADED heartbeat */
    }
    /* green CTCC v1; green + orange CTCC-DA; orange base paper; blue sequential;
     * blue + orange the other literature baselines (EERUF, M-of-N, random trigger) */
    int green  = (mode == MODE_PROPOSED || mode == MODE_CTCC_DA) && on;
    int orange = (mode == MODE_BASE || mode == MODE_CTCC_DA || mode >= MODE_EERUF) && on;
    int blue   = (mode == MODE_SEQ_RAW || mode == MODE_SEQ_MEDIAN || mode >= MODE_EERUF) && on;
    int red;
    if (sys == SYS_SAFE) red = (t % 100) < 50;
    else if (worst != ZS_CLEAR) red = warn;
    else if (sys == SYS_DEGRADED || g_zone_fault_mask) { uint32_t u = t % 1000; red = (u < 60) || (u >= 150 && u < 210); }
    else red = 0;
    if (sys == SYS_INIT || sys == SYS_SELFTEST) {   /* chase */
      int k = (int)((t / 120) % 4);
      green = k == 0; orange = k == 1; red = k == 2; blue = k == 3;
    }
    if (flash_all) green = orange = red = blue = 1;
    led(LED_GREEN, green); led(LED_ORANGE, orange); led(LED_RED, red); led(LED_BLUE, blue);
  }
}
