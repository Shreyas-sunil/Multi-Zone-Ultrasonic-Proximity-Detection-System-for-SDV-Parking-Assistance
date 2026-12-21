# ParkAssist_F407: multi-zone ultrasonic park assist with CTCC-DA

Firmware for the AESD PBL project *Multi-Zone Ultrasonic Proximity Detection System for SDV Parking Assistance*.
It runs on the **STM32F407G-DISC1** (STM32F407VGT6) with six HC-SR04 zone sensors, two HC-SR04 interferers,
a DS18B20, an SSD1306 OLED, a buzzer and two SN65HVD230 CAN transceivers (CAN1 to CAN2).

The project is self-contained. The STM32F4 HAL, CMSIS and FreeRTOS sources are all in the folder, so it builds
with no downloads or CubeMX code generation.

| Component | Version | Licence |
|---|---|---|
| STM32F4xx HAL driver | v1.8.6 | BSD-3-Clause (`Drivers/STM32F4xx_HAL_Driver/LICENSE.md`) |
| CMSIS device F4 | v2.6.12 | Apache-2.0 |
| CMSIS core | 6.4.0 | Apache-2.0 |
| FreeRTOS kernel | V11.2.0 | MIT |

---

## What's novel

Everything below runs on stock HC-SR04 modules and the STM32F407, with no extra hardware.

1. **CTCC-DA, interference detect-and-avoid (the main contribution, `App/Src/ida.c`).** An HC-SR04 keeps
   listening for about 38 ms after a trigger, well past the 14.6 ms a 2.5 m echo needs. The firmware reads this
   idle tail to **learn the period and phase of neighbouring sensors**, then **moves its own chaotic trigger so
   their pulses miss the range window**, and **erases** any reading it could not protect. Earlier work randomises
   or codes the pulses and filters afterwards; it never uses *when* the interference arrives.
2. **CTCC, chaotic trigger with a consistency test (`App/Src/ctcc.c`).** The base paper (Shin et al., IEEE TIM 2019)
   needs the received waveform. CTCC moves the chaos to the trigger instant and replaces correlation with a
   3-reading consistency test, a gate and an alpha-beta tracker with TTC, so it works on a trigger-only sensor.
3. **A like-for-like test bench.** Seven comparison methods (sequential, median-3, base paper, EERUF, 3-of-5, random
   trigger, CTCC v1) run in the same firmware, plus a PC model of the sensor driven by the firmware's own code
   (59 unit tests, 11 Monte Carlo experiments with 95 % CIs, SIMULATED), on-board `EXP`, `HIL` and `PERF` tools.

| 1 interferer, empty zone (SIMULATED, 50 runs) | Sequential | EERUF | CTCC v1 | **CTCC-DA** |
|---|---|---|---|---|
| ghost frames | 25.19 % | 1.74 % | 0.013 % | **0.000 %** |

| 4 interferers, pole at 1.5 m (SIMULATED) | Sequential | EERUF | CTCC v1 | **CTCC-DA** |
|---|---|---|---|---|
| correct track | 55.5 % | 34.6 % | 80.0 % | **97.1 %** |

**See it on the board:** the unit starts in CTCC-DA (green + orange LEDs, 5 beeps). Short presses of the blue
button step SEQ (blue) -> BASE (orange) -> CTCC (green) -> CTCC-DA (green + orange). Switch an interferer on
(`INTF 1 55`): SEQ and BASE show ghost warnings in empty zones, CTCC and CTCC-DA do not. In CTCC-DA the OLED
adds **DA** to a zone row once the firmware has locked onto an interferer there, and `IDA` prints the locks.

Honest limits: no bench data yet (see section 7.2), and against another car that also uses chaotic triggers
there is no periodic pattern to learn, so CTCC-DA gives no gain over CTCC v1 (E3, E11). The two-car yield rule is
implemented and tested, but in that case IDA rarely locks, so it seldom fires and is left off by default.

---

## 1. The methods

