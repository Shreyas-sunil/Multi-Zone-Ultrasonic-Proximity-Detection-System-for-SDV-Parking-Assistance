/**
 * svc_cli.c - Parameter service and test commands on USART2 (115200 8N1).
 * Commands (case-insensitive, one per line). Append "*HH" (CRC-8 SAE J1850 of
 * the text before '*', hex) to protect a command; with cli_crc=1 it is required.
 *
 *   HELP                  list commands
 *   STATUS                system state, mode, temperature, zones
 *   STATS                 refresh interval per zone, CPU load, heap, CAN counters
 *   LIST                  all parameters with id, value and range
 *   GET <id|name>         read a parameter
 *   SET <id|name> <val>   change a parameter (applied at the next frame)
 *   COMMIT                store parameters in flash (version + CRC32)
 *   DEFAULTS              restore defaults (COMMIT to keep them)
 *   MODE <0..7>           0 CTCC v1, 1 sequential raw, 2 sequential median-3, 3 base paper,
 *                         4 CTCC-DA (default), 5 EERUF, 6 3-of-5, 7 random trigger
 *   PERF [RESET]          execution time (cycles, us) of the algorithm steps, max and mean
 *   IDA                   detect-and-avoid locks per zone (period, locks, releases, avoid stats)
 *   EXP <p0> <p1> <step> <frames> <mode...>
 *                         bench test B1: sweep the real interferer period p0..p1 ms and,
 *                         for each method, count ghost frames per zone (and correct /
 *                         wrong frames of the HIL zone). Prints one CSV line per point:
 *                         EXP,mode,period_ms,frames,g_RL..g_FR,hil_good,hil_wrong
 *                         Any key aborts. tools/bench/bench.py runs and plots it.
 *   HIL <d_m> <v_mps> [intf_ms]
 *                         bench test B3: synthetic echoes on PC6 for zone hil_zone
 *                         (jumper PC6 to that zone's echo input). HIL OFF stops it.
 *   REV <0|1>             reverse gear off/on
 *   INTF <mask> [ms]      interferers: mask bit0 PE5, bit1 PE6; period in ms
 *   LOG <0|1|2>           0 off, 1 readings + frames, 2 frames only
 *   RETEST                re-run power-on init and self-test
 *   CAN SET <p> <v> | CAN GET <p> | CAN COMMIT
 *                         same commands sent from CAN2 to CAN1 in frame 0x6A0
 */
#include "services.h"
#include "params.h"
#include "sched.h"
#include "drivers.h"
#include "perf.h"
#include "FreeRTOS.h"
#include "task.h"
#include "stream_buffer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

extern UART_HandleTypeDef huart2;
static StreamBufferHandle_t s_rx;
static uint8_t s_rx_byte;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *h)
{
  if (h->Instance != USART2) return;
  BaseType_t w = pdFALSE;
  if (s_rx) xStreamBufferSendFromISR(s_rx, &s_rx_byte, 1, &w);
  HAL_UART_Receive_IT(&huart2, &s_rx_byte, 1);
  portYIELD_FROM_ISR(w);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *h)
{
  if (h->Instance != USART2) return;
  HAL_UART_Receive_IT(&huart2, &s_rx_byte, 1);
}

/* float -> "123.456" without printf float support */
/* decimal number "-12.5", "3", ".25", "1e-3": replaces libc strtof (saves ~6 kB of flash) */
static float parse_f(const char *s)
{
  float sign = 1.0f, v = 0.0f, scale = 1.0f;
  if (*s == '-') { sign = -1.0f; s++; } else if (*s == '+') s++;
  while (*s >= '0' && *s <= '9') v = v * 10.0f + (float)(*s++ - '0');
  if (*s == '.') for (s++; *s >= '0' && *s <= '9'; s++) { scale *= 0.1f; v += (float)(*s - '0') * scale; }
  if (*s == 'e' || *s == 'E') {
    int e = atoi(s + 1);
    while (e > 0 && e < 30) { v *= 10.0f; e--; }
    while (e < 0 && e > -30) { v *= 0.1f; e++; }
  }
  return sign * v;
}

static const char *ftoa3(float v, char *b, size_t n)
{
  long m = (long)(v * 1000.0f + (v < 0 ? -0.5f : 0.5f));
  long a = m < 0 ? -m : m;
  snprintf(b, n, "%s%ld.%03ld", m < 0 ? "-" : "", a / 1000, a % 1000);
  return b;
}

static void print_param(int id)
{
  char v[20], lo[20], hi[20];
  log_printf("%2d %-16s %s  [%s .. %s]\r\n", id, g_pdesc[id].name, ftoa3(params_get(id), v, sizeof v),
             ftoa3(g_pdesc[id].min, lo, sizeof lo), ftoa3(g_pdesc[id].max, hi, sizeof hi));
}

