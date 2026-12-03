# Simulated results (software in the loop)

Every number below comes from `tools/host_test/experiments`, which runs the firmware's own `ctcc.c`, `ida.c` and `zone_fsm.c` on a PC against the HC-SR04 timing model in `simcore.c`. **All results are simulated, none are bench measurements.** Values are mean ± 95 % confidence half-width (Student t over independent runs; each run has its own interferer phase, chaotic seed and noise).

## E1. Ghost rate against interferer period (40 to 75 ms, 0.25 ms steps)

One periodic HC-SR04 at 1 m facing an empty zone; 50 runs × 2,000 frames per period.

| Method | Mean ghost frames [%] (95 % CI over runs) | Worst period [%] | at [ms] |
|---|---|---|---|
| Sequential | 25.190 ± 0.200 | 38.00 | 45.00 |
| Sequential + median-3 | 13.659 ± 0.209 | 37.96 | 45.00 |
| Base paper adapted (chaotic only) | 25.098 ± 0.095 | 35.92 | 41.25 |
| Random trigger [Singh 2020] | 25.104 ± 0.099 | 34.88 | 40.00 |
| EERUF [Borenstein 1995] | 1.736 ± 0.027 | 15.98 | 45.00 |
| 3-of-5 persistence | 3.580 ± 0.063 | 18.90 | 41.25 |
| CTCC v1 (previous) | 0.013 ± 0.002 | 0.25 | 61.50 |
| CTCC-DA (proposed) | 0.000 ± 0.000 | 0.00 | 61.50 |
| CTCC+equalised | 0.019 ± 0.002 | 0.39 | 55.50 |
| CTCC+uniform | 0.030 ± 0.001 | 0.20 | 55.00 |

## E2. Number of interferers (periods 40 to 75 ms and distances 0.5 to 3 m drawn per run)

50 runs × 2,000 frames per cell. Ghost = empty zone; availability and wrong-distance = pole at 1.5 m.

| Method | K | Ghost [%] | Availability [%] | Wrong distance [%] |
|---|---|---|---|---|
| Sequential | 0 | 0.00 ± 0.00 | 100.00 ± 0.00 | 0.00 ± 0.00 |
| Sequential | 1 | 25.28 ± 1.30 | 86.35 ± 0.69 | 13.65 ± 0.69 |
| Sequential | 2 | 43.31 ± 1.48 | 74.84 ± 0.96 | 25.16 ± 0.96 |
| Sequential | 3 | 57.20 ± 1.44 | 65.08 ± 1.03 | 34.92 ± 1.03 |
| Sequential | 4 | 68.88 ± 1.25 | 55.48 ± 1.01 | 44.52 ± 1.01 |
| Sequential + median-3 | 0 | 0.00 ± 0.00 | 99.90 ± 0.00 | 0.00 ± 0.00 |
| Sequential + median-3 | 1 | 11.36 ± 2.97 | 96.82 ± 1.59 | 3.08 ± 1.59 |
| Sequential + median-3 | 2 | 37.52 ± 2.62 | 85.04 ± 1.40 | 14.86 ± 1.40 |
| Sequential + median-3 | 3 | 58.47 ± 2.55 | 72.56 ± 1.59 | 27.34 ± 1.59 |
| Sequential + median-3 | 4 | 76.27 ± 1.96 | 59.55 ± 1.51 | 40.34 ± 1.51 |
| Base paper adapted (chaotic only) | 0 | 0.00 ± 0.00 | 100.00 ± 0.00 | 0.00 ± 0.00 |
| Base paper adapted (chaotic only) | 1 | 25.17 ± 1.31 | 86.32 ± 0.74 | 13.68 ± 0.74 |
| Base paper adapted (chaotic only) | 2 | 43.30 ± 1.67 | 74.89 ± 0.88 | 25.11 ± 0.88 |
| Base paper adapted (chaotic only) | 3 | 57.48 ± 1.39 | 64.99 ± 0.99 | 35.01 ± 0.99 |
| Base paper adapted (chaotic only) | 4 | 68.84 ± 1.29 | 55.41 ± 1.00 | 44.59 ± 1.00 |
| Random trigger [Singh 2020] | 0 | 0.00 ± 0.00 | 100.00 ± 0.00 | 0.00 ± 0.00 |
| Random trigger [Singh 2020] | 1 | 25.19 ± 1.29 | 86.25 ± 0.72 | 13.75 ± 0.72 |
| Random trigger [Singh 2020] | 2 | 43.13 ± 1.64 | 74.92 ± 0.93 | 25.08 ± 0.93 |
| Random trigger [Singh 2020] | 3 | 57.37 ± 1.44 | 65.14 ± 1.00 | 34.86 ± 1.00 |
| Random trigger [Singh 2020] | 4 | 68.75 ± 1.25 | 55.73 ± 1.07 | 44.27 ± 1.07 |
| EERUF [Borenstein 1995] | 0 | 0.00 ± 0.00 | 99.95 ± 0.00 | 0.00 ± 0.00 |
| EERUF [Borenstein 1995] | 1 | 2.54 ± 1.48 | 76.91 ± 1.30 | 3.71 ± 0.74 |
| EERUF [Borenstein 1995] | 2 | 5.75 ± 1.38 | 59.84 ± 1.73 | 7.01 ± 0.75 |
| EERUF [Borenstein 1995] | 3 | 9.43 ± 1.16 | 45.82 ± 1.54 | 10.16 ± 0.74 |
| EERUF [Borenstein 1995] | 4 | 13.55 ± 1.05 | 34.60 ± 1.38 | 13.59 ± 0.71 |
| 3-of-5 persistence | 0 | 0.00 ± 0.00 | 99.90 ± 0.00 | 0.00 ± 0.00 |
| 3-of-5 persistence | 1 | 3.86 ± 1.10 | 86.23 ± 0.74 | 13.66 ± 0.75 |
| 3-of-5 persistence | 2 | 15.82 ± 1.84 | 74.79 ± 0.88 | 25.08 ± 0.88 |
| 3-of-5 persistence | 3 | 30.99 ± 2.04 | 64.90 ± 0.99 | 34.96 ± 0.99 |
| 3-of-5 persistence | 4 | 47.93 ± 1.89 | 55.32 ± 1.00 | 44.53 ± 0.99 |
| CTCC v1 (previous) | 0 | 0.00 ± 0.00 | 100.00 ± 0.00 | 0.00 ± 0.00 |
| CTCC v1 (previous) | 1 | 0.02 ± 0.02 | 99.48 ± 0.28 | 0.00 ± 0.00 |
| CTCC v1 (previous) | 2 | 0.07 ± 0.04 | 96.85 ± 0.82 | 0.00 ± 0.00 |
| CTCC v1 (previous) | 3 | 0.13 ± 0.04 | 91.63 ± 1.52 | 0.02 ± 0.01 |
| CTCC v1 (previous) | 4 | 0.26 ± 0.07 | 80.10 ± 1.83 | 0.06 ± 0.02 |
| CTCC-DA (proposed) | 0 | 0.00 ± 0.00 | 100.00 ± 0.00 | 0.00 ± 0.00 |
| CTCC-DA (proposed) | 1 | 0.00 ± 0.00 | 99.95 ± 0.03 | 0.00 ± 0.00 |
| CTCC-DA (proposed) | 2 | 0.00 ± 0.00 | 99.75 ± 0.10 | 0.00 ± 0.00 |
| CTCC-DA (proposed) | 3 | 0.01 ± 0.02 | 99.27 ± 0.23 | 0.00 ± 0.00 |
| CTCC-DA (proposed) | 4 | 0.03 ± 0.02 | 97.43 ± 0.47 | 0.01 ± 0.01 |