### 1.1 CTCC-DA (proposed, default mode 4)

**CTCC-DA = CTCC with Interference Detect-and-Avoid.** It adds one idea to CTCC v1 (section 1.2).
An HC-SR04 reports the *first* pulse it hears after its trigger and keeps listening until its own time-out
(about 38 ms), far past the 14.6 ms that a 2.5 m echo needs. The firmware uses that listening tail to watch
foreign sensors without harm:

| Step | What the code does | Where |
|---|---|---|
| Observe | Every reading records either an arrival (an echo the tracker does not explain) or a stretch of time that was heard clear | `ida_observe()` |
| Estimate | Pairwise period hypotheses P = (a_j - a_i)/n, scored as hits minus conflicts with the clear stretches (rejects sub-harmonics), then a least-squares fit. Up to 3 locks per zone, re-anchored on every hit, released after 6 misses | `ida_estimate()` |
| Avoid | The scheduler redraws the chaotic trigger offset (up to 3 times) so that no predicted foreign pulse lands in the 0.3 to 14.9 ms window. If no clean offset exists it keeps the random one, never a deterministic one | `ctcc_plan_slot()`, `sched.c` |
| Erase | A reading that matches a predicted foreign pulse within 300 us is not given to the tracker | `ida_explains()`, `svc_sense.c` |
| Track | CTCC v1 consistency test, gate, alpha-beta tracker and TTC | `ctcc_track_update()` |
| Yield (two cars) | On a detected conflict a car moves its trigger with probability `yield_p` and otherwise holds it, so two reacting cars cannot chase each other. Expected clearing time 1/(2p(1-p)s) frames, best at p = 1/2. Off by default (`yield_p = 1`) | `choose_offset()` in `ctcc.c` |

All of it is HAL-free (`App/Src/ida.c`, `App/Src/ctcc.c`), so the same code runs on the board and in the PC tests.
`SET ida_enable 0` turns detect-and-avoid off (CTCC-DA then behaves like CTCC v1).
Options kept for ablation but not the default: density-equalised offsets (`SET ofs_kind 1`), uniform offsets
(`ofs_kind 2`) and a Kalman tracker with a chi-square gate (`SET tracker 1`). In simulation they did not beat
the logistic offsets and the alpha-beta tracker (section 7).

### 1.2 CTCC v1 (mode 0)

**CTCC = Chaotic-Trigger, Consistency-Checked ranging**, in `App/Src/ctcc.c` / `App/Inc/ctcc.h`.

| Report step | What the code does | Where |
|---|---|---|
| Step 1: paired slots | 3 slots of 55 ms per frame; pairs RL+RR, RCL+FL, RCR+FR fire together | `ctcc_plan_slot()` |
| Distance-adaptive boost | A zone in CLOSE/STOP, or one holding an unconfirmed candidate, also fires in every other slot (6.1 Hz to 18.2 Hz) | `ctcc_plan_slot()`, boost mask from `svc_sense.c` |
| Step 2: chaotic trigger offset | `t = t_slot + J*x`, `x <- r*x*(1-x)`, J = 15 ms, r = 3.99. One sequence per sensor, seeded from the hardware RNG and reseeded every 1000 steps or if it collapses | `ctcc_chaos_next()` |
| Step 3: temperature | `d = c(T)*t/2`, `c = 331.3 + 0.606*T` (DS18B20 read every 5 s) | `svc_sense.c` |
| Step 4: consistency test | 3 readings: both speeds at most 2 m/s, and the third within 2 cm of the line through the first two. While tracked: 6 cm prediction gate, and 3 misses in a row drop the track | `consistent()`, `ctcc_track_update()` |
| Step 5: alpha-beta and TTC | alpha = 0.5, beta = 0.1, TTC = d/(-v) when v < -0.05 m/s | `ctcc_track_update()`, `ctcc_ttc()` |

### 1.3 Baselines from the literature (same firmware, same scheduler)

