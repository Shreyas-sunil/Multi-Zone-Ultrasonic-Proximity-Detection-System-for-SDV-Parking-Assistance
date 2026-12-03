## Resources (static analysis of the ARM build; host timing is NOT on-target timing)

| Module | text [B] | data [B] | bss [B] |
|---|---|---|---|
| ctcc.c | 3200 | 0 | 0 |
| ida.c | 2172 | 0 | 0 |
| zone_fsm.c | 420 | 0 | 0 |

| State | bytes (ARM) | count | total [B] |
|---|---|---|---|
| zfsm_t | 5 | 6 | 30 |
| ida_avoid_t | 28 | 6 | 168 |
| ctcc_chaos_t | 68 | 1 | 68 |
| ctcc_track_t | 112 | 6 | 672 |
| ida_t | 304 | 6 | 1824 |

Worst-case stack per function (bytes, -fstack-usage):

| Function | stack [B] |
|---|---|
| ida_estimate | 424 |
| ctcc_track_update | 80 |
| ctcc_plan_slot | 64 |
| ctcc_chaos_init | 40 |
| ctcc_chaos_next | 24 |
| ida_observe | 20 |
| ida_explains | 16 |
| ida_snapshot | 8 |

| Host call (x86, -O2) | time per call |
|---|---|
| ctcc_track_update | 6 ns |
| ida_estimate (32 readings, full search) | 2.7 us |

On the board, `PERF` reports the same steps in CPU cycles (bench test B5).
