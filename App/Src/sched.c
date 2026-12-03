/**
 * sched.c - Trigger scheduler, echo capture and interferer generator.
 *
 * All three interrupts (TIM5, TIM3, TIM2, TIM7) run at the same NVIC priority,
 * so they never pre-empt each other and share the per-zone state safely.
 */
#include "sched.h"
#include "ctcc.h"
#include "ida.h"
#include "perf.h"
#include "params.h"
#include "FreeRTOS.h"
#include "queue.h"
#include <string.h>

extern TIM_HandleTypeDef htim2, htim3, htim5, htim7;
extern QueueHandle_t g_raw_q;
extern RNG_HandleTypeDef hrng;

/* zone -> capture timer channel (report pin table) */
typedef struct { TIM_TypeDef *tim; uint8_t ch; GPIO_TypeDef *port; uint16_t pin; uint32_t mask; } cap_map_t;
static const cap_map_t CAP[NZ] = {
  { TIM3, 1, GPIOB, GPIO_PIN_4,  0xFFFFu },      /* RL  PB4  */
  { TIM3, 2, GPIOB, GPIO_PIN_5,  0xFFFFu },      /* RCL PB5  */
  { TIM3, 3, GPIOB, GPIO_PIN_0,  0xFFFFu },      /* RCR PB0  */
  { TIM3, 4, GPIOB, GPIO_PIN_1,  0xFFFFu },      /* RR  PB1  */
  { TIM2, 1, GPIOA, GPIO_PIN_15, 0xFFFFFFFFu },  /* FL  PA15 */
  { TIM2, 2, GPIOB, GPIO_PIN_3,  0xFFFFFFFFu },  /* FR  PB3  */
};

typedef struct {
  uint8_t  armed, rose;
  uint32_t t_trig;     /* TIM5 */
  uint32_t cap_trig;   /* capture timer count at trigger */
  uint32_t cap_rise;
} zflight_t;

static volatile uint8_t s_running, s_kind, s_st_done;
static zflight_t s_zf[NZ];
static uint8_t   s_st_pass[NZ];
static uint32_t  s_trig_count[NZ];
static volatile uint8_t s_boost;

static ctcc_chaos_t     s_chaos;
static ctcc_sched_cfg_t s_cfg;          /* latched at each frame start */
static ctcc_slot_plan_t s_plan;
static ida_avoid_t      s_av[NZ];      /* IDA locks published by the sense task */
static uint8_t  s_slot, s_nslots, s_iev, s_fired;
static uint32_t s_slot_t0, s_frame, s_st_slots;
static BaseType_t s_woken;

/* ---------- helpers ---------- */

uint32_t now_us(void) { return TIM5->CNT; }

void delay_us(uint32_t us)
{
  uint32_t start = DWT->CYCCNT, n = us * (SystemCoreClock / 1000000u);
  while ((DWT->CYCCNT - start) < n) { }
}

static uint32_t hw_rng(void *ctx)
{
  (void)ctx;
  /* direct register access: safe in interrupt context */
  for (int i = 0; i < 200; i++)
    if (RNG->SR & RNG_SR_DRDY) return RNG->DR;
  static uint32_t x = 0x2545F491u;            /* fallback xorshift */
  x ^= x << 13; x ^= x >> 17; x ^= x << 5;
  return x ^ DWT->CYCCNT;
}

static inline uint32_t cap_cnt(uint8_t z) { return CAP[z].tim->CNT; }

static void push(uint8_t z, uint8_t kind, uint32_t t, uint32_t w)
{
  raw_reading_t r = { .zone = z, .kind = kind, .slot = s_slot, .mode = s_cfg.mode,
                      .t_trig_us = t, .width_us = w, .frame = s_frame };
  if (g_raw_q) xQueueSendFromISR(g_raw_q, &r, &s_woken);
}

static void latch_cfg(void)
{
  params_apply_pending();                      /* parameters change only here */
  ctcc_preset(&s_cfg, NULL, (uint8_t)g_p.mode);   /* paired / offsets / avoid per method */
  if (g_p.ofs_kind >= 0.0f) s_cfg.ofs = (uint8_t)g_p.ofs_kind;
  if (g_p.ida_enable < 0.5f) s_cfg.avoid = 0;
  s_cfg.yield_p = g_p.yield_p;
  s_cfg.slot_ms      = g_p.slot_ms;
  s_cfg.jitter_ms    = g_p.jitter_ms;
  s_cfg.r            = g_p.logistic_r;
  s_cfg.seq_slot_ms  = g_p.seq_slot_ms;
  s_cfg.dither_ms    = g_p.slot_dither_ms;
  s_cfg.boost_enable = (uint8_t)g_p.boost;
  s_cfg.reseed_every = 1000;
  if (s_kind == SCHED_SELFTEST) { ctcc_preset(&s_cfg, NULL, MODE_SEQ_RAW); s_cfg.seq_slot_ms = 60.0f; }
  s_nslots = ctcc_slots_per_frame(&s_cfg);
}