## E3. Interferer type (one interferer at 1 m)

periodic; jittered = periodic ± 2 ms; random = interval uniform in 40 to 75 ms; ctcc_car = another car running paired chaotic slots.

| Method | Type | Ghost [%] | Availability, pole at 1.5 m [%] |
|---|---|---|---|
| Sequential | periodic | 26.04 ± 1.35 | 85.93 ± 0.78 |
| Sequential | jittered | 25.57 ± 1.15 | 86.04 ± 0.69 |
| Sequential | random | 24.30 ± 0.33 | 86.73 ± 0.23 |
| Sequential | ctcc_car | 34.36 ± 0.22 | 81.88 ± 0.25 |
| Sequential + median-3 | periodic | 13.83 ± 3.24 | 95.86 ± 1.56 |
| Sequential + median-3 | jittered | 12.27 ± 2.45 | 96.50 ± 1.35 |
| Sequential + median-3 | random | 14.91 ± 0.37 | 95.00 ± 0.21 |
| Sequential + median-3 | ctcc_car | 24.18 ± 0.29 | 91.95 ± 0.23 |
| Base paper adapted (chaotic only) | periodic | 25.96 ± 1.34 | 86.02 ± 0.71 |
| Base paper adapted (chaotic only) | jittered | 25.41 ± 1.16 | 86.32 ± 0.60 |
| Base paper adapted (chaotic only) | random | 24.32 ± 0.28 | 86.88 ± 0.20 |
| Base paper adapted (chaotic only) | ctcc_car | 40.22 ± 9.48 | 76.09 ± 5.67 |
| Random trigger [Singh 2020] | periodic | 25.98 ± 1.36 | 85.89 ± 0.75 |
| Random trigger [Singh 2020] | jittered | 25.56 ± 1.18 | 86.14 ± 0.62 |
| Random trigger [Singh 2020] | random | 24.38 ± 0.28 | 87.01 ± 0.25 |
| Random trigger [Singh 2020] | ctcc_car | 40.64 ± 10.02 | 75.35 ± 6.22 |
| EERUF [Borenstein 1995] | periodic | 1.82 ± 1.30 | 76.32 ± 1.13 |
| EERUF [Borenstein 1995] | jittered | 1.58 ± 0.90 | 76.54 ± 0.96 |
| EERUF [Borenstein 1995] | random | 1.63 ± 0.08 | 77.70 ± 0.30 |
| EERUF [Borenstein 1995] | ctcc_car | 0.61 ± 0.29 | 61.93 ± 7.83 |
| 3-of-5 persistence | periodic | 3.89 ± 1.13 | 85.92 ± 0.71 |
| 3-of-5 persistence | jittered | 2.81 ± 0.81 | 86.23 ± 0.61 |
| 3-of-5 persistence | random | 3.40 ± 0.18 | 86.79 ± 0.20 |
| 3-of-5 persistence | ctcc_car | 27.71 ± 8.62 | 76.00 ± 5.67 |
| CTCC v1 (previous) | periodic | 0.00 ± 0.00 | 99.72 ± 0.23 |
| CTCC v1 (previous) | jittered | 0.01 ± 0.01 | 99.93 ± 0.09 |
| CTCC v1 (previous) | random | 0.01 ± 0.01 | 99.60 ± 0.05 |
| CTCC v1 (previous) | ctcc_car | 0.17 ± 0.09 | 91.79 ± 3.22 |
| CTCC-DA (proposed) | periodic | 0.00 ± 0.00 | 99.96 ± 0.02 |
| CTCC-DA (proposed) | jittered | 0.00 ± 0.01 | 99.93 ± 0.09 |
| CTCC-DA (proposed) | random | 0.01 ± 0.01 | 99.60 ± 0.05 |
| CTCC-DA (proposed) | ctcc_car | 0.16 ± 0.08 | 92.14 ± 2.99 |

## E4. Static pole at 0.5 to 2.4 m with 0, 1 or 2 interferers

