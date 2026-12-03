import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, FancyArrowPatch, Rectangle, Circle, Wedge
import sys, os
OUT = "figs"
plt.rcParams["font.family"] = "DejaVu Sans"

BLUE = "#DCE6F2"; GREEN = "#E2EFDA"; ORANGE = "#FCE4D6"; GREY = "#EDEDED"; PURPLE = "#E8E0F0"; RED = "#F8D7DA"
EDGE = "#333333"

def box(ax, x, y, w, h, text, fc=BLUE, fs=9, bold=False, ec=EDGE, lw=1.2, style="round,pad=0.02,rounding_size=0.08"):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle=style, fc=fc, ec=ec, lw=lw))
    ax.text(x + w / 2, y + h / 2, text, ha="center", va="center", fontsize=fs,
            fontweight="bold" if bold else "normal", wrap=True)

def arrow(ax, p1, p2, text=None, fs=8, rad=0.0, color=EDGE, both=False, off=(0, 0.12), ls="-"):
    a = FancyArrowPatch(p1, p2, arrowstyle="<|-|>" if both else "-|>", mutation_scale=11,
                        color=color, lw=1.2, connectionstyle=f"arc3,rad={rad}", linestyle=ls)
    ax.add_patch(a)
    if text:
        mx, my = (p1[0] + p2[0]) / 2 + off[0], (p1[1] + p2[1]) / 2 + off[1]
        ax.text(mx, my, text, ha="center", va="center", fontsize=fs,
                bbox=dict(fc="white", ec="none", pad=0.5))

def save(fig, name):
    fig.savefig(os.path.join(OUT, name), dpi=200, bbox_inches="tight", facecolor="white")
    plt.close(fig)

# ---------------- Fig 1: Block diagram (one zone channel) ----------------
fig, ax = plt.subplots(figsize=(11, 5.5)); ax.set_xlim(0, 11); ax.set_ylim(0, 5.5); ax.axis("off")
# transmit row

# ---------------- Fig 1: hardware block diagram ----------------
fig, ax = plt.subplots(figsize=(11, 7.0)); ax.set_xlim(0, 11); ax.set_ylim(0, 7.0); ax.axis("off")
zones = ["Rear-left (RL)", "Rear-centre-left (RCL)", "Rear-centre-right (RCR)", "Rear-right (RR)", "Front-left (FL)", "Front-right (FR)"]
trig = ["PE7", "PE8", "PE9", "PE10", "PE11", "PE12"]
echo = ["PB4", "PB5", "PB0", "PB1", "PA15", "PB3"]
ch = ["TIM3_CH1", "TIM3_CH2", "TIM3_CH3", "TIM3_CH4", "TIM2_CH1", "TIM2_CH2"]
y0 = 6.15
for i, z in enumerate(zones):
    y = y0 - i * 0.82
    box(ax, 0.1, y, 1.75, 0.62, "HC-SR04\n" + z, ORANGE, fs=7.5)
    box(ax, 2.05, y + 0.08, 0.75, 0.46, "2.0k/3.3k\ndivider", GREY, fs=6.5)
    arrow(ax, (1.85, y + 0.31), (2.05, y + 0.31))
    arrow(ax, (2.8, y + 0.31), (4.9, y + 0.31))
    ax.text(3.85, y + 0.45, f"echo {echo[i]} ({ch[i]})", fontsize=6.3, ha="center")
    ax.text(3.85, y + 0.06, f"trigger {trig[i]}", fontsize=6.3, ha="center", color="#555")
