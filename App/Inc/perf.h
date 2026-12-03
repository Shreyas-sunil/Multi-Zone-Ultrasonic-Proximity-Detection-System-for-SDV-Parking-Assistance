/**
 * perf.h - Cycle-accurate execution-time counters (DWT CYCCNT, 168 MHz).
 * Read with the CLI command PERF; cleared with PERF RESET. Used for the
 * on-target latency and CPU-cost table (bench test B5).
 */
#ifndef PERF_H
#define PERF_H
#include <stdint.h>

typedef struct { uint32_t n, max; uint64_t sum; } perf_t;
enum { PERF_PLAN = 0, PERF_TRACK, PERF_IDA_OBS, PERF_IDA_EST, PERF_PIPE, PERF_COUNT };
extern volatile perf_t g_perf[PERF_COUNT];
extern const char *const g_perf_name[PERF_COUNT];

static inline uint32_t perf_now(void) { return *(volatile uint32_t *)0xE0001004u; } /* DWT->CYCCNT */
static inline void perf_add(int k, uint32_t t0)
{
  uint32_t c = perf_now() - t0;
  volatile perf_t *p = &g_perf[k];
  p->n++; p->sum += c;
  if (c > p->max) p->max = c;
}
void perf_reset(void);
#endif