/* ---------- hardware-in-the-loop echo injection (bench test B3) ----------
 * With hil_mode = 1 the echo wire of zone hil_zone is replaced by a jumper from
 * PC6. On every trigger of that zone the firmware computes the echo a virtual
 * world would return (target at hil_d_m closing at hil_v_mps, plus an optional
 * periodic interferer) and drives PC6 high for exactly that width, timed by
 * TIM5 channel 2. The whole on-target chain (capture ISR, queue, tracker, IDA,
 * zone FSM, CAN) then runs on real silicon against a known ground truth. */
#define HIL_PORT   GPIOC
#define HIL_PIN    GPIO_PIN_6
#define HIL_RISE_US 450u         /* HC-SR04 echo rises after its 8-cycle burst */
static volatile uint8_t  s_hil_state;   /* 0 idle, 1 waiting rise, 2 waiting fall */
static volatile uint32_t s_hil_fall;
static uint32_t s_hil_t0;
static uint8_t  s_hil_running;

float sched_hil_truth(uint32_t t_us)
{
  float d = g_p.hil_d_m - g_p.hil_v_mps * (float)(int32_t)(t_us - s_hil_t0) * 1e-6f;
  return d < 0.05f ? 0.05f : d;
}

void sched_hil_restart(void) { s_hil_t0 = TIM5->CNT; }

static void hil_arm(uint32_t t_trig)
{
  if (!s_hil_running) { s_hil_t0 = t_trig; s_hil_running = 1; }
  float c = speed_of_sound(g_temp_ok ? g_temp_c : g_p.temp_default_c);
  float d = sched_hil_truth(t_trig);
  uint32_t w = 38000u;                                         /* module time-out */
  if (g_p.hil_d_m < 4.0f && d < 4.0f) w = (uint32_t)(2.0f * d / c * 1e6f);
  if (g_p.hil_intf_ms > 0.0f) {
    uint32_t P = (uint32_t)(g_p.hil_intf_ms * 1000.0f);
    uint32_t dly = (uint32_t)(g_p.hil_intf_dist_m / c * 1e6f);
    uint32_t x = (t_trig + 600u - dly) % P;                     /* pulses at k*P + dly */
    uint32_t a = 600u + (x ? P - x : 0u);
    if (a < w) w = a;
  }
  uint32_t rise = t_trig + HIL_RISE_US;
  s_hil_fall = rise + w;
  s_hil_state = 1;
  TIM5->CCR2 = rise;
  TIM5->SR = ~TIM_SR_CC2IF;
  TIM5->DIER |= TIM_DIER_CC2IE;
}

static void hil_irq(void)
{
  if (s_hil_state == 1) {
    HIL_PORT->BSRR = HIL_PIN;
    s_hil_state = 2;
    TIM5->CCR2 = s_hil_fall;
    if ((int32_t)(s_hil_fall - TIM5->CNT) > 2) return;
  }
  HIL_PORT->BSRR = (uint32_t)HIL_PIN << 16;
  s_hil_state = 0;
  TIM5->DIER &= ~TIM_DIER_CC2IE;
}

/* ---------- trigger ---------- */

static void fire(uint8_t z)
{
  zflight_t *f = &s_zf[z];
  f->cap_trig = cap_cnt(z);
  f->t_trig = TIM5->CNT;
  f->armed = 1;
  f->rose = 0;
  s_fired |= (uint8_t)(1u << z);
  s_trig_count[z]++;
  TRIG_PORT->BSRR = TRIG_PIN(z);
  delay_us(10);                                /* HC-SR04 needs >= 10 us */
  TRIG_PORT->BSRR = (uint32_t)TRIG_PIN(z) << 16;
  if (g_p.hil_mode >= 0.5f && z == (uint8_t)g_p.hil_zone && s_kind == SCHED_RUN && s_hil_state == 0)
    hil_arm(f->t_trig);
}