| Mode | Method | Rule |
|---|---|---|
| 1 | Sequential raw | one sensor per 60 ms slot, every reading used |
| 2 | Sequential + median-3 | as 1, median of the last 3 readings |
| 3 | Base paper adapted (Shin et al.) | paired slots and chaotic offsets, every reading used |
| 5 | EERUF (Borenstein and Koren 1995) | alternating offsets 0 / J; accept if two readings agree within tol + vmax*dt |
| 6 | 3-of-5 persistence | report when 3 of the last 5 readings agree within tol + vmax*dt |
| 7 | Random trigger (Singh 2020) | paired slots, uniform random offsets, every reading used |

### Checking the algorithm on a PC (no board needed)

```
make host-test                      # quick demo table (tools/host_test/sim_ctcc.c)
make -C tools/host_test test        # 59 unit tests, built with AddressSanitizer and UBSan
make -C tools/host_test results     # full Monte Carlo suite, tables and figures (section 7)
```

`make host-test` prints (SIMULATED, 4 runs, so slightly different from the 50-run tables):

```
method      rate Hz  ghost mean% ghost worst%    3-intf avail%
SEQ             2.8       25.181        50.00            64.89
SEQ-M           2.8       13.665        49.93            75.00
BASE            6.1       24.511        35.23            65.28
RAND            6.1       24.504        35.03            65.07
EERUF           6.1        1.896        17.50            43.81
MofN            6.1        3.305        18.57            65.14
CTCC            7.2        0.010         0.25            93.05
CTCC-DA         6.1        0.000         0.00            99.12
```

---

## 2. Blue button and on-board LEDs

| Action | Effect |
|---|---|
| **Short press** (under 1 s) on the blue button (PA0) | Next method: **sequential, then base paper, then CTCC v1, then CTCC-DA, then back to sequential**. Modes 2, 5, 6 and 7 are selected with `MODE n`. The change takes effect at the next frame, and all zone tracks restart. |
| **Long press** (1.5 s or more) | Reverse gear on/off (ACTIVE and STANDBY). In SAFE STATE it re-runs init and self-test. |

After a press, all four LEDs flash once. The buzzer then beeps **1x for sequential, 2x for base paper, 3x for CTCC v1 and 5x for CTCC-DA**.

All four LEDs are used: one per method, and the red one for warnings and faults.

| LED | Meaning |
|---|---|
| PD12 **green** | CTCC v1; **green + orange** = CTCC-DA |
| PD13 **orange** | Base paper (chaotic trigger timing only); **blue + orange** = EERUF, 3-of-5 or random trigger |
| PD15 **blue** | Sequential baseline (raw; also median-3 if selected with `MODE 2`, which the OLED shows as SEQ-M) |
| PD14 **red** | Warning and fault: blinks with the buzzer (FAR 2 Hz, NEAR 4 Hz, CLOSE 8 Hz), solid in STOP, a double blip each second when a sensor is faulty (DEGRADED), and a fast 10 Hz blink in SAFE STATE |

The method LED also shows the system state. It is **solid when ACTIVE** and gives a **short blink once a second** in
STANDBY or DEGRADED. During power-on init and self-test the four LEDs run in a circle.
All four LEDs on and frozen means a fatal error during peripheral init.
The OLED header line always shows the system state and the method (SEQ, SEQ-M, BASE, CTCC, CTCC-DA, EERUF, MofN, RAND).

None of these pins is used by a sensor, so the report's pin map is unchanged.

`auto_reverse = 1` (the default) starts ACTIVE right after the self-test, so on the bench only the short press is needed.
The firmware starts in CTCC-DA mode (green + orange). Press once for sequential (blue), again for base paper (orange), again for CTCC v1 (green) and again to return to CTCC-DA.

---

## 3. Toolchain, build and flash

### Option A: STM32CubeIDE (1.x or 2.x)

1. *File > Import > C/C++ > Existing Code as Makefile Project*, pick this folder, and choose the toolchain
   **MCU ARM GCC** (named *STM32Cube toolchain* in some versions).