static void cmd_status(void)
{
  zone_out_t z[NZ];
  char a[16], b[16], c[16];
  app_get_zones(z);
  log_printf("system %s  mode %s  reverse %u  temp %s C%s  frame %lu  params v%lu%s\r\n",
             g_sys_name[g_sys], g_mode_name[(int)g_p.mode], g_reverse, ftoa3(g_temp_c, a, sizeof a),
             g_temp_ok ? "" : " (DS18B20 missing)", (unsigned long)g_frame,
             (unsigned long)g_param_version, params_pending() ? " (pending)" : "");
  for (int i = 0; i < NZ; i++)
    log_printf("  %-3s %-7s conf=%u cand=%u d=%sm v=%sm/s ttc=%ss\r\n", g_zone_name[i], g_zstate_name[z[i].state],
               z[i].confirmed, z[i].candidate, ftoa3(z[i].d, a, sizeof a), ftoa3(z[i].v, b, sizeof b),
               ftoa3(z[i].ttc, c, sizeof c));
}

static void cmd_stats(void)
{
  static uint32_t last_idle, last_t;
  zone_out_t z[NZ];
  app_get_zones(z);
  uint32_t idle = (uint32_t)ulTaskGetIdleRunTimeCounter(), t = now_us();
  uint32_t dt = t - last_t, di = idle - last_idle;
  last_idle = idle; last_t = t;
  unsigned load10 = (dt && di <= dt) ? (unsigned)(1000u - (uint32_t)((uint64_t)di * 1000u / dt)) : 0u;
  log_printf("CPU load %u.%u %% since last STATS, heap free %u B, log dropped %lu\r\n",
             load10 / 10, load10 % 10, (unsigned)xPortGetFreeHeapSize(), (unsigned long)log_dropped());
  log_printf("CAN tx ok %lu err %lu | display node rx ok %lu crc err %lu counter err %lu\r\n",
             (unsigned long)g_can_tx_ok, (unsigned long)g_can_tx_err, (unsigned long)g_disp.ok,
             (unsigned long)g_disp.crc_err, (unsigned long)g_disp.cnt_err);
  for (int i = 0; i < NZ; i++) {
    uint32_t us = z[i].last_dt_us;
    log_printf("  %-3s triggers %lu  last interval %lu.%01lu ms (%lu.%01lu Hz)\r\n", g_zone_name[i],
               (unsigned long)sched_trigger_count((uint8_t)i), (unsigned long)(us / 1000), (unsigned long)((us / 100) % 10),
               us ? (unsigned long)(10000000u / us / 10) : 0ul, us ? (unsigned long)((10000000u / us) % 10) : 0ul);
  }
}

static int check_crc(char *line)
{
  char *star = strrchr(line, '*');
  if (!star) return (g_p.cli_crc >= 0.5f) ? -1 : 0;
  unsigned want = (unsigned)strtoul(star + 1, NULL, 16);
  *star = 0;
  return (crc8_j1850((const uint8_t *)line, strlen(line)) == want) ? 0 : -1;
}

extern volatile uint32_t g_exp_frames, g_exp_ghost[NZ], g_exp_good, g_exp_wrong;
void exp_reset(void);

static void cmd_perf(void)
{
  log_printf("step                 calls      mean cyc  max cyc   mean us  max us (168 MHz)\r\n");
  for (int k = 0; k < PERF_COUNT; k++) {
    perf_t p; taskENTER_CRITICAL(); p = *(perf_t *)&g_perf[k]; taskEXIT_CRITICAL();
    uint32_t mean = p.n ? (uint32_t)(p.sum / p.n) : 0u;
    log_printf("%-20s %8lu %9lu %8lu %6lu.%02lu %5lu.%02lu\r\n", g_perf_name[k], (unsigned long)p.n,
               (unsigned long)mean, (unsigned long)p.max,
               (unsigned long)(mean / 168u), (unsigned long)((mean % 168u) * 100u / 168u),
               (unsigned long)(p.max / 168u), (unsigned long)((p.max % 168u) * 100u / 168u));
  }
}

static void cmd_ida(void)
{
  uint32_t mv, fl; sched_avoid_stats(&mv, &fl);
  char b[16];
  for (int z = 0; z < NZ; z++) {
    uint8_t n; float P; uint32_t nl, nu;
    sense_ida_stats((uint8_t)z, &n, &P, &nl, &nu);
    log_printf("  %-3s locks %u  P %s ms  locked %lu released %lu\r\n", g_zone_name[z], n,
               ftoa3(P, b, sizeof b), (unsigned long)nl, (unsigned long)nu);
  }
  log_printf("offsets moved %lu, no clean offset %lu\r\n", (unsigned long)mv, (unsigned long)fl);
}