| Method | K | Availability [%] (mean over distances) | Confirmation delay [ms] (median over runs) | Never confirmed [% of runs] |
|---|---|---|---|---|
| Sequential | 0 | 100.00 ± 0.00 | 0 | 0.0 |
| Sequential | 1 | 86.23 ± 1.12 | 0 | 0.0 |
| Sequential | 2 | 75.32 ± 1.62 | 0 | 0.0 |
| Sequential + median-3 | 0 | 99.67 ± 0.00 | 720 | 0.0 |
| Sequential + median-3 | 1 | 94.43 ± 1.15 | 720 | 0.0 |
| Sequential + median-3 | 2 | 83.32 ± 1.69 | 720 | 0.0 |
| Base paper adapted (chaotic only) | 0 | 100.00 ± 0.00 | 11 | 0.0 |
| Base paper adapted (chaotic only) | 1 | 86.92 ± 0.96 | 13 | 0.0 |
| Base paper adapted (chaotic only) | 2 | 75.34 ± 1.62 | 14 | 0.0 |
| Random trigger [Singh 2020] | 0 | 100.00 ± 0.00 | 7 | 0.0 |
| Random trigger [Singh 2020] | 1 | 86.89 ± 0.97 | 8 | 0.0 |
| Random trigger [Singh 2020] | 2 | 75.29 ± 1.64 | 10 | 0.0 |
| EERUF [Borenstein 1995] | 0 | 99.83 ± 0.00 | 165 | 0.0 |
| EERUF [Borenstein 1995] | 1 | 78.12 ± 1.82 | 165 | 0.0 |
| EERUF [Borenstein 1995] | 2 | 61.26 ± 2.65 | 165 | 0.0 |
| 3-of-5 persistence | 0 | 99.67 ± 0.00 | 337 | 0.0 |
| 3-of-5 persistence | 1 | 86.58 ± 0.96 | 341 | 0.0 |
| 3-of-5 persistence | 2 | 74.83 ± 1.66 | 343 | 0.0 |
| CTCC v1 (previous) | 0 | 100.00 ± 0.00 | 117 | 0.0 |
| CTCC v1 (previous) | 1 | 99.24 ± 0.27 | 122 | 0.0 |
| CTCC v1 (previous) | 2 | 93.98 ± 1.13 | 169 | 0.0 |
| CTCC-DA (proposed) | 0 | 100.00 ± 0.00 | 117 | 0.0 |
| CTCC-DA (proposed) | 1 | 99.88 ± 0.02 | 122 | 0.0 |
| CTCC-DA (proposed) | 2 | 99.51 ± 0.06 | 169 | 0.0 |

## E5. Range noise and echo drop-out (no interferer, pole at 1.5 m)

| Method | σ = 1 mm | 3 mm | 8 mm | 12 mm | 20 mm | drop-out 30 % (σ 3 mm) |
|---|---|---|---|---|---|---|
| Sequential | 100.0 ± 0.0 | 100.0 ± 0.0 | 100.0 ± 0.0 | 100.0 ± 0.0 | 100.0 ± 0.0 | 69.9 ± 0.6 |
| Sequential + median-3 | 99.7 ± 0.0 | 99.7 ± 0.0 | 99.7 ± 0.0 | 99.7 ± 0.0 | 99.7 ± 0.0 | 77.9 ± 0.8 |
| Base paper adapted (chaotic only) | 100.0 ± 0.0 | 100.0 ± 0.0 | 100.0 ± 0.0 | 100.0 ± 0.0 | 100.0 ± 0.0 | 69.9 ± 0.6 |
| Random trigger [Singh 2020] | 100.0 ± 0.0 | 100.0 ± 0.0 | 100.0 ± 0.0 | 100.0 ± 0.0 | 100.0 ± 0.0 | 69.9 ± 0.6 |
| EERUF [Borenstein 1995] | 99.8 ± 0.0 | 99.8 ± 0.0 | 99.8 ± 0.0 | 99.8 ± 0.0 | 99.8 ± 0.0 | 48.9 ± 0.9 |
| 3-of-5 persistence | 99.7 ± 0.0 | 99.7 ± 0.0 | 99.7 ± 0.0 | 99.7 ± 0.0 | 99.7 ± 0.0 | 63.4 ± 1.0 |
| CTCC v1 (previous) | 100.0 ± 0.0 | 100.0 ± 0.0 | 99.9 ± 0.0 | 99.8 ± 0.1 | 99.1 ± 0.3 | 94.3 ± 0.7 |
| CTCC-DA (proposed) | 100.0 ± 0.0 | 100.0 ± 0.0 | 99.9 ± 0.0 | 99.8 ± 0.1 | 99.1 ± 0.3 | 94.3 ± 0.7 |

Availability [%]. With the 2 cm consistency tolerance CTCC and CTCC-DA lose about 1 % of frames at σ = 20 mm (slower confirmation); `ec_m` is a run-time parameter and E8 shows the trade-off.

## E6. Approaching target from 2.4 m (constant speed, and braking at 0.6 m/s² to a quarter of the speed)

TTC error is RMS relative error between 2.0 and 0.5 m while the track is within 10 cm of truth. STOP lateness = time the zone reaches STOP minus the ideal time (true TTC < 1 s or d < 0.3 m); negative = earlier. 99 means STOP was never reached.

