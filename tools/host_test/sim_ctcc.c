/*
 * sim_ctcc.c - quick demo (make run): the headline comparison in a few seconds,
 * using the same software-in-the-loop model as the full suite (simcore.c).
 * The full Monte Carlo suite with confidence intervals is `make results`.
 * All numbers are SIMULATED.
 */
#include <stdio.h>
#include "simcore.h"
#include "ctcc.h"
#include "zone_fsm.h"

int main(void)
{
  const int order[8] = { CM_SEQ_RAW, CM_SEQ_MEDIAN, CM_BASE, CM_RANDTRIG, CM_EERUF, CM_MOFN, CM_CTCC, CM_CTCC_DA };
  printf("Empty zone, one periodic interferer at 1 m, period 40..75 ms (0.5 ms steps), 4 runs x 1500 frames\n");
  printf("and a pole at 1.5 m with 3 interferers (periods 47.3, 58.1, 66.9 ms at 0.8, 1.4, 2.2 m)\n\n");
  printf("%-10s %8s %12s %12s %16s\n", "method", "rate Hz", "ghost mean%", "ghost worst%", "3-intf avail%");
  for (int k = 0; k < 8; k++) {
    double sum = 0, worst = 0, hz = 0; int n = 0;
    for (double P = 0.040; P <= 0.07501; P += 0.0005) {
      double g = 0;
      for (int s = 0; s < 4; s++) {
        simcfg_t c; sim_default(&c, order[k]); c.frames = 1500; c.seed = 1000u + 17u * s + (uint32_t)(P * 1e5);
        c.nint = 1; c.in[0] = (intf_t){ INTF_PERIODIC, P, 0, 1.0, 1.0 };
        simres_t r; sim_run(&c, &r); g += r.ghost_rate; hz = r.refresh_hz;
      }
      g /= 4; sum += g; n++; if (g > worst) worst = g;
    }
    double av = 0;
    for (int s = 0; s < 8; s++) {
      simcfg_t c; sim_default(&c, order[k]); c.frames = 1500; c.seed = 77u + s;
      c.nint = 3; c.in[0] = (intf_t){ INTF_PERIODIC, 0.0473, 0, 0.8, 1 };
      c.in[1] = (intf_t){ INTF_PERIODIC, 0.0581, 0, 1.4, 1 }; c.in[2] = (intf_t){ INTF_PERIODIC, 0.0669, 0, 2.2, 1 };
      c.target = 1; c.d0 = 1.5;
      simres_t r; sim_run(&c, &r); av += r.avail;
    }
    printf("%-10s %8.1f %12.3f %12.2f %16.2f\n", ctcc_mode_name[order[k]], hz, 100 * sum / n, 100 * worst, 100 * av / 8);
  }
  printf("\n(rate = readings of the zone per second with no obstacle; boost raises it near obstacles)\n");
  return 0;
}