2. *Project > Build Project*. CubeIDE runs `make` with its bundled arm-none-eabi-gcc. The output is `build/ParkAssist_F407.elf`.
3. To debug or flash: *Run > Debug Configurations > STM32 C/C++ Application > New*, C/C++ Application =
   `build/ParkAssist_F407.elf`, Debugger = ST-LINK (ST-LINK GDB server), **interface SWD**.

On CubeIDE 2.x or the *STM32 VS Code extension*, you can open the folder as a **CMake** project instead (`CMakeLists.txt`).

### Option B: command line

You need the GNU Arm Embedded toolchain (`arm-none-eabi-gcc`, tested with 13.2.1) and `make`.

```
make -j4          # -> build/ParkAssist_F407.elf / .hex / .bin, prints flash and RAM use
make flash        # st-flash (open-source stlink), or STM32_Programmer_CLI if st-flash is missing
```

CMake: `cmake -B build-cmake -G Ninja && cmake --build build-cmake`

Ready-made images are in `prebuilt/` (same build). You can also drag `build/ParkAssist_F407.bin` or `prebuilt/ParkAssist_F407.bin` onto the board's ST-LINK USB drive, or flash it with STM32CubeProgrammer.

Build result (gcc 13.2.1, -O2): **flash 72 KB, RAM 31.4 KB**. This is within requirement R10 (at most 128 KB flash and 32 KB RAM).
Flash sector 11 (0x080E0000) is reserved for the stored parameters.

### Option C: Keil MDK (µVision 5)

Open `MDK-ARM/ParkAssist_F407.uvprojx`. The layout and debug settings follow the RVCE AESD lab manual. It needs Arm Compiler 6 and the free MDK-Community licence (the image is about 70 KB, above the 32 KB limit of MDK-Lite). Steps and settings are in [`MDK-ARM/README.md`](MDK-ARM/README.md).

---

## 4. Wiring

| Signal | STM32 pin | Notes |
|---|---|---|
| Echo RL / RCL / RCR / RR | PB4 / PB5 / PB0 / PB1 (TIM3 CH1 to CH4) | Each through a **2.0 kΩ (series) / 3.3 kΩ (to GND) divider**. The echo is 5 V. |
| Echo FL / FR | PA15 / PB3 (TIM2 CH1, CH2) | Same divider. These are JTAG pins: debug over **SWD** only, with SWO trace unused. |
| Trig zones RL, RCL, RCR, RR, FL, FR | PE7, PE8, PE9, PE10, PE11, PE12 | 3.3 V output, which the HC-SR04 accepts |
| Trig interferer A / B | PE5 / PE6 | Driven by TIM7. Leave their echo pins unconnected. |
| HC-SR04 VCC / GND | 5V / GND of the Discovery board | 8 modules draw about 120 mA |
| DS18B20 DQ | PE14 | **4.7 kΩ pull-up to 3V3**. VDD to 3V3. If it is missing, 25 °C is used and flagged. |
| SSD1306 SCL / SDA | PB6 / PB9 (I2C1, 400 kHz) | 3V3 supply, address 0x3C (shares the bus with the on-board audio DAC at 0x94) |
| Buzzer | PE15 | PE15 to 1 kΩ to the BC547 base; buzzer between 5V and the collector; emitter to GND |
| USB-UART (CP2102) | PA2 (TX) to RX, PA3 (RX) to TX, GND | 115200 8N1 |
| CAN1 transceiver #1 | PD1 to CTX (TXD), PD0 to CRX (RXD), 3V3, GND | SN65HVD230 |
| CAN2 transceiver #2 | PB13 to CTX, PB12 to CRX, 3V3, GND | |
| CAN bus | CANH to CANH, CANL to CANL between the two modules | Most modules already have 120 Ω; keep exactly two terminations on the bus |
| Reverse gear | PA0 (blue button) | Long press |
| HIL echo output (bench test B3 only) | PC6 | Jumper through 1 kΩ to the MCU side of one zone's echo divider (the timer pin, e.g. PB4 for RL), that sensor unplugged. Not into the divider input: 3.3 V through the divider is below the input threshold. Idle unless `HIL` is on |