/* ---------- slots ---------- */

static void slot_end(void)
{
  for (uint8_t z = 0; z < NZ; z++) {
    if (!(s_fired & (1u << z))) continue;
    zflight_t *f = &s_zf[z];
    if (f->armed) {
      /* rising edge but no falling edge: module timed out (nothing in range);
       * no edge at all: sensor fault candidate */
      push(z, f->rose ? RD_TIMEOUT : RD_NOEDGE, f->t_trig, 0);
      f->armed = 0;
    }
  }
  s_fired = 0;
}

static void slot_begin(uint32_t t0)
{
  s_slot_t0 = t0;
  if (s_slot == 0) {
    latch_cfg();
    s_frame++;
    push(0xFF, RD_FRAME, t0, 0);
  }
  if (s_kind == SCHED_SELFTEST) {
    /* each sensor 5 times, one per 60 ms slot */
    s_plan.n = 1;
    s_plan.zone[0] = (uint8_t)(s_st_slots % NZ);
    s_plan.offset_us[0] = 0;
    s_plan.slot_len_us = 60000u;
  } else {
    uint32_t c0 = perf_now();
    ctcc_plan_slot(&s_cfg, &s_chaos, s_slot, s_boost, t0, s_av, &s_plan);
    perf_add(PERF_PLAN, c0);
  }
  s_iev = 0;
}

static void run_events(void)
{
  for (;;) {
    if (!s_running) return;
    uint32_t t_ev;
    int is_end = (s_iev >= s_plan.n);
    t_ev = s_slot_t0 + (is_end ? s_plan.slot_len_us : s_plan.offset_us[s_iev]);

    int32_t ahead = (int32_t)(t_ev - TIM5->CNT);
    if (ahead > 3) {
      TIM5->CCR1 = t_ev;
      if ((int32_t)(t_ev - TIM5->CNT) > 1) return;   /* armed in time */
      continue;                                      /* missed: handle now */
    }

    if (!is_end) {
      fire(s_plan.zone[s_iev]);
      s_iev++;
      continue;
    }

    slot_end();
    if (s_kind == SCHED_SELFTEST) {
      if (++s_st_slots >= SELFTEST_SHOTS * NZ) {
        s_running = 0;
        s_st_done = 1;
        TIM5->DIER &= ~TIM_DIER_CC1IE;
        return;
      }
    }
    s_slot = (uint8_t)((s_slot + 1u) % s_nslots);
    slot_begin(t_ev);
  }
}

void TIM5_IRQHandler(void)
{
  s_woken = pdFALSE;
  if ((TIM5->SR & TIM_SR_CC2IF) && (TIM5->DIER & TIM_DIER_CC2IE)) {
    TIM5->SR = ~TIM_SR_CC2IF;
    hil_irq();
  }
  if (TIM5->SR & TIM_SR_CC1IF) {
    TIM5->SR = ~TIM_SR_CC1IF;
    run_events();
  }
  portYIELD_FROM_ISR(s_woken);
}

/* ---------- echo capture ---------- */

static void edge(uint8_t z, uint32_t ccr)
{
  zflight_t *f = &s_zf[z];
  if (!f->armed) return;
  int level = (CAP[z].port->IDR & CAP[z].pin) != 0;
  uint32_t m = CAP[z].mask;
  if (level) {
    if (!f->rose) {
      f->rose = 1;
      f->cap_rise = ccr;
      if (s_kind == SCHED_SELFTEST && ((ccr - f->cap_trig) & m) < 2000u)
        s_st_pass[z]++;
    }
  } else if (f->rose) {
    uint32_t w = (ccr - f->cap_rise) & m;
    f->armed = 0;
    push(z, RD_ECHO, f->t_trig, w);
  }
}

static void cap_irq(TIM_TypeDef *tim, uint8_t z_ch1)
{
  uint32_t sr = tim->SR;
  uint8_t nch = (tim == TIM3) ? 4 : 2;
  for (uint8_t ch = 0; ch < nch; ch++) {
    uint32_t flag = TIM_SR_CC1IF << ch;
    if (!(sr & flag)) continue;
    uint32_t ccr = (&tim->CCR1)[ch];           /* reading CCRx clears CCxIF */
    tim->SR = ~(flag | (TIM_SR_CC1OF << ch));
    edge((uint8_t)(z_ch1 + ch), ccr);
  }
}

