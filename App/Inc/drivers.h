/**
 * drivers.h - Small peripheral drivers: CRC-8, DS18B20 (1-Wire), SSD1306 OLED,
 * UART logger (DMA), CAN helpers.
 */
#ifndef DRIVERS_H
#define DRIVERS_H
#include <stdint.h>
#include <stddef.h>

/* CRC-8 SAE J1850 (poly 0x1D, init 0xFF, xor-out 0xFF) */
uint8_t crc8_j1850(const uint8_t *p, size_t n);

/* DS18B20 on PE14 */
int  ds18b20_present(void);          /* 1 if a device answers the reset */
int  ds18b20_start(void);            /* start conversion, 0 = ok */
int  ds18b20_read(float *temp_c);    /* read scratchpad (CRC checked), 0 = ok */

/* SSD1306 128x64 on I2C1 */
int  oled_init(void);                /* 0 = ok */
void oled_clear(void);
void oled_text(uint8_t col_px, uint8_t row, const char *s, int invert);
void oled_hline(uint8_t x0, uint8_t x1, uint8_t y);
int  oled_flush(void);               /* DMA transfer, blocks the calling task until done */
int  oled_ok(void);

/* UART log (USART2, DMA) */
void log_init(void);
void log_write(const char *s, size_t n);
void log_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void log_task(void *arg);
uint32_t log_dropped(void);

#endif