box(ax, 0.1, 0.45, 1.75, 0.62, "2 x HC-SR04\ninterferers\n(trig PE5, PE6)", RED, fs=7.5)
ax.text(0.98, 0.12, "emulate a neighbouring car", fontsize=6.5, ha="center", style="italic")
ax.text(1.0, 6.9, "Sensing (5 V)", ha="center", fontsize=8.5, fontweight="bold")
ax.text(2.42, 6.9, "Level shift", ha="center", fontsize=8.5, fontweight="bold")
# MCU
mx, my, mw, mh = 4.9, 0.3, 3.35, 6.35
ax.add_patch(FancyBboxPatch((mx, my), mw, mh, boxstyle="round,pad=0.02", fc="#F5F8FC", ec="#1F4E79", lw=1.6))
ax.text(mx + mw / 2, 6.85, "STM32F407G-DISC1\n(STM32F407VGT6, Cortex-M4F, 168 MHz)", ha="center", fontsize=8, fontweight="bold", color="#1F4E79")
blocks = [("TIM2/TIM3 input capture at 1 MHz\n(both edges, 1 us = 0.17 mm)", BLUE),
          ("GPIO trigger pulses (10 us)", BLUE),
          ("RNG (seed for chaotic timing)\nCRC unit, flash sector for parameters", GREEN),
          ("DWT cycle counter (timestamps, CPU load)", GREEN),
          ("bxCAN1 (PD0/PD1)  |  bxCAN2 (PB12/PB13)", PURPLE),
          ("I2C1 (PB6/PB9)  |  USART2 (PA2/PA3)", PURPLE),
          ("1-Wire on PE14  |  buzzer on PE15\nuser button PA0  |  LEDs PD12-PD15", GREY)]
for i, (t, c) in enumerate(blocks):
    box(ax, mx + 0.15, 1.6 + (len(blocks) - 1 - i) * 0.68 + 0.0, mw - 0.3, 0.55, t, c, fs=6.3)
box(ax, mx + 0.15, 0.45, mw - 0.3, 0.95, "Firmware (FreeRTOS): chaotic slot\nscheduler, consistency test, alpha-beta\ntracker + TTC, zone and system FSMs,\nparameter service, logger", "#FFF2CC", fs=6.3)
# right side peripherals
rx = 8.55; rw = 2.4
per = [("DS18B20 temperature\nsensor (speed of sound)", 6.05, GREEN),
       ("SSD1306 0.96 in OLED\n(zone graphic, distances)", 5.05, ORANGE),
       ("Active buzzer via BC547\n+ on-board LEDs", 4.05, ORANGE),
       ("CP2102 USB-UART to laptop\n(CSV log, parameter commands)", 3.05, GREY)]
for t, y, c in per:
    box(ax, rx, y, rw, 0.72, t, c, fs=7)
    arrow(ax, (mx + mw, y + 0.36), (rx, y + 0.36), both=True)
# CAN loop
box(ax, rx, 1.65, 1.1, 0.72, "SN65HVD230\n(CAN1)", PURPLE, fs=7)
box(ax, rx + 1.3, 1.65, 1.1, 0.72, "SN65HVD230\n(CAN2)", PURPLE, fs=7)
arrow(ax, (mx + mw, 2.0), (rx, 2.0), both=True)
ax.plot([rx + 0.55, rx + 0.55, rx + 1.85, rx + 1.85], [1.65, 1.2, 1.2, 1.65], color="#7030A0", lw=2)
ax.text(rx + 1.2, 0.95, "CAN bus, 500 kbit/s, 120 ohm\nat each end. CAN2 acts as the\ndisplay ECU", ha="center", fontsize=6.5, va="top")
save(fig, "fig_block.png")

# ---------------- Fig 2: software architecture ----------------
fig, ax = plt.subplots(figsize=(11, 6.2)); ax.set_xlim(0, 11); ax.set_ylim(0, 6.2); ax.axis("off")
def band(y, h, title, c):
    ax.add_patch(FancyBboxPatch((0.1, y), 10.8, h, boxstyle="round,pad=0.02", fc=c, ec="#888", lw=1))
    ax.text(10.75, y + h - 0.12, title, fontsize=8.5, fontweight="bold", va="top", ha="right")