void TIM3_IRQHandler(void) { s_woken = pdFALSE; cap_irq(TIM3, Z_RL); portYIELD_FROM_ISR(s_woken); }
void TIM2_IRQHandler(void) { s_woken = pdFALSE; cap_irq(TIM2, Z_FL); portYIELD_FROM_ISR(s_woken); }

/* ---------- interferer ("neighbouring car") ---------- */

void TIM7_IRQHandler(void)
{
  if (TIM7->SR & TIM_SR_UIF) {
    TIM7->SR = ~TIM_SR_UIF;
    uint32_t m = (uint32_t)g_p.intf_mask, pins = 0;
    if (m & 1u) pins |= INTF_A_PIN;
    if (m & 2u) pins |= INTF_B_PIN;
    if (pins) {
      INTF_PORT->BSRR = pins;
      delay_us(10);
      INTF_PORT->BSRR = pins << 16;
    }
  }
}

void sched_update_interferer(void)
{
  /* TIM7 runs at 100 kHz (10 us per count) */
  uint32_t m = (uint32_t)g_p.intf_mask;
  uint32_t arr = (uint32_t)(g_p.intf_period_ms * 100.0f + 0.5f);
  if (arr < 2u) arr = 2u;
  if (arr > 65536u) arr = 65536u;
  if (m == 0u) {
    TIM7->CR1 &= ~TIM_CR1_CEN;
    return;
  }
  TIM7->ARR = arr - 1u;
  if (TIM7->CNT >= arr) TIM7->CNT = 0;
  TIM7->DIER |= TIM_DIER_UIE;
  TIM7->CR1 |= TIM_CR1_CEN;
}

/* ---------- control ---------- */

void sched_init(void)
{
  ctcc_chaos_init(&s_chaos, hw_rng, NULL);
  memset(s_av, 0, sizeof(s_av));
  /* PC6: HIL echo output (push-pull, low) */
  RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
  (void)RCC->AHB1ENR;
  HIL_PORT->BSRR = (uint32_t)HIL_PIN << 16;
  HIL_PORT->MODER = (HIL_PORT->MODER & ~(3u << (6 * 2))) | (1u << (6 * 2));
  HIL_PORT->OSPEEDR |= (2u << (6 * 2));
  /* capture on both edges, interrupts enabled per channel */
  for (uint8_t z = 0; z < NZ; z++) {
    uint8_t ch = (uint8_t)(CAP[z].ch - 1u);
    CAP[z].tim->CCER |= (TIM_CCER_CC1P | TIM_CCER_CC1NP) << (4u * ch);
  }
}

void sched_start(sched_kind_t kind)
{
  sched_stop();
  taskENTER_CRITICAL();
  memset(s_zf, 0, sizeof(s_zf));
  if (kind == SCHED_SELFTEST) { memset(s_st_pass, 0, sizeof(s_st_pass)); s_st_slots = 0; s_st_done = 0; }
  s_kind = (uint8_t)kind;
  s_slot = 0;
  s_fired = 0;
  s_running = 1;
  s_woken = pdFALSE;
  slot_begin(TIM5->CNT + 1000u);
  TIM5->CCR1 = s_slot_t0;
  TIM5->SR = ~TIM_SR_CC1IF;
  TIM5->DIER |= TIM_DIER_CC1IE;
  taskEXIT_CRITICAL();
}

void sched_stop(void)
{
  taskENTER_CRITICAL();
  s_running = 0;
  TIM5->DIER &= ~TIM_DIER_CC1IE;
  TIM5->SR = ~TIM_SR_CC1IF;
  for (uint8_t z = 0; z < NZ; z++) s_zf[z].armed = 0;
  taskEXIT_CRITICAL();
}

uint8_t  sched_running(void) { return s_running; }
uint8_t  sched_selftest_done(void) { return s_st_done; }
uint8_t  sched_selftest_pass(uint8_t z) { return s_st_pass[z]; }
void     sched_set_boost(uint8_t m) { s_boost = m; }
void     sched_set_avoid(uint8_t z, const ida_avoid_t *a)
{
  if (z >= NZ) return;
  uint32_t prim = __get_PRIMASK();
  __disable_irq();
  s_av[z] = *a;
  if (!prim) __enable_irq();
}
void     sched_avoid_stats(uint32_t *moved, uint32_t *failed) { *moved = s_chaos.n_avoid; *failed = s_chaos.n_avoid_fail; }
uint32_t sched_frame(void) { return s_frame; }
uint32_t sched_trigger_count(uint8_t z) { return s_trig_count[z]; }