| Method | Profile | v [m/s] | K | RMS TTC error [%] | STOP lateness [ms] | Availability [%] |
|---|---|---|---|---|---|---|
| Sequential | constant | 0.3 | 0 | 11.2 ± 0.1 | -1000 | 100.0 ± 0.0 |
| Sequential | constant | 0.3 | 1 | 86.0 ± 11.6 | -1000 | 87.9 ± 2.4 |
| Sequential | constant | 0.5 | 0 | 23.7 ± 0.1 | 0 | 100.0 ± 0.0 |
| Sequential | constant | 0.5 | 1 | 97.8 ± 19.9 | -720 | 86.2 ± 3.5 |
| Sequential | constant | 1.0 | 0 | 57.8 ± 0.2 | 360 | 100.0 ± 0.0 |
| Sequential | constant | 1.0 | 1 | 142.2 ± 43.1 | 360 (4 % never) | 86.3 ± 3.8 |
| Sequential | constant | 1.5 | 0 | 149.0 ± 0.5 | 360 | 100.0 ± 0.0 |
| Sequential | constant | 1.5 | 1 | 183.3 ± 32.9 | 360 (6 % never) | 89.5 ± 4.3 |
| Sequential | braking | 0.3 | 0 | 3.8 ± 0.1 | 0 | 100.0 ± 0.0 |
| Sequential | braking | 0.3 | 1 | 74.0 ± 4.4 | -25200 | 87.4 ± 1.4 |
| Sequential | braking | 0.5 | 0 | 2.5 ± 0.1 | 0 | 100.0 ± 0.0 |
| Sequential | braking | 0.5 | 1 | 64.7 ± 6.6 | -12960 | 88.3 ± 1.6 |
| Sequential | braking | 1.0 | 0 | 18.5 ± 0.1 | -1000 | 100.0 ± 0.0 |
| Sequential | braking | 1.0 | 1 | 69.4 ± 13.5 | -1000 | 91.7 ± 1.4 |
| Sequential | braking | 1.5 | 0 | 91.9 ± 0.3 | -1080 | 100.0 ± 0.0 |
| Sequential | braking | 1.5 | 1 | 120.4 ± 19.0 | -1080 | 92.0 ± 2.2 |
| Sequential + median-3 | constant | 0.3 | 0 | 26.1 ± 37.5 | -1000 | 0.7 ± 0.5 |
| Sequential + median-3 | constant | 0.3 | 1 | 39.9 ± 19.3 | -1000 | 18.7 ± 3.4 |
| Sequential + median-3 | constant | 0.5 | 0 | n/a | 0 (60 % never) | 0.0 ± 0.0 |
| Sequential + median-3 | constant | 0.5 | 1 | 60.8 ± 23.5 | 0 (40 % never) | 17.8 ± 3.8 |
| Sequential + median-3 | constant | 1.0 | 0 | n/a | never (100 % never) | 0.0 ± 0.0 |
| Sequential + median-3 | constant | 1.0 | 1 | 119.0 ± 57.8 | 360 (86 % never) | 13.0 ± 4.1 |
| Sequential + median-3 | constant | 1.5 | 0 | n/a | never (100 % never) | 0.0 ± 0.0 |
| Sequential + median-3 | constant | 1.5 | 1 | 90.8 ± 20.7 | 360 (90 % never) | 6.0 ± 3.4 |
| Sequential + median-3 | braking | 0.3 | 0 | 4.9 ± 0.1 | 360 | 97.5 ± 0.0 |
| Sequential + median-3 | braking | 0.3 | 1 | 29.6 ± 5.6 | 360 | 93.1 ± 1.8 |
| Sequential + median-3 | braking | 0.5 | 0 | 7.1 ± 0.1 | 0 (90 % never) | 95.7 ± 0.0 |
| Sequential + median-3 | braking | 0.5 | 1 | 27.9 ± 4.9 | 0 (50 % never) | 92.0 ± 1.9 |
| Sequential + median-3 | braking | 1.0 | 0 | 8.5 ± 0.1 | -1000 | 77.1 ± 0.7 |
| Sequential + median-3 | braking | 1.0 | 1 | 36.9 ± 8.9 | -1000 | 78.8 ± 1.9 |
| Sequential + median-3 | braking | 1.5 | 0 | n/a | -360 | 0.0 ± 0.0 |
| Sequential + median-3 | braking | 1.5 | 1 | 69.0 ± 15.8 | -360 | 9.6 ± 2.9 |
| Base paper adapted (chaotic only) | constant | 0.3 | 0 | 2.5 ± 0.1 | -495 | 100.0 ± 0.0 |
| Base paper adapted (chaotic only) | constant | 0.3 | 1 | 100.5 ± 8.0 | -6190 | 88.1 ± 1.2 |
| Base paper adapted (chaotic only) | constant | 0.5 | 0 | 6.5 ± 0.1 | -172 | 100.0 ± 0.0 |
| Base paper adapted (chaotic only) | constant | 0.5 | 1 | 120.1 ± 14.0 | -3139 | 88.5 ± 1.4 |
| Base paper adapted (chaotic only) | constant | 1.0 | 0 | 22.3 ± 0.1 | 0 | 100.0 ± 0.0 |
| Base paper adapted (chaotic only) | constant | 1.0 | 1 | 102.3 ± 34.9 | -410 | 89.4 ± 3.0 |
| Base paper adapted (chaotic only) | constant | 1.5 | 0 | 47.7 ± 0.2 | 168 | 100.0 ± 0.0 |
| Base paper adapted (chaotic only) | constant | 1.5 | 1 | 142.7 ± 46.3 | 156 | 88.4 ± 3.1 |
| Base paper adapted (chaotic only) | braking | 0.3 | 0 | 8.4 ± 0.2 | 0 | 100.0 ± 0.0 |
| Base paper adapted (chaotic only) | braking | 0.3 | 1 | 78.7 ± 2.6 | -26733 | 87.8 ± 0.9 |
| Base paper adapted (chaotic only) | braking | 0.5 | 0 | 5.1 ± 0.1 | 0 | 100.0 ± 0.0 |
| Base paper adapted (chaotic only) | braking | 0.5 | 1 | 73.0 ± 2.8 | -14858 | 89.0 ± 0.9 |
| Base paper adapted (chaotic only) | braking | 1.0 | 0 | 14.8 ± 0.1 | -327 | 100.0 ± 0.0 |
| Base paper adapted (chaotic only) | braking | 1.0 | 1 | 79.6 ± 7.3 | -5612 | 91.5 ± 1.1 |
| Base paper adapted (chaotic only) | braking | 1.5 | 0 | 34.5 ± 0.1 | -740 | 100.0 ± 0.0 |
| Base paper adapted (chaotic only) | braking | 1.5 | 1 | 89.1 ± 24.3 | -1898 | 92.2 ± 2.0 |
| Random trigger [Singh 2020] | constant | 0.3 | 0 | 2.5 ± 0.1 | -496 | 100.0 ± 0.0 |
| Random trigger [Singh 2020] | constant | 0.3 | 1 | 99.4 ± 8.3 | -6273 | 88.2 ± 1.1 |
| Random trigger [Singh 2020] | constant | 0.5 | 0 | 6.5 ± 0.1 | -171 | 100.0 ± 0.0 |
| Random trigger [Singh 2020] | constant | 0.5 | 1 | 139.7 ± 19.0 | -3296 | 87.4 ± 2.0 |
| Random trigger [Singh 2020] | constant | 1.0 | 0 | 22.3 ± 0.1 | 0 | 100.0 ± 0.0 |
| Random trigger [Singh 2020] | constant | 1.0 | 1 | 108.2 ± 27.7 | -748 | 88.4 ± 2.4 |
| Random trigger [Singh 2020] | constant | 1.5 | 0 | 47.7 ± 0.2 | 166 | 100.0 ± 0.0 |
| Random trigger [Singh 2020] | constant | 1.5 | 1 | 115.1 ± 27.2 | 160 | 89.3 ± 2.9 |
| Random trigger [Singh 2020] | braking | 0.3 | 0 | 8.5 ± 0.2 | 0 | 100.0 ± 0.0 |
| Random trigger [Singh 2020] | braking | 0.3 | 1 | 79.9 ± 2.0 | -27056 | 87.8 ± 0.8 |
| Random trigger [Singh 2020] | braking | 0.5 | 0 | 5.1 ± 0.1 | 0 | 100.0 ± 0.0 |
| Random trigger [Singh 2020] | braking | 0.5 | 1 | 73.0 ± 3.0 | -15188 | 89.1 ± 0.8 |
| Random trigger [Singh 2020] | braking | 1.0 | 0 | 14.8 ± 0.1 | -328 | 100.0 ± 0.0 |
| Random trigger [Singh 2020] | braking | 1.0 | 1 | 83.0 ± 8.7 | -5121 | 90.8 ± 1.3 |
| Random trigger [Singh 2020] | braking | 1.5 | 0 | 34.5 ± 0.1 | -819 | 100.0 ± 0.0 |
| Random trigger [Singh 2020] | braking | 1.5 | 1 | 88.6 ± 23.4 | -1484 | 92.0 ± 2.0 |
| EERUF [Borenstein 1995] | constant | 0.3 | 0 | 3.1 ± 0.1 | -480 | 97.7 ± 0.0 |
| EERUF [Borenstein 1995] | constant | 0.3 | 1 | 97.8 ± 5.9 | -480 | 78.1 ± 1.6 |
| EERUF [Borenstein 1995] | constant | 0.5 | 0 | 9.6 ± 0.1 | -330 | 96.2 ± 0.0 |
| EERUF [Borenstein 1995] | constant | 0.5 | 1 | 83.2 ± 9.7 | -330 | 77.2 ± 3.6 |
| EERUF [Borenstein 1995] | constant | 1.0 | 0 | 39.0 ± 0.3 | 0 | 92.9 ± 0.0 |
| EERUF [Borenstein 1995] | constant | 1.0 | 1 | 99.9 ± 17.2 | 180 | 76.3 ± 3.9 |
| EERUF [Borenstein 1995] | constant | 1.5 | 0 | 106.4 ± 0.6 | 330 | 88.9 ± 0.0 |
| EERUF [Borenstein 1995] | constant | 1.5 | 1 | 131.9 ± 8.8 | 330 (8 % never) | 70.2 ± 5.0 |
| EERUF [Borenstein 1995] | braking | 0.3 | 0 | 8.6 ± 0.2 | 0 | 99.4 ± 0.0 |
| EERUF [Borenstein 1995] | braking | 0.3 | 1 | 67.5 ± 2.1 | -3120 | 79.7 ± 1.2 |
| EERUF [Borenstein 1995] | braking | 0.5 | 0 | 5.2 ± 0.1 | 0 | 99.0 ± 0.0 |
| EERUF [Borenstein 1995] | braking | 0.5 | 1 | 58.5 ± 3.6 | -150 | 80.5 ± 1.5 |
| EERUF [Borenstein 1995] | braking | 1.0 | 0 | 18.4 ± 0.1 | -330 | 97.6 ± 0.0 |
| EERUF [Borenstein 1995] | braking | 1.0 | 1 | 81.5 ± 8.3 | -330 | 82.7 ± 2.0 |
| EERUF [Borenstein 1995] | braking | 1.5 | 0 | 71.7 ± 0.4 | -660 | 94.4 ± 0.0 |
| EERUF [Borenstein 1995] | braking | 1.5 | 1 | 90.3 ± 7.2 | -660 | 83.3 ± 3.2 |
| 3-of-5 persistence | constant | 0.3 | 0 | 3.3 ± 0.1 | -495 | 95.5 ± 0.0 |
| 3-of-5 persistence | constant | 0.3 | 1 | 100.7 ± 8.4 | -6092 | 83.9 ± 1.2 |
| 3-of-5 persistence | constant | 0.5 | 0 | 15.8 ± 0.2 | -172 | 92.5 ± 0.0 |
| 3-of-5 persistence | constant | 0.5 | 1 | 117.3 ± 16.1 | -2478 | 81.4 ± 1.3 |
| 3-of-5 persistence | constant | 1.0 | 0 | 87.0 ± 0.9 | 0 | 84.9 ± 0.1 |
| 3-of-5 persistence | constant | 1.0 | 1 | 120.0 ± 20.5 | 0 | 75.6 ± 2.6 |
| 3-of-5 persistence | constant | 1.5 | 0 | 113.5 ± 0.6 | 326 | 77.8 ± 0.0 |
| 3-of-5 persistence | constant | 1.5 | 1 | 152.6 ± 39.3 | 324 | 67.8 ± 2.8 |
| 3-of-5 persistence | braking | 0.3 | 0 | 8.4 ± 0.2 | 0 | 98.8 ± 0.0 |
| 3-of-5 persistence | braking | 0.3 | 1 | 78.7 ± 2.6 | -26403 | 86.6 ± 1.0 |
| 3-of-5 persistence | braking | 0.5 | 0 | 5.1 ± 0.1 | 0 | 98.0 ± 0.0 |
| 3-of-5 persistence | braking | 0.5 | 1 | 73.0 ± 2.8 | -14770 | 87.1 ± 1.0 |
| 3-of-5 persistence | braking | 1.0 | 0 | 40.9 ± 0.6 | -327 | 95.1 ± 0.0 |
| 3-of-5 persistence | braking | 1.0 | 1 | 83.5 ± 6.1 | -5032 | 87.2 ± 1.0 |
| 3-of-5 persistence | braking | 1.5 | 0 | 76.7 ± 0.4 | -507 | 88.9 ± 0.0 |
| 3-of-5 persistence | braking | 1.5 | 1 | 107.7 ± 19.5 | -660 | 81.6 ± 2.0 |
| CTCC v1 (previous) | constant | 0.3 | 0 | 1.2 ± 0.1 | -540 | 100.0 ± 0.1 |
| CTCC v1 (previous) | constant | 0.3 | 1 | 2.4 ± 0.5 | -501 | 97.5 ± 1.1 |
| CTCC v1 (previous) | constant | 0.5 | 0 | 1.3 ± 0.1 | -168 | 99.9 ± 0.2 |
| CTCC v1 (previous) | constant | 0.5 | 1 | 2.9 ± 0.3 | -172 | 95.4 ± 1.5 |
| CTCC v1 (previous) | constant | 1.0 | 0 | 1.1 ± 0.1 | 0 | 100.0 ± 0.0 |
| CTCC v1 (previous) | constant | 1.0 | 1 | 1.8 ± 0.3 | 0 | 93.2 ± 3.5 |
| CTCC v1 (previous) | constant | 1.5 | 0 | 1.1 ± 0.2 | 0 | 100.0 ± 0.0 |
| CTCC v1 (previous) | constant | 1.5 | 1 | 2.0 ± 0.3 | 0 | 89.6 ± 4.3 |
| CTCC v1 (previous) | braking | 0.3 | 0 | 4.8 ± 0.2 | 0 | 99.9 ± 0.1 |
| CTCC v1 (previous) | braking | 0.3 | 1 | 6.4 ± 1.1 | 0 | 98.9 ± 0.4 |
| CTCC v1 (previous) | braking | 0.5 | 0 | 3.1 ± 0.2 | 0 | 99.0 ± 0.0 |
| CTCC v1 (previous) | braking | 0.5 | 1 | 5.3 ± 1.5 | 0 | 97.0 ± 0.6 |
| CTCC v1 (previous) | braking | 1.0 | 0 | 9.2 ± 0.5 | -323 | 97.5 ± 0.1 |
| CTCC v1 (previous) | braking | 1.0 | 1 | 10.9 ± 1.0 | -281 | 93.7 ± 1.1 |
| CTCC v1 (previous) | braking | 1.5 | 0 | 18.0 ± 0.3 | -610 | 94.0 ± 0.3 |
| CTCC v1 (previous) | braking | 1.5 | 1 | 18.6 ± 0.6 | -611 | 88.4 ± 2.2 |
| CTCC-DA (proposed) | constant | 0.3 | 0 | 1.2 ± 0.1 | -540 | 100.0 ± 0.1 |
| CTCC-DA (proposed) | constant | 0.3 | 1 | 2.3 ± 0.5 | -521 | 97.9 ± 0.8 |
| CTCC-DA (proposed) | constant | 0.5 | 0 | 1.3 ± 0.1 | -168 | 99.9 ± 0.2 |
| CTCC-DA (proposed) | constant | 0.5 | 1 | 2.8 ± 0.3 | -172 | 95.7 ± 1.3 |
| CTCC-DA (proposed) | constant | 1.0 | 0 | 1.1 ± 0.1 | 0 | 100.0 ± 0.0 |
| CTCC-DA (proposed) | constant | 1.0 | 1 | 1.8 ± 0.3 | 0 | 94.0 ± 2.7 |
| CTCC-DA (proposed) | constant | 1.5 | 0 | 1.1 ± 0.2 | 0 | 100.0 ± 0.0 |
| CTCC-DA (proposed) | constant | 1.5 | 1 | 2.0 ± 0.3 | 0 | 90.1 ± 3.9 |
| CTCC-DA (proposed) | braking | 0.3 | 0 | 4.8 ± 0.2 | 0 | 99.9 ± 0.1 |
| CTCC-DA (proposed) | braking | 0.3 | 1 | 5.0 ± 0.2 | 0 | 99.1 ± 0.2 |
| CTCC-DA (proposed) | braking | 0.5 | 0 | 3.1 ± 0.2 | 0 | 99.0 ± 0.0 |
| CTCC-DA (proposed) | braking | 0.5 | 1 | 4.0 ± 1.1 | 0 | 97.5 ± 0.4 |
| CTCC-DA (proposed) | braking | 1.0 | 0 | 9.2 ± 0.5 | -323 | 97.5 ± 0.1 |
| CTCC-DA (proposed) | braking | 1.0 | 1 | 10.7 ± 0.9 | -283 | 94.0 ± 0.9 |
| CTCC-DA (proposed) | braking | 1.5 | 0 | 18.0 ± 0.3 | -610 | 94.0 ± 0.3 |
| CTCC-DA (proposed) | braking | 1.5 | 1 | 19.0 ± 0.5 | -611 | 88.9 ± 1.8 |
| CTCC-DA, Kalman tracker | constant | 0.3 | 0 | 5.5 ± 0.2 | -557 | 100.0 ± 0.1 |
| CTCC-DA, Kalman tracker | constant | 0.3 | 1 | 6.0 ± 0.4 | -547 | 97.8 ± 0.8 |
| CTCC-DA, Kalman tracker | constant | 0.5 | 0 | 3.3 ± 0.2 | -169 | 99.9 ± 0.2 |
| CTCC-DA, Kalman tracker | constant | 0.5 | 1 | 4.1 ± 0.4 | -170 | 95.5 ± 1.3 |
| CTCC-DA, Kalman tracker | constant | 1.0 | 0 | 1.7 ± 0.1 | 0 | 100.0 ± 0.0 |
| CTCC-DA, Kalman tracker | constant | 1.0 | 1 | 2.1 ± 0.2 | 0 | 94.0 ± 2.7 |
| CTCC-DA, Kalman tracker | constant | 1.5 | 0 | 1.1 ± 0.1 | 0 | 100.0 ± 0.0 |
| CTCC-DA, Kalman tracker | constant | 1.5 | 1 | 2.2 ± 0.3 | 0 | 90.1 ± 3.9 |
| CTCC-DA, Kalman tracker | braking | 0.3 | 0 | 29.8 ± 1.0 | 0 | 100.0 ± 0.0 |
| CTCC-DA, Kalman tracker | braking | 0.3 | 1 | 30.2 ± 1.0 | 0 | 99.3 ± 0.2 |
| CTCC-DA, Kalman tracker | braking | 0.5 | 0 | 14.0 ± 0.5 | 0 | 100.0 ± 0.0 |
| CTCC-DA, Kalman tracker | braking | 0.5 | 1 | 14.9 ± 0.8 | 0 | 98.5 ± 0.4 |
| CTCC-DA, Kalman tracker | braking | 1.0 | 0 | 8.2 ± 0.2 | -329 | 100.0 ± 0.1 |
| CTCC-DA, Kalman tracker | braking | 1.0 | 1 | 9.3 ± 0.7 | -328 | 96.8 ± 0.9 |
| CTCC-DA, Kalman tracker | braking | 1.5 | 0 | 9.2 ± 0.1 | -491 | 100.0 ± 0.0 |
| CTCC-DA, Kalman tracker | braking | 1.5 | 1 | 9.7 ± 0.2 | -491 | 93.5 ± 2.1 |

