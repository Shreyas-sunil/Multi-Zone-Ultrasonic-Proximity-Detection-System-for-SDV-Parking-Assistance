/**
 * svc_can.c - Two-node CAN bus on one chip (report: "CAN message and parameter
 * service"). 500 kbit/s, CAN1 (PD0/PD1) <-> SN65HVD230 <-> bus <-> SN65HVD230 <-> CAN2 (PB12/PB13).
 *
 *  0x3A0  CAN1 -> CAN2, every can_period_ms (50 ms) and at once on a zone change
 *         b0..b2 : six 4-bit zone states (zone0 = low nibble of b0)
 *         b3..b4 : nearest distance, cm, little endian (0xFFFF = none)
 *         b5     : smallest TTC in 10 ms units (0xFF = none, saturates at 254)
 *         b6     : low nibble rolling counter, high nibble system state
 *         b7     : CRC-8 SAE J1850 over b0..b6
 *  0x6A0  parameter request -> CAN1: b0 cmd (1 SET, 2 GET, 3 COMMIT), b1 id,
 *         b2..b5 float value (LE), b6 sequence, b7 CRC-8 over b0..b6
 *  0x6A1  response from CAN1: b0 cmd|0x80, b1 id, b2..b5 value, b6 status
 *         (0 ok, 1 bad id, 2 out of range, 3 CRC error, 4 flash error), b7 CRC-8
 * CAN2 is the display node: it checks CRC and counter and feeds the OLED.
 */
#include "services.h"
#include "params.h"
#include "drivers.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <string.h>

extern CAN_HandleTypeDef hcan1, hcan2;

volatile disp_model_t g_disp;
volatile uint32_t g_can_tx_ok, g_can_tx_err;

typedef struct { uint8_t bus; uint32_t id; uint8_t dlc; uint8_t d[8]; } can_rx_t;
static QueueHandle_t s_rxq;
static TaskHandle_t s_task;
static uint8_t s_cnt, s_seq;
static uint8_t s_last_cnt = 0xFF;

void can_notify_change(void) { if (s_task) xTaskNotifyGive(s_task); }

static int send(CAN_HandleTypeDef *h, uint32_t id, const uint8_t d[8])
{
  CAN_TxHeaderTypeDef hd = {0};
  uint32_t mb;
  hd.StdId = id; hd.IDE = CAN_ID_STD; hd.RTR = CAN_RTR_DATA; hd.DLC = 8;
  if (HAL_CAN_GetTxMailboxesFreeLevel(h) == 0) return -1;
  return HAL_CAN_AddTxMessage(h, &hd, (uint8_t *)d, &mb) == HAL_OK ? 0 : -1;
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *h)
{
  CAN_RxHeaderTypeDef hd;
  can_rx_t m;
  BaseType_t w = pdFALSE;
  while (HAL_CAN_GetRxFifoFillLevel(h, CAN_RX_FIFO0) > 0) {
    if (HAL_CAN_GetRxMessage(h, CAN_RX_FIFO0, &hd, m.d) != HAL_OK) break;
    m.bus = (h->Instance == CAN1) ? 1 : 2;
    m.id = hd.StdId; m.dlc = (uint8_t)hd.DLC;
    if (s_rxq) xQueueSendFromISR(s_rxq, &m, &w);
  }
  portYIELD_FROM_ISR(w);
}

static void filters(void)
{
  CAN_FilterTypeDef f = {0};
  /* CAN1, bank 0: 0x6A0 (parameter requests) */
  f.FilterBank = 0; f.FilterMode = CAN_FILTERMODE_IDLIST; f.FilterScale = CAN_FILTERSCALE_16BIT;
  f.FilterIdHigh = CAN_ID_PARAM_REQ << 5; f.FilterIdLow = CAN_ID_PARAM_REQ << 5;
  f.FilterMaskIdHigh = CAN_ID_PARAM_REQ << 5; f.FilterMaskIdLow = CAN_ID_PARAM_REQ << 5;
  f.FilterFIFOAssignment = CAN_FILTER_FIFO0; f.FilterActivation = ENABLE; f.SlaveStartFilterBank = 14;
  HAL_CAN_ConfigFilter(&hcan1, &f);
  /* CAN2, bank 14: 0x3A0 (status) and 0x6A1 (parameter responses) */
  f.FilterBank = 14;
  f.FilterIdHigh = CAN_ID_STATUS << 5; f.FilterIdLow = CAN_ID_PARAM_RSP << 5;
  f.FilterMaskIdHigh = CAN_ID_STATUS << 5; f.FilterMaskIdLow = CAN_ID_PARAM_RSP << 5;
  HAL_CAN_ConfigFilter(&hcan2, &f);
}

