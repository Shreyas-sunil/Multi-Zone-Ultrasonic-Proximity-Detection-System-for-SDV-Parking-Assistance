#include "drivers.h"
uint8_t crc8_j1850(const uint8_t *p, size_t n)
{
  uint8_t c = 0xFF;
  while (n--) {
    c ^= *p++;
    for (int i = 0; i < 8; i++) c = (uint8_t)((c & 0x80) ? (c << 1) ^ 0x1D : (c << 1));
  }
  return (uint8_t)(c ^ 0xFF);
}