/* any received byte aborts a running experiment */
static int user_abort(void) { char ch; return xStreamBufferReceive(s_rx, &ch, 1, 0) == 1; }

static void cmd_exp(int argc, char **argv)
{
  if (argc < 6) { log_printf("ERR usage: EXP p0_ms p1_ms step_ms frames mode [mode...]\r\n"); return; }
  float p0 = parse_f(argv[1]), p1 = parse_f(argv[2]), st = parse_f(argv[3]);
  uint32_t frames = (uint32_t)strtoul(argv[4], NULL, 10);
  if (st <= 0.0f || p1 < p0 || frames == 0) { log_printf("ERR range\r\n"); return; }
  if (g_sys != SYS_ACTIVE && g_sys != SYS_DEGRADED) { log_printf("ERR not active (REV 1)\r\n"); return; }
  if ((int)g_p.intf_mask == 0 && g_p.hil_intf_ms <= 0.0f) log_printf("# note: no interferer enabled (INTF 1)\r\n");
  uint8_t old_log = (uint8_t)g_p.log_level, old_mode = (uint8_t)g_p.mode;
  params_set(22, 0.0f);                                  /* quiet log during the run */
  log_printf("EXP,mode,period_ms,frames,g_RL,g_RCL,g_RCR,g_RR,g_FL,g_FR,hil_good,hil_wrong\r\n");
  for (float P = p0; P <= p1 + 1e-4f; P += st) {
    params_set(21, P);
    if (g_p.hil_intf_ms > 0.0f) params_set(params_find("hil_intf_ms"), P);   /* HIL: sweep the virtual interferer */
    params_apply_pending(); sched_update_interferer();
    for (int a = 5; a < argc; a++) {
      int m = atoi(argv[a]);
      if (m < 0 || m >= MODE_COUNT) continue;
      params_set(0, (float)m);
      uint32_t f0 = g_frame;
      while (g_frame < f0 + 20u) { vTaskDelay(pdMS_TO_TICKS(20)); if (user_abort()) goto abort; }  /* settle */
      exp_reset();
      while (g_exp_frames < frames) { vTaskDelay(pdMS_TO_TICKS(50)); if (user_abort()) goto abort; }
      log_printf("EXP,%d,%s,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu\r\n", m, ftoa3(P, argv[0], 16), (unsigned long)g_exp_frames,
                 (unsigned long)g_exp_ghost[0], (unsigned long)g_exp_ghost[1], (unsigned long)g_exp_ghost[2],
                 (unsigned long)g_exp_ghost[3], (unsigned long)g_exp_ghost[4], (unsigned long)g_exp_ghost[5],
                 (unsigned long)g_exp_good, (unsigned long)g_exp_wrong);
    }
  }
  log_printf("EXP done\r\n");
  goto out;
abort:
  log_printf("EXP aborted\r\n");
out:
  params_set(22, (float)old_log); params_set(0, (float)old_mode);
}