## E7. Ablation of CTCC-DA (one component removed or replaced at a time)

| Variant | K | Ghost [%] | Availability [%] | Wrong distance [%] | Sensor triggers per 2,000 frames, empty zone |
|---|---|---|---|---|---|
| full CTCC-DA | 1 | 0.00 ± 0.00 | 99.96 ± 0.01 | 0.00 ± 0.00 | 2003 |
| full CTCC-DA | 2 | 0.00 ± 0.00 | 99.78 ± 0.10 | 0.00 ± 0.00 | 2017 |
| full CTCC-DA | 3 | 0.00 ± 0.00 | 99.35 ± 0.22 | 0.00 ± 0.00 | 2083 |
| - detect-and-avoid | 1 | 0.00 ± 0.01 | 99.48 ± 0.31 | 0.00 ± 0.00 | 2695 |
| - detect-and-avoid | 2 | 0.05 ± 0.03 | 96.96 ± 0.74 | 0.01 ± 0.01 | 3321 |
| - detect-and-avoid | 3 | 0.19 ± 0.07 | 91.11 ± 1.35 | 0.02 ± 0.01 | 3882 |
| + equalised offsets | 1 | 0.00 ± 0.00 | 99.94 ± 0.03 | 0.00 ± 0.00 | 2003 |
| + equalised offsets | 2 | 0.00 ± 0.00 | 99.66 ± 0.16 | 0.00 ± 0.00 | 2020 |
| + equalised offsets | 3 | 0.00 ± 0.00 | 99.15 ± 0.27 | 0.00 ± 0.00 | 2110 |
| chaos -> uniform PRNG | 1 | 0.00 ± 0.00 | 99.93 ± 0.03 | 0.00 ± 0.00 | 2003 |
| chaos -> uniform PRNG | 2 | 0.00 ± 0.00 | 99.73 ± 0.13 | 0.00 ± 0.00 | 2023 |
| chaos -> uniform PRNG | 3 | 0.00 ± 0.00 | 99.06 ± 0.27 | 0.00 ± 0.00 | 2086 |
| - jitter (fixed offset) | 1 | 0.00 ± 0.00 | 99.73 ± 0.30 | 0.00 ± 0.00 | 2004 |
| - jitter (fixed offset) | 2 | 0.11 ± 0.15 | 94.20 ± 4.32 | 1.77 ± 1.71 | 2040 |
| - jitter (fixed offset) | 3 | 1.46 ± 1.27 | 88.75 ± 3.57 | 3.63 ± 1.85 | 2163 |
| - consistency test (raw) | 1 | 0.12 ± 0.02 | 99.37 ± 0.13 | 0.63 ± 0.13 | 2001 |
| - consistency test (raw) | 2 | 0.68 ± 0.16 | 97.83 ± 0.36 | 2.17 ± 0.36 | 2007 |
| - consistency test (raw) | 3 | 4.21 ± 1.14 | 95.84 ± 0.54 | 4.16 ± 0.54 | 2034 |
| alpha-beta -> Kalman | 1 | 0.00 ± 0.00 | 99.94 ± 0.02 | 0.00 ± 0.00 | 2003 |
| alpha-beta -> Kalman | 2 | 0.00 ± 0.00 | 99.72 ± 0.10 | 0.00 ± 0.01 | 2017 |
| alpha-beta -> Kalman | 3 | 0.00 ± 0.00 | 99.25 ± 0.23 | 0.00 ± 0.00 | 2083 |
| - boost | 1 | 0.00 ± 0.00 | 99.76 ± 0.06 | 0.00 ± 0.00 | 2000 |
| - boost | 2 | 0.00 ± 0.01 | 99.19 ± 0.26 | 0.00 ± 0.00 | 2000 |
| - boost | 3 | 0.04 ± 0.03 | 97.55 ± 0.79 | 0.01 ± 0.01 | 2000 |
| CTCC v1 | 1 | 0.00 ± 0.01 | 99.48 ± 0.31 | 0.00 ± 0.00 | 2695 |
| CTCC v1 | 2 | 0.05 ± 0.03 | 96.96 ± 0.74 | 0.01 ± 0.01 | 3321 |
| CTCC v1 | 3 | 0.19 ± 0.07 | 91.11 ± 1.35 | 0.02 ± 0.01 | 3882 |

