/**
 * ds18b20.c - Bit-banged 1-Wire on PE14 (open drain, external 4.7k pull-up).
 * Timing-critical parts of each slot run with interrupts masked (<= 70 us).
 * Echo capture is latched in hardware, so this never corrupts a distance.
 */
#include "drivers.h"
#include "app.h"
#include "FreeRTOS.h"
#include "task.h"

#define OW_LOW()   (OW_PORT->BSRR = (uint32_t)OW_PIN << 16)
#define OW_REL()   (OW_PORT->BSRR = OW_PIN)
#define OW_READ()  ((OW_PORT->IDR & OW_PIN) != 0)

static int ow_reset(void)
{
  OW_LOW();
  delay_us(500);
  taskENTER_CRITICAL();
  OW_REL();
  delay_us(70);
  int presence = !OW_READ();
  taskEXIT_CRITICAL();
  delay_us(430);
  return presence;
}

static void ow_write_bit(int b)
{
  taskENTER_CRITICAL();
  OW_LOW();
  if (b) { delay_us(6); OW_REL(); taskEXIT_CRITICAL(); delay_us(64); }
  else   { delay_us(60); OW_REL(); taskEXIT_CRITICAL(); delay_us(10); }
}

static int ow_read_bit(void)
{
  taskENTER_CRITICAL();
  OW_LOW();
  delay_us(3);
  OW_REL();
  delay_us(10);
  int b = OW_READ();
  taskEXIT_CRITICAL();
  delay_us(53);
  return b;
}

static void ow_write(uint8_t v) { for (int i = 0; i < 8; i++) ow_write_bit((v >> i) & 1); }
static uint8_t ow_read(void) { uint8_t v = 0; for (int i = 0; i < 8; i++) v |= (uint8_t)(ow_read_bit() << i); return v; }

/* Dallas/Maxim CRC-8 (poly 0x31 reflected = 0x8C) */
static uint8_t ow_crc(const uint8_t *p, int n)
{
  uint8_t c = 0;
  while (n--) {
    uint8_t b = *p++;
    for (int i = 0; i < 8; i++) { uint8_t mix = (c ^ b) & 1; c >>= 1; if (mix) c ^= 0x8C; b >>= 1; }
  }
  return c;
}

int ds18b20_present(void) { return ow_reset(); }

int ds18b20_start(void)
{
  if (!ow_reset()) return -1;
  ow_write(0xCC);   /* SKIP ROM */
  ow_write(0x44);   /* CONVERT T (12 bit, 750 ms) */
  return 0;
}

int ds18b20_read(float *t)
{
  uint8_t sp[9];
  if (!ow_reset()) return -1;
  ow_write(0xCC);
  ow_write(0xBE);   /* READ SCRATCHPAD */
  for (int i = 0; i < 9; i++) sp[i] = ow_read();
  if (ow_crc(sp, 8) != sp[8]) return -2;
  int16_t raw = (int16_t)((sp[1] << 8) | sp[0]);
  if (raw == 0x0550) return -3;          /* +85 C power-on value: no conversion done */
  *t = (float)raw / 16.0f;
  return 0;
}
