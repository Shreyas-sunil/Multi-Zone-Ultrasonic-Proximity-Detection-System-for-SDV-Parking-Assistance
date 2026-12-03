/* Host stub: lets App/Src/crc8.c build on a PC for the unit tests. */
#ifndef DRIVERS_H
#define DRIVERS_H
#include <stdint.h>
#include <stddef.h>
uint8_t crc8_j1850(const uint8_t *p, size_t n);
#endif