If the CAN transceivers are not fitted, everything still runs. The OLED shows `CAN--` and uses local data.

---

## 5. Run-time parameter service (UART and CAN)

Open a terminal at 115200 baud (or use `tools/parkassist.py`). Type `HELP`. Main commands:

```
STATUS               system state, method, temperature, each zone
STATS                refresh interval per zone, CPU load, heap, CAN counters
LIST                 all parameters (id, value, range)
SET gate_m 0.08      change a parameter: applied at the next frame boundary
GET 6                read by id or name
COMMIT               save to flash sector 11 with a version number and CRC32 (hardware CRC unit)
DEFAULTS             back to defaults (then COMMIT)
MODE 0..7            0 CTCC v1, 1 sequential raw, 2 sequential median-3, 3 base paper,
                     4 CTCC-DA (default), 5 EERUF, 6 3-of-5, 7 random trigger
PERF [RESET]         cycles and us per step (PLAN, TRACK, IDA_OBS, IDA_EST, PIPE), mean and max (DWT counter)
IDA                  detect-and-avoid locks per zone, locked period, offsets moved, no-clean-offset count
EXP p0 p1 step frames modes...
                     on-board sweep of the interferer period; one CSV line per point (bench test B1/B3)
HIL d v [intf_ms]    synthetic echoes on PC6 for zone hil_zone (bench test B3); HIL OFF stops it
INTF 1 55            interferer A on, period 55 ms   (INTF 0 = off; mask 3 = both)
LOG 0|1|2            0 off, 1 readings + frames, 2 frames only
REV 0|1, RETEST
CAN SET vmax 2.5     the same request sent from CAN2 to CAN1 in frame 0x6A0 (reply 0x6A1)
```

Corrupted commands are rejected. Append `*HH`, the CRC-8 SAE J1850 of the text before `*` in hex.
With `SET cli_crc 1`, every command must carry it (`tools/parkassist.py cmd --crc` adds it).
Each CAN request also carries a CRC-8. A request with a wrong CRC gets status 3 and changes nothing.

