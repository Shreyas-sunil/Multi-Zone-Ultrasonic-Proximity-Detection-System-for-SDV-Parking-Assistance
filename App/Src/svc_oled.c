/**
 * svc_oled.c - OLED view. Zone states, nearest distance and TTC come from the
 * CAN2 display node model (frame 0x3A0), as in the report; if no valid frame
 * arrived for 300 ms (no transceivers wired) it falls back to local data and
 * shows "CAN--".
 *
 *  row 0  ACTIVE  CTCC   24.5C
 *  rows 1-6  zone  state  distance  (UNKNOWN rows are crossed out)
 *            "DA" at the end of a row = CTCC-DA holds a lock on an interferer
 *            in that zone and is steering its trigger away from it
 *  row 7  CAN ok  near 0.84m  ttc 2.1s
 */
#include "services.h"
#include "params.h"
#include "drivers.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>

static void fmt_m(char *b, size_t n, float d)
{
  int cm = (int)(d * 100.0f + 0.5f);
  if (cm < 0) cm = 0;
  if (cm > 9999) cm = 9999;
  snprintf(b, n, "%d.%02dm", cm / 100, cm % 100);
}

void oled_task(void *arg)
{
  (void)arg;
  uint32_t retry = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS((uint32_t)g_p.oled_period_ms));
    if (!oled_ok()) {
      if (xTaskGetTickCount() - retry < pdMS_TO_TICKS(2000)) continue;
      retry = xTaskGetTickCount();
      if (oled_init() != 0) continue;
    }

    zone_out_t z[NZ];
    app_get_zones(z);
    int can_fresh = (xTaskGetTickCount() - g_disp.rx_tick) < pdMS_TO_TICKS(300) && g_disp.ok > 0;
    uint8_t st[NZ];
    for (int i = 0; i < NZ; i++) st[i] = can_fresh ? g_disp.st[i] : z[i].state;
    uint8_t sys = can_fresh ? g_disp.sys : (uint8_t)g_sys;
    if (sys > SYS_SAFE) sys = SYS_SAFE;
    for (int i = 0; i < NZ; i++) if (st[i] > ZS_UNKNOWN) st[i] = ZS_UNKNOWN;

    char line[40];
    oled_clear();
    int tc = (int)(g_temp_c * 10.0f);
    snprintf(line, sizeof line, "%-8s%-5s%3d.%dC%s", g_sys_name[sys], sys_mode_text(),
             tc / 10, (tc < 0 ? -tc : tc) % 10, g_temp_ok ? "" : "?");
    oled_text(0, 0, line, 1);

    for (int i = 0; i < NZ; i++) {
      char dist[16] = "  -  ";
      if (st[i] != ZS_UNKNOWN && z[i].confirmed) fmt_m(dist, sizeof dist, z[i].d);
      uint8_t nlock = 0; float P; uint32_t nl, nu;
      if ((int)g_p.mode == MODE_CTCC_DA) sense_ida_stats((uint8_t)i, &nlock, &P, &nl, &nu);
      snprintf(line, sizeof line, "%-4s%-8s%s%s", g_zone_name[i], g_zstate_name[st[i]], dist, nlock ? " DA" : "");
      oled_text(0, (uint8_t)(i + 1), line, st[i] == ZS_STOP);
      if (st[i] == ZS_UNKNOWN) oled_hline(0, 127, (uint8_t)((i + 1) * 8 + 3));
    }

    if (sys == SYS_SAFE) {
      oled_text(0, 7, "PARK ASSIST UNAVAIL.", 1);
    } else if (can_fresh) {
      char nd[12] = "--";
      if (g_disp.near_cm != 0xFFFF) snprintf(nd, sizeof nd, "%u.%02u", g_disp.near_cm / 100, g_disp.near_cm % 100);
      if (g_disp.ttc10 != 0xFF) snprintf(line, sizeof line, "CAN %-5s T%u.%us", nd, g_disp.ttc10 / 100, (g_disp.ttc10 / 10) % 10);
      else snprintf(line, sizeof line, "CAN ok near %s", nd);
      oled_text(0, 7, line, 0);
    } else {
      oled_text(0, 7, "CAN-- (local data)", 0);
    }
    oled_flush();
  }
}