## E8. Threshold trade-off (2 interferers, σ = 8 mm)

Each method's own tolerance is swept (CTCC: e_c; EERUF: agreement tolerance; M-of-N: cluster tolerance). Miss = 1 − availability for a pole at 1.5 m.

| Method | Value [m] | Ghost [%] | Miss [%] |
|---|---|---|---|
| EERUF [Borenstein 1995] | 0.005 | 4.67 ± 1.19 | 41.41 ± 1.59 |
| EERUF [Borenstein 1995] | 0.01 | 5.11 ± 1.43 | 41.42 ± 1.75 |
| EERUF [Borenstein 1995] | 0.02 | 4.30 ± 1.06 | 40.22 ± 1.40 |
| EERUF [Borenstein 1995] | 0.04 | 6.36 ± 1.57 | 40.89 ± 1.53 |
| EERUF [Borenstein 1995] | 0.08 | 4.86 ± 1.12 | 40.11 ± 1.45 |
| EERUF [Borenstein 1995] | 0.16 | 5.73 ± 1.29 | 39.92 ± 1.98 |
| 3-of-5 persistence | 0.005 | 14.81 ± 1.69 | 25.32 ± 0.95 |
| 3-of-5 persistence | 0.01 | 15.62 ± 1.78 | 25.50 ± 1.03 |
| 3-of-5 persistence | 0.02 | 14.83 ± 1.43 | 24.69 ± 0.84 |
| 3-of-5 persistence | 0.04 | 14.99 ± 1.54 | 25.51 ± 0.93 |
| 3-of-5 persistence | 0.08 | 15.64 ± 1.88 | 25.26 ± 0.92 |
| 3-of-5 persistence | 0.16 | 17.97 ± 2.00 | 25.41 ± 0.90 |
| CTCC v1 (previous) | 0.005 | 0.02 ± 0.02 | 8.28 ± 2.02 |
| CTCC v1 (previous) | 0.01 | 0.03 ± 0.02 | 5.91 ± 1.39 |
| CTCC v1 (previous) | 0.02 | 0.09 ± 0.06 | 4.60 ± 1.08 |
| CTCC v1 (previous) | 0.04 | 0.09 ± 0.06 | 3.49 ± 1.03 |
| CTCC v1 (previous) | 0.08 | 0.21 ± 0.08 | 3.45 ± 1.05 |
| CTCC v1 (previous) | 0.16 | 0.30 ± 0.11 | 3.78 ± 0.95 |
| CTCC-DA (proposed) | 0.005 | 0.00 ± 0.00 | 0.77 ± 0.24 |
| CTCC-DA (proposed) | 0.01 | 0.00 ± 0.00 | 0.50 ± 0.15 |
| CTCC-DA (proposed) | 0.02 | 0.00 ± 0.00 | 0.34 ± 0.10 |
| CTCC-DA (proposed) | 0.04 | 0.00 ± 0.00 | 0.21 ± 0.07 |
| CTCC-DA (proposed) | 0.08 | 0.00 ± 0.00 | 0.26 ± 0.06 |
| CTCC-DA (proposed) | 0.16 | 0.01 ± 0.01 | 0.28 ± 0.09 |