Parameters (all of the method's constants): `mode, slot_ms, jitter_ms, logistic_r, vmax, ec_m, gate_m, miss_drop,
alpha, beta, range_max_m, th_far, th_near, th_close, th_stop, hyst_m, ttc_raise_s, ttc_stop_s, ttc_stop_exit_s,
seq_slot_ms, intf_mask, intf_period_ms, log_level, fault_frames, recover_frames, temp_default_c, temp_comp, boost,
slot_dither_ms, blocked_m, cli_crc, can_period_ms, auto_reverse, oled_period_ms, ofs_kind, tracker, ida_enable,
ida_tol_us, kf_q, hil_mode, hil_zone, hil_d_m, hil_v_mps, hil_intf_ms, hil_intf_dist_m, yield_p`.
`slot_dither_ms` adds a random amount to each slot length. This is the fix the report proposes if test T3 confirms the peak at 55 ms.

Do `COMMIT` in STANDBY. Erasing a flash sector stalls the CPU for about 1 s.

### CAN frames

* **0x3A0**, CAN1 to CAN2, every 50 ms and immediately on any zone state change.
  b0 to b2: six 4-bit zone states (0 CLEAR, 1 FAR, 2 NEAR, 3 CLOSE, 4 STOP, 5 UNKNOWN). b3 to b4: nearest distance in cm (LE, 0xFFFF = none).
  b5: smallest TTC in 10 ms units (0xFF = none). b6: rolling counter (low nibble) and system state (high nibble). b7: CRC-8 SAE J1850.
* **0x6A0 / 0x6A1**: parameter request and response (cmd, id, float value, sequence or status, CRC-8).

---

## 6. Log format (CSV on UART)

```
R,tick_ms,frame,zone,mode,kind,width_us,raw_mm,result,conf,d_mm,v_mm_s,ttc_ms,state,t_trig_us
F,tick_ms,frame,mode,sys,zone_states,conf_mask_hex,temp_x10,t_us
# ...  events (state changes, self-test, mode switch)
```
`kind`: 0 echo, 1 timeout (nothing in range), 2 no edge (fault). `result`: NONE, CAND, CONF, ACC, REJ (crosstalk rejected by the gate),
MISS, LOST, RAW (baseline). `t_trig_us` is the 1 MHz TIM5 timestamp of each trigger, which gives the refresh rate for R3.

---

## 7. Test suite and results

### 7.1 Simulated (software in the loop), `tools/host_test/` and `tools/results/`

`experiments.c` runs the firmware's own `ctcc.c`, `ida.c` and `zone_fsm.c` against an HC-SR04 timing model
(`simcore.c`: 0.6 ms blanking, first pulse heard wins, 38 ms time-out, range noise, echo drop-out, per-pulse
detection probability). Common random numbers across methods, 50 independent runs per cell, Student-t 95 % CIs.
`make -C tools/host_test results` writes the CSVs, `tools/results/SUMMARY.md`, `tools/results/resources.md`
and `tools/results/figs/*.png`.

| Exp. | What it varies |
|---|---|
| E1 | interferer period 40 to 75 ms, empty zone (ghost rate) |
| E2 | number of periodic interferers K = 0..4 (ghost, availability, wrong distance) |
| E3 | interferer type: periodic, jittered, random, another CTCC car |
| E4 | detection probability against interferer distance |
| E5 | range noise and echo drop-out |
| E6 | moving target, constant speed and braking (TTC error, STOP lateness) |
| E7 | ablation of every CTCC-DA component |
| E8 | ghost / miss trade-off over the consistency tolerance (ROC-style) |
| E9 | offset distributions (logistic, equalised, uniform) |
| E10 | interferer distance 0.3 to 4 m |
| E11 | two cars that both run the firmware, with and without the yield rule |

Key numbers (**SIMULATED**, mean ± 95 % CI, 50 runs):

| | Sequential | Median-3 | EERUF | 3-of-5 | CTCC v1 | **CTCC-DA** |
|---|---|---|---|---|---|---|
| E1 ghost frames, 1 interferer [%] | 25.19 ± 0.20 | 13.66 ± 0.21 | 1.74 ± 0.03 | 3.58 ± 0.06 | 0.013 ± 0.002 | **0.000** |
| E2 pole at 1.5 m, correct track, K = 1 [%] | 86.4 | 96.8 | 76.9 | 86.2 | 99.5 | **99.9** |
| E2 same, K = 4 [%] | 55.5 | 59.6 | 34.6 | 55.3 | 80.0 | **97.1** |

Honest limits found by the suite: against another car running CTCC (aperiodic, E3) detect-and-avoid finds
nothing to lock and gives no gain over CTCC v1 (both about 92 %); avoidance finds no clean offset for 10 to 38 %
of triggers depending on K, which erasure covers. Equalised offsets and the Kalman tracker did not beat the defaults.

Resources on the target (static analysis, `tools/results/resources.md`): ctcc.c 3.1 kB and ida.c 2.2 kB of
flash, 2.8 kB of state for six zones, worst stack 424 B (`ida_estimate`). Whole firmware: 70.4 kB flash, 34.7 kB RAM.

### 7.2 Bench tests (need the board), `tools/bench/`

`tools/bench/BENCH_PLAN.md` lists B1 to B6 (real crosstalk sweep, several interferers, HIL echo injection on PC6,
moving target, CPU time with `PERF`, and the listening-tail check that CTCC-DA depends on).
`tools/bench/bench.py` runs them over the UART and plots MEASURED next to SIMULATED. **No bench data exists yet.**

```
pip install -r tools/requirements.txt
python tools/bench/bench.py tail --port COM5 --zone RL            # B6 first
python tools/bench/bench.py exp  --port COM5 --mask 1 --out b1.csv # B1
python tools/bench/bench.py plot b1.csv --zone RL --out b1.png
python tools/bench/bench.py hil  --port COM5 --zone 0 --d 1.5 --intf 47.3 --out b3.csv
python tools/bench/bench.py perf --port COM5 --seconds 120 --out b5.txt
python tools/parkassist.py log --port COM5 --out run.csv --seconds 60   # raw log, refresh rate per zone
```

For a quick check without a PC: put an object at about 1 m in front of one zone and switch the interferer on (`INTF 1 55`).
Then step through the methods with the blue button. With sequential (blue) or base paper (orange), ghost warnings
appear in empty zones facing the interferer. With CTCC v1 (green) or CTCC-DA (green + orange), they should not.

---

## 8. Code map against the report

| Report section | Files |
|---|---|
| Hardware architecture, pin and peripheral table | `App/Inc/board.h`, `Core/Src/main.c`, `Core/Src/stm32f4xx_hal_msp.c` |
| Software architecture (Fig. 3): FreeRTOS tasks | `App/Src/app_main.c` (sense, hmi, can, sys, cli, oled, log) |
| Proposed sensing algorithm | **`App/Src/ida.c`** (detect-and-avoid), **`App/Src/ctcc.c`** (planner, trackers, baselines), `App/Src/sched.c` (TIM5 scheduler, TIM3/TIM2 both-edge capture, TIM7 interferer), `App/Src/svc_sense.c` (pipeline) |
| Zone warning FSM (Fig. 6, Table 8) | `App/Src/zone_fsm.c` |
| System FSM (Fig. 5, Table 7), self-test, faults | `App/Src/svc_system.c`, fault detection in `svc_sense.c` |
| HMI: buzzer, LEDs, OLED | `App/Src/svc_hmi.c`, `App/Src/svc_oled.c`, `App/Src/ssd1306.c` |
| CAN message and parameter service | `App/Src/svc_can.c`, `App/Src/svc_cli.c`, `App/Src/params.c` |
| Temperature compensation | `App/Src/ds18b20.c`, `svc_sense.c` |
| Logger | `App/Src/logger.c` |
| Validation plan (Table 9) | `tools/host_test/` (unit tests, experiments), `tools/analysis/analyse.py`, `tools/bench/`, `tools/parkassist.py` |
| Timing instrumentation | `App/Inc/perf.h` (DWT cycle counters), `PERF` command |
| Feasibility: crosstalk simulation | `tools/host_test/simcore.c`, `sim_ctcc.c`, `experiments.c` (run the firmware's own code) |

Interrupt priorities: TIM2/3/5/7 at 5 (all the same, so they never pre-empt each other), CAN 7, UART/I2C/DMA 8, kernel 15.
Echo times are latched by the timer hardware, so interrupt latency does not affect distance.

## 9. Status and known limits

* The firmware **builds without warnings** (make and CMake, arm-none-eabi-gcc 13.2.1). The algorithms and the zone FSM are **tested on a PC** (sections 1 and 7). All published numbers are simulated.
  It has **not yet been run on a board**. Expect to tune wiring-related details, such as OLED contrast or a sensor that times out late, during the first bench session.
* Some HC-SR04 clones hold the echo line high for up to 200 ms when nothing is in range (report Table 5). These modules time out past the 55 ms slot and are flagged as faulty. Use modules under 40 ms, or raise `slot_ms`.
* CTCC-DA assumes the module reports pulses up to about 30 ms after its trigger (bench test B6). If a batch times out earlier, lower `tail_us` in `ida_default_cfg()`.
* The self-test needs an echo rising edge within 2 ms of every trigger. A disconnected echo wire therefore fails it (the zone shows UNKNOWN, and the system goes to DEGRADED).