band(4.35, 1.75, "Application services", "#FBFBF3")
band(2.05, 2.1, "Sensing pipeline (one instance per zone)", "#F3F7FB")
band(0.75, 1.1, "Platform", "#F4F4F4")
ax.text(5.5, 0.35, "Hardware: STM32F407 Discovery, HC-SR04 x 6 (+2 interferers), DS18B20, OLED, buzzer, 2 x SN65HVD230, CP2102", ha="center", fontsize=7.5)
apps = [("Warning service\nzone FSM x 6\nsystem FSM", GREEN), ("HMI service\nOLED, buzzer\npattern, LEDs", ORANGE),
        ("CAN publisher\n0x3A0 every 50 ms\n(+ CAN2 display node)", PURPLE), ("Parameter service\nUART/CAN commands\nflash + CRC32", "#FFF2CC"),
        ("Logger and\ndiagnostics\nCSV over UART", GREY)]
for i, (t, c) in enumerate(apps):
    box(ax, 0.3 + i * 2.14, 4.5, 1.95, 1.1, t, c, fs=7.3)
pipe = [("Slot scheduler\npairs + priority\nchaotic offset", BLUE), ("Capture ISR\necho width\n(us, timestamp)", BLUE),
        ("Temperature\ncompensation\nc(T)", BLUE), ("Consistency test\n(confirm) and\nprediction gate", "#C9DAF8"),
        ("Alpha-beta\ntracker\nd, v, TTC", BLUE)]
for i, (t, c) in enumerate(pipe):
    box(ax, 0.3 + i * 2.14, 2.25, 1.75, 1.1, t, c, fs=7.3, bold=(i == 3))
    if i < 4:
        arrow(ax, (0.3 + i * 2.14 + 1.75, 2.8), (0.3 + (i + 1) * 2.14, 2.8))
arrow(ax, (0.3 + 4 * 2.14 + 0.87, 3.35), (0.3 + 4 * 2.14 + 0.87, 4.5))
ax.text(0.3 + 4 * 2.14 + 0.75, 3.75, "zone tracks\nto all services", fontsize=7, va="center", ha="right")
arrow(ax, (1.0, 4.5), (1.0, 3.35))
ax.text(1.1, 3.9, "priority request\n(close zones read every slot)", fontsize=7, va="center")
ax.text(5.5, 2.13, "Changes against the base paper are in the scheduler and the consistency test (bold).", ha="center", fontsize=7, style="italic")
plat = ["FreeRTOS\n(CMSIS-RTOS v2)", "STM32 HAL / LL\ndrivers", "TIM, GPIO, RNG,\nCRC, DWT", "bxCAN, I2C, USART\n(DMA), flash", "1-Wire\n(bit-banged)"]
for i, t in enumerate(plat):
    box(ax, 0.3 + i * 2.14, 0.85, 1.95, 0.62, t, GREY, fs=7)
save(fig, "fig_arch.png")

# ---------------- Fig 3: timing and consistency ----------------
fig, (a1, a2) = plt.subplots(2, 1, figsize=(11, 6.6), gridspec_kw=dict(height_ratios=[1.0, 1.25]))
a1.set_xlim(0, 170); a1.set_ylim(-0.6, 3.6); a1.set_yticks([3, 2, 1, 0]); a1.set_yticklabels(["Slot plan", "Sensor A", "Sensor B", "Interferer"], fontsize=8)
a1.set_xlabel("time (ms)", fontsize=8); a1.tick_params(labelsize=7)
for s in range(3):
    a1.add_patch(Rectangle((s * 55, 2.75), 55, 0.5, fc=[BLUE, GREEN, ORANGE][s], ec=EDGE))
    a1.text(s * 55 + 27.5, 3.0, ["slot 1: RL + RR", "slot 2: RCL + FL", "slot 3: RCR + FR"][s], ha="center", va="center", fontsize=7.5)
import numpy as np
offA = [4.0, 11.5, 7.2]; offB = [13.1, 2.4, 9.6]; tofA = [8.0, 8.0, 8.0]; tofB = [5.0, 5.0, 5.0]
for s in range(3):
    for row, off, tof, col in [(2, offA[s], [8.2, 6.1, 9.0][s], "#2E75B6"), (1, offB[s], [5.3, 10.4, 4.0][s], "#548235")]:
        t0 = s * 55 + off
        a1.annotate("", (t0, row + 0.45), (t0, row - 0.05), arrowprops=dict(arrowstyle="-|>", color="k", lw=1))
        a1.add_patch(Rectangle((t0 + 0.45, row - 0.25), tof, 0.4, fc=col, ec="none", alpha=0.8))
