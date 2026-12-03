/*
 * simtwo.h - two cars that both run the firmware (symmetric coexistence, E11).
 * Each car has one empty zone that hears the other car's trigger pulse. Both run
 * the firmware's own planner (ctcc_plan_slot), consistency test and IDA. SIMULATED.
 */
#ifndef SIMTWO_H
#define SIMTWO_H
#include <stdint.h>

typedef struct {
  double ghost;       /* share of slots in which a car reports an obstacle in its empty zone (both cars) */
  double hit;         /* share of triggers whose range window held the other car's pulse */
  double lock_frac;   /* share of triggers with an IDA lock held */
  double yield_frac;  /* share of planned triggers where the car held a conflicting offset */
} twocar_res_t;

/* mode: CM_CTCC or CM_CTCC_DA; yield_p: 1 = always move on a conflict */
void sim_twocar(int mode, float yield_p, uint32_t seed, int slots, double dist_m, twocar_res_t *r);

#endif