static void build_status(uint8_t d[8])
{
  zone_out_t z[NZ];
  app_get_zones(z);
  memset(d, 0, 8);
  float near = 99.0f, ttc = 99.0f;
  for (int i = 0; i < NZ; i++) {
    d[i / 2] |= (uint8_t)((z[i].state & 0x0F) << ((i & 1) * 4));
    if (z[i].confirmed && !z[i].fault) {
      if (z[i].d < near) near = z[i].d;
      if (z[i].ttc >= 0.0f && z[i].ttc < ttc) ttc = z[i].ttc;
    }
  }
  uint16_t ncm = (near < 90.0f) ? (uint16_t)(near * 100.0f + 0.5f) : 0xFFFF;
  d[3] = (uint8_t)ncm; d[4] = (uint8_t)(ncm >> 8);
  d[5] = (ttc < 90.0f) ? (uint8_t)((ttc * 100.0f > 254.0f) ? 254 : (ttc * 100.0f)) : 0xFF;
  d[6] = (uint8_t)((s_cnt & 0x0F) | ((uint8_t)g_sys << 4));
  s_cnt++;
  d[7] = crc8_j1850(d, 7);
}

/* CAN1 node: parameter server */
static void param_request(const can_rx_t *m)
{
  uint8_t r[8] = {0};
  float v;
  r[0] = (uint8_t)(m->d[0] | 0x80); r[1] = m->d[1];
  if (m->dlc != 8 || crc8_j1850(m->d, 7) != m->d[7]) {
    r[6] = 3;
  } else {
    int id = m->d[1];
    memcpy(&v, &m->d[2], 4);
    switch (m->d[0]) {
      case 1: r[6] = (uint8_t)params_set(id, v); if (!r[6]) { log_printf("# CAN SET %d\r\n", id); } break;
      case 2: r[6] = (id < PARAM_COUNT) ? 0 : 1; break;
      case 3: r[6] = params_commit() ? 4 : 0; break;
      default: r[6] = 1; break;
    }
    if (id < PARAM_COUNT) { v = params_get(id); memcpy(&r[2], &v, 4); }
  }
  r[7] = crc8_j1850(r, 7);
  send(&hcan1, CAN_ID_PARAM_RSP, r);
}

/* CAN2 node: display model */
static void status_rx(const can_rx_t *m)
{
  if (m->dlc != 8 || crc8_j1850(m->d, 7) != m->d[7]) { g_disp.crc_err++; return; }
  uint8_t cnt = m->d[6] & 0x0F;
  if (s_last_cnt != 0xFF && cnt != ((s_last_cnt + 1) & 0x0F)) g_disp.cnt_err++;
  s_last_cnt = cnt;
  for (int i = 0; i < NZ; i++) g_disp.st[i] = (uint8_t)((m->d[i / 2] >> ((i & 1) * 4)) & 0x0F);
  g_disp.near_cm = (uint16_t)(m->d[3] | (m->d[4] << 8));
  g_disp.ttc10 = m->d[5];
  g_disp.sys = (uint8_t)(m->d[6] >> 4);
  g_disp.cnt = cnt;
  g_disp.rx_tick = xTaskGetTickCount();
  g_disp.ok++;
}

int can_send_param_req(uint8_t cmd, uint8_t id, float val)
{
  uint8_t d[8] = {0};
  d[0] = cmd; d[1] = id; memcpy(&d[2], &val, 4); d[6] = s_seq++;
  d[7] = crc8_j1850(d, 7);
  return send(&hcan2, CAN_ID_PARAM_REQ, d);
}

void can_task(void *arg)
{
  (void)arg;
  s_task = xTaskGetCurrentTaskHandle();
  s_rxq = xQueueCreate(16, sizeof(can_rx_t));
  filters();
  HAL_CAN_Start(&hcan1);
  HAL_CAN_Start(&hcan2);
  HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);
  HAL_CAN_ActivateNotification(&hcan2, CAN_IT_RX_FIFO0_MSG_PENDING);

  TickType_t last_tx = 0;
  for (;;) {
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(5));
    can_rx_t m;
    while (xQueueReceive(s_rxq, &m, 0) == pdTRUE) {
      if (m.bus == 1 && m.id == CAN_ID_PARAM_REQ) param_request(&m);
      else if (m.bus == 2 && m.id == CAN_ID_STATUS) status_rx(&m);
      else if (m.bus == 2 && m.id == CAN_ID_PARAM_RSP) {
        float v; memcpy(&v, &m.d[2], 4);
        int ok = crc8_j1850(m.d, 7) == m.d[7];
        int mv = (int)(v * 1000.0f);
        log_printf("CAN RSP cmd=%u id=%u status=%u value=%s%d.%03d %s\r\n", m.d[0] & 0x7F, m.d[1], m.d[6],
                   mv < 0 ? "-" : "", (mv < 0 ? -mv : mv) / 1000, (mv < 0 ? -mv : mv) % 1000, ok ? "" : "(CRC BAD)");
      }
    }
    int periodic = (xTaskGetTickCount() - last_tx) >= pdMS_TO_TICKS((uint32_t)g_p.can_period_ms);
    int change = g_state_changed;
    if (periodic || change) {
      uint8_t d[8];
      g_state_changed = 0;
      build_status(d);
      if (send(&hcan1, CAN_ID_STATUS, d) == 0) g_can_tx_ok++; else g_can_tx_err++;
      last_tx = xTaskGetTickCount();
    }
  }
}
