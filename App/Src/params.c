/**
 * params.c - Parameter service storage (see params.h).
 */
#include "params.h"
#include "stm32f4xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

extern CRC_HandleTypeDef hcrc;

const pdesc_t g_pdesc[PARAM_COUNT] = {
  /* name               default   min     max   int */
  { "mode",               4.0f,   0.0f,   7.0f,  1 },
  { "slot_ms",           55.0f,  30.0f, 120.0f,  0 },
  { "jitter_ms",         15.0f,   0.0f,  40.0f,  0 },
  { "logistic_r",        3.99f,  3.57f,  4.00f,  0 },
  { "vmax",               2.0f,   0.2f,  10.0f,  0 },
  { "ec_m",              0.02f, 0.002f,  0.20f,  0 },
  { "gate_m",            0.06f,  0.01f,  0.50f,  0 },
  { "miss_drop",          3.0f,   1.0f,  20.0f,  1 },
  { "alpha",              0.5f,  0.01f,   1.0f,  0 },
  { "beta",               0.1f,   0.0f,   1.0f,  0 },
  { "range_max_m",        2.5f,   0.3f,   4.0f,  0 },
  { "th_far",             2.5f,   0.1f,   4.0f,  0 },
  { "th_near",            1.2f,   0.1f,   4.0f,  0 },
  { "th_close",           0.6f,   0.1f,   4.0f,  0 },
  { "th_stop",            0.3f,  0.05f,   4.0f,  0 },
  { "hyst_m",            0.05f,   0.0f,   0.5f,  0 },
  { "ttc_raise_s",        1.5f,   0.0f,  10.0f,  0 },
  { "ttc_stop_s",         1.0f,   0.0f,  10.0f,  0 },
  { "ttc_stop_exit_s",    1.5f,   0.0f,  10.0f,  0 },
  { "seq_slot_ms",       60.0f,  30.0f, 250.0f,  0 },
  { "intf_mask",          0.0f,   0.0f,   3.0f,  1 },
  { "intf_period_ms",    55.0f,  10.0f, 600.0f,  0 },
  { "log_level",          1.0f,   0.0f,   2.0f,  1 },
  { "fault_frames",       5.0f,   1.0f, 100.0f,  1 },
  { "recover_frames",    10.0f,   1.0f, 100.0f,  1 },
  { "temp_default_c",    25.0f, -40.0f,  85.0f,  0 },
  { "temp_comp",          1.0f,   0.0f,   1.0f,  1 },
  { "boost",              1.0f,   0.0f,   1.0f,  1 },
  { "slot_dither_ms",     0.0f,   0.0f,  20.0f,  0 },
  { "blocked_m",         0.03f,   0.0f,   0.3f,  0 },
  { "cli_crc",            0.0f,   0.0f,   1.0f,  1 },
  { "can_period_ms",     50.0f,  10.0f,1000.0f,  0 },
  { "auto_reverse",       1.0f,   0.0f,   1.0f,  1 },
  { "oled_period_ms",   100.0f,  30.0f,2000.0f,  0 },
  { "ofs_kind",          -1.0f,  -1.0f,   4.0f,  1 },
  { "tracker",           -1.0f,  -1.0f,   1.0f,  1 },
  { "ida_enable",         1.0f,   0.0f,   1.0f,  1 },
  { "ida_tol_us",       300.0f,  50.0f,2000.0f,  0 },
  { "kf_q",              0.02f, 0.0001f, 10.0f,  0 },
  { "hil_mode",           0.0f,   0.0f,   1.0f,  1 },
  { "hil_zone",           0.0f,   0.0f,   5.0f,  1 },
  { "hil_d_m",            1.5f,   0.05f,  9.0f,  0 },
  { "hil_v_mps",          0.0f,  -3.0f,   3.0f,  0 },
  { "hil_intf_ms",        0.0f,   0.0f, 200.0f,  0 },
  { "hil_intf_dist_m",    1.0f,   0.0f,   5.0f,  0 },
  { "yield_p",            1.0f,  0.05f,   1.0f,  0 },
};

params_t g_p;                 /* active */
static params_t s_pending;    /* edited */
static volatile int s_dirty;
uint32_t g_param_version;
static uint8_t s_from_flash;

/* Flash record in sector 11 */
#define PARAM_FLASH_ADDR   0x080E0000u
#define PARAM_FLASH_SECTOR FLASH_SECTOR_11
#define PARAM_MAGIC        0x4B524150u /* "PARK" */

typedef struct {
  uint32_t magic;
  uint32_t version;
  uint32_t count;
  params_t p;
  uint32_t crc;
} prec_t;