static void handle(char *line)
{
  char *argv[12] = {0};
  int argc = 0;
  static char numbuf[16];
  if (check_crc(line)) { log_printf("ERR CRC\r\n"); return; }
  for (char *p = strtok(line, " \t"); p && argc < 12; p = strtok(NULL, " \t")) argv[argc++] = p;
  if (!argc) return;
  for (char *p = argv[0]; *p; p++) *p = (char)toupper((unsigned char)*p);
  const char *c = argv[0];
  char vb[20];

  if (!strcmp(c, "HELP")) {
    log_printf("HELP STATUS STATS LIST GET SET COMMIT DEFAULTS MODE REV INTF LOG RETEST PERF IDA EXP HIL CAN(SET|GET|COMMIT)\r\n"
               "Button: short press = next method (SEQ -> BASE -> CTCC -> CTCC-DA), long press = reverse gear\r\n");
  } else if (!strcmp(c, "STATUS")) cmd_status();
  else if (!strcmp(c, "STATS")) cmd_stats();
  else if (!strcmp(c, "LIST")) { for (int i = 0; i < PARAM_COUNT; i++) print_param(i); }
  else if (!strcmp(c, "GET") && argc >= 2) {
    int id = params_find(argv[1]);
    if (id < 0) log_printf("ERR id\r\n"); else print_param(id);
  } else if (!strcmp(c, "SET") && argc >= 3) {
    int id = params_find(argv[1]);
    int r = params_set(id, parse_f(argv[2]));
    if (!r && id == 0) sys_set_mode((uint8_t)params_get(0));
    if (!r && (id == 20 || id == 21)) { params_apply_pending(); sched_update_interferer(); }
    else if (!r && !sched_running()) params_apply_pending();
    log_printf(r == 0 ? "OK %s = %s\r\n" : (r == 1 ? "ERR id\r\n" : "ERR range\r\n"),
               id >= 0 ? g_pdesc[id].name : "", ftoa3(params_get(id), vb, sizeof vb));
  } else if (!strcmp(c, "COMMIT")) {
    log_printf(params_commit() == 0 ? "OK committed v%lu\r\n" : "ERR flash\r\n", (unsigned long)g_param_version);
  } else if (!strcmp(c, "DEFAULTS")) {
    params_defaults(); if (!sched_running()) params_apply_pending();
    sched_update_interferer(); log_printf("OK defaults (COMMIT to store)\r\n");
  } else if (!strcmp(c, "MODE") && argc >= 2) {
    int m = atoi(argv[1]);
    if (m < 0 || m >= MODE_COUNT) log_printf("ERR range\r\n"); else { sys_set_mode((uint8_t)m); log_printf("OK\r\n"); }
  } else if (!strcmp(c, "PERF")) {
    if (argc >= 2 && (argv[1][0] == 'R' || argv[1][0] == 'r')) { perf_reset(); log_printf("OK\r\n"); } else cmd_perf();
  } else if (!strcmp(c, "IDA")) cmd_ida();
  else if (!strcmp(c, "EXP")) { argv[0] = numbuf; cmd_exp(argc, argv); }
  else if (!strcmp(c, "HIL") && argc >= 2) {
    if (argv[1][0] == 'O' || argv[1][0] == 'o') { params_set(params_find("hil_mode"), 0.0f); }
    else {
      params_set(params_find("hil_d_m"), parse_f(argv[1]));
      params_set(params_find("hil_v_mps"), argc >= 3 ? parse_f(argv[2]) : 0.0f);
      params_set(params_find("hil_intf_ms"), argc >= 4 ? parse_f(argv[3]) : 0.0f);
      params_set(params_find("hil_mode"), 1.0f);
    }
    params_apply_pending(); sched_hil_restart();
    log_printf("OK hil_mode %d zone %d\r\n", (int)g_p.hil_mode, (int)g_p.hil_zone);
  } else if (!strcmp(c, "REV") && argc >= 2) {
    sys_set_reverse((uint8_t)atoi(argv[1])); log_printf("OK\r\n");
  } else if (!strcmp(c, "INTF") && argc >= 2) {
    int r = params_set(20, parse_f(argv[1]));
    if (!r && argc >= 3) r = params_set(21, parse_f(argv[2]));
    params_apply_pending(); sched_update_interferer();
    log_printf(r ? "ERR range\r\n" : "OK\r\n");
  } else if (!strcmp(c, "LOG") && argc >= 2) {
    int r = params_set(22, parse_f(argv[1])); params_apply_pending();
    log_printf(r ? "ERR range\r\n" : "OK\r\n");
  } else if (!strcmp(c, "RETEST")) { sys_request_retest(); log_printf("OK\r\n"); }
  else if (!strcmp(c, "CAN") && argc >= 2) {
    for (char *p = argv[1]; *p; p++) *p = (char)toupper((unsigned char)*p);
    int id = (argc >= 3) ? params_find(argv[2]) : 0;
    int r = -2;
    if (!strcmp(argv[1], "SET") && argc >= 4 && id >= 0) r = can_send_param_req(1, (uint8_t)id, parse_f(argv[3]));
    else if (!strcmp(argv[1], "GET") && argc >= 3 && id >= 0) r = can_send_param_req(2, (uint8_t)id, 0.0f);
    else if (!strcmp(argv[1], "COMMIT")) r = can_send_param_req(3, 0, 0.0f);
    log_printf(r == 0 ? "OK sent 0x6A0 from CAN2\r\n" : (r == -2 ? "ERR usage\r\n" : "ERR CAN busy\r\n"));
  } else log_printf("ERR unknown command (HELP)\r\n");
}

void cli_task(void *arg)
{
  (void)arg;
  static char line[96];
  size_t n = 0;
  s_rx = xStreamBufferCreate(128, 1);
  HAL_UART_Receive_IT(&huart2, &s_rx_byte, 1);
  log_printf("\r\nParkAssist F407 - CTCC multi-zone ultrasonic park assist. Type HELP.\r\n");
  for (;;) {
    char ch;
    if (xStreamBufferReceive(s_rx, &ch, 1, portMAX_DELAY) != 1) continue;
    if (ch == '\r' || ch == '\n') {
      if (n) { line[n] = 0; handle(line); n = 0; }
    } else if (n < sizeof(line) - 1) {
      line[n++] = ch;
    }
  }
}
