/**
 * app_main.c - Shared state and task creation (report Fig. 3).
 */
#include "app.h"
#include "services.h"
#include "params.h"
#include "sched.h"
#include "drivers.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <string.h>

const char *const g_zone_name[NZ] = { "RL", "RCL", "RCR", "RR", "FL", "FR" };
const char *const g_zstate_name[] = { "CLEAR", "FAR", "NEAR", "CLOSE", "STOP", "UNKNOWN" };
const char *const g_sys_name[]    = { "INIT", "SELFTEST", "STANDBY", "ACTIVE", "DEGRADED", "SAFE" };
const char *const g_mode_name[]   = { "CTCC", "SEQ", "SEQ-M", "BASE", "CTCC-DA", "EERUF", "MofN", "RAND" };

volatile zone_out_t g_zone[NZ];
volatile sysstate_t g_sys = SYS_INIT;
volatile uint8_t    g_reverse;
volatile float      g_temp_c = 25.0f;
volatile uint8_t    g_temp_ok;
volatile uint32_t   g_frame;
volatile uint8_t    g_zone_fault_mask;
volatile uint8_t    g_state_changed;

QueueHandle_t g_raw_q;

void app_get_zones(zone_out_t out[NZ])
{
  taskENTER_CRITICAL();
  memcpy(out, (const void *)g_zone, sizeof(zone_out_t) * NZ);
  taskEXIT_CRITICAL();
}

void app_start(void)
{
  params_init();
  log_init();
  sched_init();
  g_raw_q = xQueueCreate(48, sizeof(raw_reading_t));

  /* priorities: sensing and HMI highest so a state change reaches the outputs quickly */
  xTaskCreate(sense_task,  "sense", 512, NULL, 5, NULL);
  xTaskCreate(hmi_task,    "hmi",   256, NULL, 4, NULL);
  xTaskCreate(can_task,    "can",   512, NULL, 4, NULL);
  xTaskCreate(system_task, "sys",   512, NULL, 3, NULL);
  xTaskCreate(cli_task,    "cli",   768, NULL, 2, NULL);
  xTaskCreate(oled_task,   "oled",  512, NULL, 1, NULL);
  xTaskCreate(log_task,    "log",   256, NULL, 2, NULL);
  vTaskStartScheduler();
  for (;;) { }
}

/* FreeRTOS hooks */
void vApplicationStackOverflowHook(TaskHandle_t t, char *name) { (void)t; (void)name; __disable_irq(); for (;;) { } }
void vApplicationMallocFailedHook(void) { __disable_irq(); for (;;) { } }