static float *pf(params_t *p, int id) { return ((float *)p) + id; }

static uint32_t rec_crc(const prec_t *r)
{
  /* Hardware CRC unit: CRC-32 (poly 0x04C11DB7) over 32-bit words */
  return HAL_CRC_Calculate(&hcrc, (uint32_t *)r, (sizeof(prec_t) - 4u) / 4u);
}

void params_defaults(void)
{
  taskENTER_CRITICAL();
  for (int i = 0; i < PARAM_COUNT; i++) *pf(&s_pending, i) = g_pdesc[i].def;
  s_dirty = 1;
  taskEXIT_CRITICAL();
}

void params_init(void)
{
  const prec_t *r = (const prec_t *)PARAM_FLASH_ADDR;
  s_from_flash = 0;
  if (r->magic == PARAM_MAGIC && r->count == (uint32_t)PARAM_COUNT && rec_crc(r) == r->crc) {
    memcpy(&g_p, &r->p, sizeof(params_t));
    g_param_version = r->version;
    s_from_flash = 1;
    for (int i = 0; i < PARAM_COUNT; i++) {   /* range check after load */
      float v = *pf(&g_p, i);
      if (!(v >= g_pdesc[i].min && v <= g_pdesc[i].max)) { s_from_flash = 0; break; }
    }
  }
  if (!s_from_flash) {
    for (int i = 0; i < PARAM_COUNT; i++) *pf(&g_p, i) = g_pdesc[i].def;
    g_param_version = 0;
  }
  memcpy(&s_pending, &g_p, sizeof(params_t));
  s_dirty = 0;
}

uint8_t params_loaded_from_flash(void) { return s_from_flash; }

int params_find(const char *s)
{
  if (!s || !*s) return -1;
  if (isdigit((unsigned char)s[0])) {
    int id = atoi(s);
    return (id >= 0 && id < PARAM_COUNT) ? id : -1;
  }
  for (int i = 0; i < PARAM_COUNT; i++) {
    const char *a = g_pdesc[i].name, *b = s;
    while (*a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b)) { a++; b++; }
    if (!*a && !*b) return i;
  }
  return -1;
}

int params_set(int id, float v)
{
  if (id < 0 || id >= PARAM_COUNT) return 1;
  if (!(v >= g_pdesc[id].min && v <= g_pdesc[id].max)) return 2;
  if (g_pdesc[id].is_int) v = (float)(int)(v + 0.5f);
  taskENTER_CRITICAL();
  *pf(&s_pending, id) = v;
  s_dirty = 1;
  taskEXIT_CRITICAL();
  return 0;
}

float params_get(int id)
{
  if (id < 0 || id >= PARAM_COUNT) return 0.0f;
  return *pf(&s_pending, id);
}

int params_pending(void) { return s_dirty; }

/* Called from the scheduler interrupt at the start of a frame, or from a task
 * while the scheduler is stopped. Interrupt-safe: the copy is done with
 * interrupts masked so no reader sees a half-written table. */
void params_apply_pending(void)
{
  if (!s_dirty) return;
  uint32_t prim = __get_PRIMASK();
  __disable_irq();
  memcpy(&g_p, &s_pending, sizeof(params_t));
  s_dirty = 0;
  if (!prim) __enable_irq();
}

int params_commit(void)
{
  static prec_t rec;  /* not on the task stack */
  rec.magic = PARAM_MAGIC;
  rec.version = g_param_version + 1u;
  rec.count = (uint32_t)PARAM_COUNT;
  taskENTER_CRITICAL();
  memcpy(&rec.p, &s_pending, sizeof(params_t));
  taskEXIT_CRITICAL();
  rec.crc = rec_crc(&rec);

  FLASH_EraseInitTypeDef er = {0};
  uint32_t bad = 0;
  er.TypeErase = FLASH_TYPEERASE_SECTORS;
  er.Sector = PARAM_FLASH_SECTOR;
  er.NbSectors = 1;
  er.VoltageRange = FLASH_VOLTAGE_RANGE_3;

  HAL_FLASH_Unlock();
  __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                         FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
  int err = (HAL_FLASHEx_Erase(&er, &bad) != HAL_OK);
  const uint32_t *w = (const uint32_t *)&rec;
  for (uint32_t i = 0; !err && i < sizeof(prec_t) / 4u; i++)
    err = (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, PARAM_FLASH_ADDR + 4u * i, w[i]) != HAL_OK);
  HAL_FLASH_Lock();

  if (!err && rec_crc((const prec_t *)PARAM_FLASH_ADDR) == rec.crc) {
    g_param_version = rec.version;
    return 0;
  }
  return 1;
}
