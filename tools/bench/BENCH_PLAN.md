# Bench test plan (needs the real hardware)

Every number in `tools/results/` is **SIMULATED** (firmware code on a PC against an
HC-SR04 timing model). The tests below produce the **MEASURED** numbers a journal
reviewer will ask for. Nothing here has been run yet; no measured data exists.

Setup for all tests: STM32F407 board, six HC-SR04 on the zone pins (README, pin table),
USB-UART on PA2/PA3 at 115200 8N1, `pip install -r tools/requirements.txt`.
Record room temperature (speed of sound), supply voltage and sensor batch.

| Test | What it shows | Command | Pass criterion (from the simulation) |
|---|---|---|---|
| B1 crosstalk sweep | ghost frames vs real interferer period, all 8 methods | `bench.py exp --mask 1 --p0 40 --p1 75 --step 2.5 --frames 1000` | CTCC-DA ghost < 0.1 % at every period; ordering of methods as in E1 |
| B2 several interferers | the K = 1..4 trend of E2 | B1 with `--mask 3` (PE5 + PE6), plus 1 to 2 free-running HC-SR04 driven by a second board or a 555 | CTCC-DA availability falls more slowly than CTCC v1 |
| B3 HIL echo injection | controlled ground truth for availability, wrong-track rate and TTC | jumper PC6 through 1 kΩ to the MCU side of the zone's echo divider, e.g. PB4 for RL (that sensor unplugged; about 2.5 V at the pin), `bench.py hil --zone 0 --d 1.5 --v 0 --intf 47.3`; repeat with `--v -0.5`, `--v -1.0` | hil_good / frames ≥ 99 % at d = 1.5 m with one virtual interferer |
| B4 moving target | real TTC and STOP timing | board on a cart or a target on a rail at 0.3 / 0.5 / 1.0 m/s, `parkassist.py log`, compare STOP time with a tape/video reference | STOP no later than the simulated `stop_late` + 50 ms |
| B5 CPU and timing | execution time on the target | `bench.py perf --seconds 120 --out b5.txt` under B2 load | PIPE max well below one 55 ms slot; report max/mean cycles of PLAN, TRACK, IDA_OBS, IDA_EST |
| B6 listening tail | the key assumption of CTCC-DA: the HC-SR04 reports an interferer pulse that arrives 15 to 30 ms after its trigger | `bench.py tail --zone RL --period 47.3 --seconds 120` with nothing in front of RL | edges seen in the 15 to 31 ms bins. If none appear, the module's time-out is shorter than assumed and `ida_cfg.tail_us` must be lowered |

Run B6 first: if a given HC-SR04 batch does not report the tail, detect-and-avoid
sees fewer interferer arrivals and its lock rate drops (the scheduler then falls
back to random offsets plus erasure, which is CTCC v1 behaviour).

## Reporting

* Plot measured next to simulated: `bench.py plot b1.csv --zone RL --out b1.png`.
  The script labels the curves MEASURED and SIMULATED; keep those labels in any figure.
* Give each measured rate with a 95 % Wilson interval over frames
  (frames are not independent; also report the spread over at least 3 repeated runs).
* Report the module batch, distance and angle of the interferers, and the room.
* `IDA` after each run gives locks per zone, the locked period, and how often no clean
  offset was found; compare with `lock_frac` / `avoid_fail` in `tools/results/`.
