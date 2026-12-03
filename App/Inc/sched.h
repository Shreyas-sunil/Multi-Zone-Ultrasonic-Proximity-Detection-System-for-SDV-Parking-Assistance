/**
 * sched.h - Hardware side of the measurement schedule.
 *  TIM5 (32-bit, 1 MHz): timebase; compare channel 1 fires slot and trigger events.
 *  TIM3 / TIM2 (1 MHz): input capture on both edges of each echo line.
 *  TIM7: free-running interferer (two extra HC-SR04 = "neighbouring car").
 * The slot plan itself (pairs, chaotic offsets, boost) comes from ctcc.c.
 */
#ifndef SCHED_H
#define SCHED_H
#include <stdint.h>
#include "app.h"
#include "ida.h"

typedef enum { SCHED_RUN = 0, SCHED_SELFTEST = 1 } sched_kind_t;

void     sched_init(void);                 /* after timers are initialised */
void     sched_start(sched_kind_t kind);
void     sched_stop(void);
uint8_t  sched_running(void);
uint8_t  sched_selftest_done(void);
uint8_t  sched_selftest_pass(uint8_t zone); /* triggers that produced an echo edge within 2 ms */
void     sched_set_boost(uint8_t mask);    /* zones fired in every slot (CLOSE/STOP/candidate) */
void     sched_update_interferer(void);    /* apply intf_mask / intf_period_ms */
uint32_t sched_frame(void);
uint32_t sched_trigger_count(uint8_t zone);
void     sched_set_avoid(uint8_t zone, const ida_avoid_t *a);   /* from the sense task */
void     sched_avoid_stats(uint32_t *moved, uint32_t *failed);
float    sched_hil_truth(uint32_t t_us);                       /* HIL virtual target distance */
void     sched_hil_restart(void);

#define SELFTEST_SHOTS 5u

#endif