## E9. Trigger-offset generators (200,000 draws)

| Generator | KS distance from uniform | Lag-1 autocorrelation |
|---|---|---|
| logistic | 0.119 | -0.134 |
| equalised | 0.057 | -0.169 |
| uniform_prng | 0.002 | -0.001 |
| alternate | 0.450 | -1.000 |

## E10. Interferer distance (one periodic interferer, pole at 1.5 m)

| Method | 0.3 m | 0.6 m | 1.0 m | 2.0 m | 3.0 m | 4.0 m |
|---|---|---|---|---|---|---|
| Sequential | 86.5 ± 0.7 | 87.3 ± 0.6 | 87.4 ± 0.7 | 86.7 ± 0.7 | 86.3 ± 0.9 | 85.9 ± 0.7 |
| Sequential + median-3 | 95.2 ± 1.5 | 97.5 ± 1.2 | 98.1 ± 1.0 | 94.1 ± 1.8 | 96.7 ± 1.7 | 95.8 ± 1.7 |
| Base paper adapted (chaotic only) | 86.2 ± 0.8 | 87.3 ± 0.7 | 87.8 ± 0.9 | 86.5 ± 0.7 | 85.8 ± 0.8 | 86.2 ± 0.7 |
| Random trigger [Singh 2020] | 86.3 ± 0.8 | 87.4 ± 0.7 | 87.6 ± 0.9 | 86.5 ± 0.7 | 86.0 ± 0.8 | 85.8 ± 0.8 |
| EERUF [Borenstein 1995] | 76.9 ± 1.4 | 77.7 ± 1.3 | 79.2 ± 1.7 | 77.4 ± 1.3 | 76.4 ± 1.4 | 76.0 ± 1.1 |
| 3-of-5 persistence | 86.1 ± 0.8 | 87.1 ± 0.7 | 87.6 ± 0.9 | 86.4 ± 0.7 | 85.7 ± 0.8 | 86.1 ± 0.7 |
| CTCC v1 (previous) | 99.0 ± 0.5 | 98.9 ± 0.4 | 99.3 ± 0.3 | 99.3 ± 0.4 | 99.5 ± 0.3 | 99.9 ± 0.1 |
| CTCC-DA (proposed) | 99.9 ± 0.0 | 99.9 ± 0.0 | 99.9 ± 0.0 | 99.9 ± 0.0 | 99.9 ± 0.0 | 100.0 ± 0.0 |