for t in np.arange(3.0, 170, 47.0):
    a1.add_patch(Rectangle((t, -0.2), 0.6, 0.4, fc="#C00000", ec="none"))
a1.text(150, 1.6, "arrow = trigger at a chaotic offset (0-15 ms)\nbar = echo pulse width = time of flight", fontsize=7, ha="center")
a1.set_title("(a) Two sensors fire in each 55 ms slot; each trigger moves by a chaotic offset", fontsize=8.5, loc="left")
for sp in ["top", "right"]: a1.spines[sp].set_visible(False)
# panel b: readings vs time
rng = np.random.default_rng(3)
t = np.arange(0, 3.0, 0.165)
true = 2.2 - 0.6 * t
a2.plot(t, true, color="#2E75B6", lw=1.2, label="true distance (target approaching at 0.6 m/s)")
a2.plot(t, true + rng.normal(0, 0.006, t.size), "o", ms=4, color="#2E75B6", label="echo from target: consistent, accepted")
gt = rng.choice(t.size, 8, replace=False)
a2.plot(t[gt] + 0.02, rng.uniform(0.15, 2.4, gt.size), "x", ms=7, mew=1.8, color="#C00000", label="crosstalk pulses: jump with the offset, rejected")
a2.set_xlabel("time (s)", fontsize=8); a2.set_ylabel("reported distance (m)", fontsize=8); a2.tick_params(labelsize=7)
a2.legend(fontsize=7, loc="upper right", frameon=False); a2.set_ylim(0, 2.8)
a2.set_title("(b) A real echo keeps a time of flight that fits a possible motion; a crosstalk pulse does not (illustration)", fontsize=8.5, loc="left")
for sp in ["top", "right"]: a2.spines[sp].set_visible(False)
fig.tight_layout()
save(fig, "fig_timing.png")

# ---------------- Fig 4: system FSM ----------------
fig, ax = plt.subplots(figsize=(11, 5.6)); ax.set_xlim(0, 11); ax.set_ylim(0, 5.6); ax.axis("off")
W, H = 1.9, 1.0
S = {"INIT": (0.2, 4.1), "SELF": (3.1, 4.1), "STANDBY": (6.0, 4.1), "ACTIVE": (8.9, 4.1)[:1] + (2.3,),
     "DEGR": (6.0, 0.7), "SAFE": (1.6, 0.7)}
S["ACTIVE"] = (8.9, 2.4)
lab = {"INIT": "S0 POWER-ON\nINIT", "SELF": "S1 SELF-TEST", "STANDBY": "S2 STANDBY\n(not reversing)",
       "ACTIVE": "S3 ACTIVE\n(all 6 zones)", "DEGR": "S4 DEGRADED\n(1-5 zones OK)", "SAFE": "S5 SAFE STATE\n(assist unavailable)"}
col = {"INIT": GREY, "SELF": BLUE, "STANDBY": BLUE, "ACTIVE": GREEN, "DEGR": "#FFF2CC", "SAFE": RED}
for k, (x, y) in S.items():
    box(ax, x, y, W, H, lab[k], col[k], fs=8.5, bold=True, style="round,pad=0.02,rounding_size=0.3")
def c(k, dx, dy):
    x, y = S[k]; return (x + dx * W, y + dy * H)
