/**
 * logger.c - 4 KB ring buffer drained to USART2 by DMA (report: logger service).
 * Writers are tasks; the ring is protected by a critical section.
 */
#include "drivers.h"
#include "app.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <stdarg.h>

extern UART_HandleTypeDef huart2;

#define LOG_SZ 4096u
static uint8_t s_ring[LOG_SZ];
static volatile uint32_t s_head, s_tail, s_dropped;
static TaskHandle_t s_task;

void log_init(void) { s_head = s_tail = 0; }

void log_write(const char *s, size_t n)
{
  taskENTER_CRITICAL();
  uint32_t used = s_head - s_tail;
  if (n > LOG_SZ - used) { s_dropped++; taskEXIT_CRITICAL(); return; }
  for (size_t i = 0; i < n; i++) s_ring[(s_head + i) % LOG_SZ] = (uint8_t)s[i];
  s_head += (uint32_t)n;
  taskEXIT_CRITICAL();
  if (s_task) xTaskNotifyGive(s_task);
}

void log_printf(const char *fmt, ...)
{
  char b[160];
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(b, sizeof b, fmt, ap);
  va_end(ap);
  if (n < 0) return;
  if (n >= (int)sizeof b) n = sizeof b - 1;
  log_write(b, (size_t)n);
}

uint32_t log_dropped(void) { return s_dropped; }

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *h)
{
  if (h->Instance != USART2) return;
  BaseType_t w = pdFALSE;
  if (s_task) vTaskNotifyGiveFromISR(s_task, &w);
  portYIELD_FROM_ISR(w);
}

void log_task(void *arg)
{
  (void)arg;
  s_task = xTaskGetCurrentTaskHandle();
  for (;;) {
    uint32_t head = s_head, tail = s_tail;
    if (head == tail) { ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100)); continue; }
    uint32_t start = tail % LOG_SZ;
    uint32_t n = head - tail;
    if (n > LOG_SZ - start) n = LOG_SZ - start;   /* contiguous chunk */
    if (HAL_UART_Transmit_DMA(&huart2, &s_ring[start], (uint16_t)n) == HAL_OK) {
      /* wait for the end of this transfer (other notifications may wake us early) */
      for (int i = 0; i < 400 && huart2.gState != HAL_UART_STATE_READY; i++)
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(5));
    } else {
      vTaskDelay(pdMS_TO_TICKS(2));
      continue;
    }
    s_tail = tail + n;
  }
}
