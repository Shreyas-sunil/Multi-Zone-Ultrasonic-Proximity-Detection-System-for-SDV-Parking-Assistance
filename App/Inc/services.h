/**
 * services.h - Application services (FreeRTOS tasks), report Fig. 3:
 *   sense   : CTCC pipeline per reading (temperature, consistency, tracker, zone FSM)
 *   system  : system FSM S0..S5, user button, DS18B20
 *   hmi     : buzzer + on-board LEDs
 *   oled    : display node view (from CAN2)
 *   can     : CAN1 status publisher, CAN1 parameter server, CAN2 display node
 *   cli     : UART parameter service
 *   log     : UART DMA logger
 */
#ifndef SERVICES_H
#define SERVICES_H
#include <stdint.h>
#include "app.h"

#define RD_SETFAULT 4   /* extra raw_reading kind: force faults (width_us = mask) */
#define RD_RESET    5   /* extra raw_reading kind: reset all zones */

void sense_task(void *arg);
void system_task(void *arg);
void hmi_task(void *arg);
void oled_task(void *arg);
void can_task(void *arg);
void cli_task(void *arg);

/* system requests */
void sys_request_retest(void);
void sys_set_reverse(uint8_t on);
void sys_set_mode(uint8_t mode);           /* also used by the button */
const char *sys_mode_text(void);

/* detect-and-avoid status of a zone: locked interferers, period of the first lock [ms] and lock counters */
void sense_ida_stats(uint8_t z, uint8_t *nlock, float *P_ms, uint32_t *nl, uint32_t *nu);

/* hmi events */
void hmi_event_mode(uint8_t mode);
void hmi_event_degraded(void);

/* CAN */
typedef struct {
  uint8_t  st[NZ];
  uint16_t near_cm;
  uint8_t  ttc10;
  uint8_t  sys;
  uint8_t  cnt;
  uint32_t rx_tick;
  uint32_t ok, crc_err, cnt_err;
} disp_model_t;
extern volatile disp_model_t g_disp;
extern volatile uint32_t g_can_tx_ok, g_can_tx_err;
void can_notify_change(void);
int  can_send_param_req(uint8_t cmd, uint8_t id, float val);  /* from CAN2 */

#endif