arrow(ax, c("INIT", 1, .5), c("SELF", 0, .5), "clocks, drivers,\nparameters loaded", fs=7, off=(0, 0.35))
arrow(ax, c("SELF", 1, .5), c("STANDBY", 0, .5), "all 6 sensors pass", fs=7, off=(0, 0.25))
arrow(ax, c("STANDBY", 1, .7), c("ACTIVE", .5, 1), "reverse engaged\n(button PA0)", fs=7, rad=-0.3, off=(0.55, 0.35))
arrow(ax, c("ACTIVE", 0, .7), c("STANDBY", .7, 0), "reverse released", fs=7, rad=0.0, off=(-0.2, -0.05))
arrow(ax, c("ACTIVE", .4, 0), c("DEGR", 1, .6), "sensor fault:\nno echo edge 5 frames", fs=7, rad=-0.2, off=(0.4, -0.25))
arrow(ax, c("DEGR", 1, .25), c("ACTIVE", .75, 0), "sensor back:\n10 valid frames", fs=7, rad=0.35, off=(1.05, -0.75))
arrow(ax, c("SELF", .5, 0), c("DEGR", .2, 1), "1-5 sensors pass", fs=7, off=(0.1, 0.2))
arrow(ax, c("SELF", .25, 0), c("SAFE", .6, 1), "no sensor passes", fs=7, off=(-0.55, 0))
arrow(ax, c("DEGR", 0, .5), c("SAFE", 1, .5), "all sensors faulty", fs=7, off=(0, 0.2))
arrow(ax, c("SAFE", 0, .5), c("INIT", .3, 0), "long press PA0\n(retest)", fs=7, rad=-0.35, off=(-0.55, 0.0))
ax.text(5.5, 0.15, "Watchdog reset from any state returns to S0. Zone FSMs (Fig. 6) run in S3 and S4; a faulty zone is shown as UNKNOWN.", ha="center", fontsize=7.5, style="italic")
save(fig, "fig_fsm_system.png")

# ---------------- Fig 5: zone FSM ----------------
fig, ax = plt.subplots(figsize=(11, 4.4)); ax.set_xlim(0, 11); ax.set_ylim(0, 4.4); ax.axis("off")
Z = [("CLEAR\nno track or\nd > 2.5 m", GREY), ("FAR\n1.2-2.5 m\n2 Hz beep", "#E2EFDA"),
     ("NEAR\n0.6-1.2 m\n4 Hz beep", "#FFF2CC"), ("CLOSE\n0.3-0.6 m\n8 Hz beep", "#FCE4D6"),
     ("STOP\nd < 0.3 m or\nTTC < 1 s", RED)]
W, H = 1.5, 1.25
xs = [0.25 + i * 2.2 for i in range(5)]
for (t, cc), x in zip(Z, xs):
    box(ax, x, 1.75, W, H, t, cc, fs=8.3, bold=True, style="round,pad=0.02,rounding_size=0.3")
lab_up = ["track confirmed\nand d < 2.5", "d < 1.2", "d < 0.6", "d < 0.3\nor TTC < 1 s"]
lab_dn = ["d > 2.55 or\ntrack lost", "d > 1.25", "d > 0.65", "d > 0.35 and\nTTC > 1.5 s"]
for i in range(4):
    arrow(ax, (xs[i] + W, 2.7), (xs[i + 1], 2.7), lab_up[i], fs=6.8, off=(0, 0.35))
    arrow(ax, (xs[i + 1], 2.0), (xs[i] + W, 2.0), lab_dn[i], fs=6.8, off=(0, -0.38))
box(ax, 4.65, 0.2, 1.7, 0.75, "UNKNOWN\n(sensor faulty)", "#D9D9D9", fs=8, bold=True, style="round,pad=0.02,rounding_size=0.3")
ax.text(7.9, 0.55, "entered from any state on a sensor fault;\nleft to CLEAR after 10 valid frames", fontsize=7, va="center")
ax.text(5.5, 4.05, "Distances in metres, hysteresis h = 5 cm on every downward transition. If TTC < 1.5 s the zone is raised one level (early warning).",
        ha="center", fontsize=7.3)
ax.text(5.5, 3.65, "A zone in CLOSE or STOP is read in every slot (18 Hz). The buzzer follows the most severe zone; all thresholds are run-time parameters.",
        ha="center", fontsize=7.3)
save(fig, "fig_fsm_zone.png")
print("figs ok")