Availability [%]. A pulse from an interferer closer than the target arrives first and masks the echo.

## E11. Two cars that both run the firmware (symmetric coexistence)

Each car has one empty zone that hears the other car's trigger pulse; clocks drift apart by 800 ppm; 3,000 slots per run.

| Variant | Distance [m] | Ghost slots [%] | Triggers with the other car's pulse in range [%] | IDA lock held [%] | Offsets held by the yield rule [%] |
|---|---|---|---|---|---|
| CTCC v1 | 0.5 | 0.15 ± 0.05 | 6.43 ± 1.12 | 0.0 | 0.00 |
| CTCC v1 | 1.0 | 0.17 ± 0.05 | 6.49 ± 1.18 | 0.0 | 0.00 |
| CTCC v1 | 2.0 | 0.11 ± 0.06 | 4.21 ± 1.26 | 0.0 | 0.00 |
| CTCC-DA p=1 | 0.5 | 0.15 ± 0.05 | 6.42 ± 1.12 | 0.1 | 0.00 |
| CTCC-DA p=1 | 1.0 | 0.17 ± 0.05 | 6.49 ± 1.18 | 0.0 | 0.00 |
| CTCC-DA p=1 | 2.0 | 0.12 ± 0.06 | 4.22 ± 1.26 | 0.3 | 0.00 |
| CTCC-DA p=0.5 | 0.5 | 0.15 ± 0.05 | 6.42 ± 1.12 | 0.1 | 0.00 |
| CTCC-DA p=0.5 | 1.0 | 0.17 ± 0.05 | 6.49 ± 1.18 | 0.0 | 0.00 |
| CTCC-DA p=0.5 | 2.0 | 0.12 ± 0.06 | 4.21 ± 1.26 | 0.2 | 0.01 |
| CTCC-DA p=0.25 | 0.5 | 0.15 ± 0.05 | 6.43 ± 1.12 | 0.1 | 0.00 |
| CTCC-DA p=0.25 | 1.0 | 0.17 ± 0.05 | 6.49 ± 1.18 | 0.0 | 0.00 |
| CTCC-DA p=0.25 | 2.0 | 0.12 ± 0.06 | 4.21 ± 1.26 | 0.2 | 0.01 |

Two chaotic-trigger cars leave no periodic pattern to learn, so IDA seldom locks and the yield rule seldom fires: CTCC-DA and CTCC v1 give the same ghost rate here, with or without the rule (**SIMULATED**). The rule only matters once a lock exists, which is why it is off by default (`yield_p = 1`).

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

