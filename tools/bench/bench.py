#!/usr/bin/env python3
"""
bench.py - runs the on-board bench tests (B1..B6 in BENCH_PLAN.md) and puts the
MEASURED results next to the SIMULATED ones from tools/results/.

Everything this script writes comes from the real board. It needs the hardware:
STM32F407 + HC-SR04 modules wired as in the README, USB-UART on PA2/PA3, 115200 8N1.

  python bench.py exp   --port COM5 --p0 40 --p1 75 --step 2.5 --frames 1000 \
                        --modes 1 2 3 7 5 6 0 4 --out b1.csv
        B1/B2: on-board EXP sweep. Real interferers: INTF <mask> drives PE5/PE6
        HC-SR04 emitters (or any other sensor you place). Counts ghost frames per zone.
  python bench.py hil   --port COM5 --zone 0 --d 1.5 --v 0 --intf 47.3 \
                        --p0 40 --p1 75 --step 5 --frames 1000 --out b3.csv
        B3: hardware-in-the-loop. PC6 makes synthetic echoes (target at d m, speed v,
        virtual interferer period swept p0..p1). Jumper PC6 to the MCU side of that zone's echo divider
        (via 1 kOhm, sensor unplugged). Scores correct / wrong frames of that zone.
  python bench.py perf  --port COM5 --seconds 60 --out b5.txt
        B5: PERF cycle counters (DWT) after running for N seconds in mode 4.
  python bench.py ida   --port COM5
        print the detect-and-avoid locks per zone
  python bench.py tail  --port COM5 --zone RL --seconds 120 --period 47.3
        B6: listening-tail check. With nothing in front of the zone and an interferer
        on, histogram of the echo widths the module reports. CTCC-DA relies on the
        HC-SR04 reporting interferer pulses up to ~30 ms after its trigger.
  python bench.py plot  b1.csv [--zone RL] [--sim ../results/sweep.csv] [--out b1.png]
        overlay measured ghost rate (label MEASURED) on the simulated E1 curve
        (label SIMULATED).
"""
import argparse, csv, os, sys, time

ZONES = ["RL", "RCL", "RCR", "RR", "FL", "FR"]
MODE = {0: "CTCC", 1: "SEQ", 2: "SEQ-M", 3: "BASE", 4: "CTCC-DA", 5: "EERUF", 6: "MofN", 7: "RAND"}


def open_port(port):
    import serial                      # pyserial
    return serial.Serial(port, 115200, timeout=0.2)


def send(ser, line):
    ser.write((line + "\r\n").encode())
    time.sleep(0.15)


def lines(ser, timeout):
    """yield lines until `timeout` seconds pass with nothing received"""
    buf, last = b"", time.time()
    while time.time() - last < timeout:
        chunk = ser.read(4096)
        if chunk:
            last = time.time(); buf += chunk
        while b"\n" in buf:
            ln, buf = buf.split(b"\n", 1)
            yield ln.decode(errors="replace").strip()


def run_exp(ser, a, out):
    """send EXP, collect EXP,... lines until 'EXP done'"""
    send(ser, "REV 1")
    send(ser, f"EXP {a.p0} {a.p1} {a.step} {a.frames} " + " ".join(map(str, a.modes)))
    rows, header = [], None
    # one point = frames * ~60 ms; allow generous silence between lines
    for ln in lines(ser, timeout=max(30.0, a.frames * 0.2)):
        if ln.startswith("EXP,mode"):
            header = ln.split(",")[1:]
        elif ln.startswith("EXP,"):
            r = ln.split(",")[1:]
            rows.append(r)
            m = int(r[0]); fr = int(r[2]); g = [int(x) for x in r[3:9]]
            msg = " ".join(f"{z}={100*x/fr:5.2f}%" for z, x in zip(ZONES, g))
            print(f"{MODE.get(m, m):8s} P={r[1]:>7s} ms  ghost {msg}  hil good={r[9]} wrong={r[10]}")
        elif ln.startswith(("EXP done", "EXP aborted", "ERR")):
            print(ln)
            break
        elif ln.startswith("#"):
            print(ln)
    if not rows:
        sys.exit("no EXP lines received (is the board in REV 1 / ACTIVE? see STATUS)")
    with open(out, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(header or ["mode", "period_ms", "frames"] + [f"g_{z}" for z in ZONES] + ["hil_good", "hil_wrong"])
        w.writerows(rows)
    print(f"MEASURED: {len(rows)} points saved to {out}")


def cmd_exp(a):
    ser = open_port(a.port)
    send(ser, f"INTF {a.mask} {a.p0}")
    run_exp(ser, a, a.out)
    send(ser, "INTF 0")


def cmd_hil(a):
    ser = open_port(a.port)
    send(ser, "INTF 0")                                   # virtual interferer only
    send(ser, f"SET hil_zone {a.zone}")
    send(ser, f"SET hil_intf_dist_m {a.intf_dist}")
    send(ser, f"HIL {a.d} {a.v} {a.intf}")
    run_exp(ser, a, a.out)
    send(ser, "HIL OFF")


def cmd_perf(a):
    ser = open_port(a.port)
    send(ser, "REV 1"); send(ser, f"MODE {a.mode}"); send(ser, "PERF RESET")
    print(f"running {a.seconds} s ..."); time.sleep(a.seconds)
    ser.reset_input_buffer(); send(ser, "PERF")
    txt = [ln for ln in lines(ser, 1.0) if ln and not ln.startswith(("R,", "F,"))]
    print("\n".join(txt))
    if a.out:
        with open(a.out, "w") as f:
            f.write(f"# MEASURED on the board, mode {a.mode}, {a.seconds} s\n" + "\n".join(txt) + "\n")


def cmd_ida(a):
    ser = open_port(a.port)
    ser.reset_input_buffer(); send(ser, "IDA")
    for ln in lines(ser, 1.0):
        if ln and not ln.startswith(("R,", "F,")):
            print(ln)


def cmd_tail(a):
    ser = open_port(a.port)
    send(ser, "REV 1"); send(ser, "MODE 4"); send(ser, f"INTF {a.mask} {a.period}"); send(ser, "LOG 1")
    zi = ZONES.index(a.zone)
    bins = [0] * 40                                       # 1 ms bins, 0..40 ms
    n = n_echo = n_to = 0
    t_end = time.time() + a.seconds
    for ln in lines(ser, 2.0):
        if time.time() > t_end:
            break
        if not ln.startswith("R,"):
            continue
        p = ln.split(",")                                 # R,tick,frame,zone,mode,kind,width_us,...
        if int(p[3]) != zi:
            continue
        n += 1
        if int(p[5]) == 0:
            n_echo += 1; bins[min(int(p[6]) // 1000, 39)] += 1
        elif int(p[5]) == 1:
            n_to += 1
    send(ser, "INTF 0")
    print(f"MEASURED zone {a.zone}: {n} readings, {n_echo} with an edge, {n_to} time-outs")
    for k, c in enumerate(bins):
        if c:
            print(f"  {k:2d}-{k+1:2d} ms  {c:6d}  " + "#" * min(60, c * 60 // max(bins)))
    late = sum(bins[15:31])
    print(f"edges at 15..31 ms (listening tail): {late}  -> " +
          ("tail is usable" if late > 0 else "NO tail pulses: check the module's time-out / IDA assumption"))


def cmd_plot(a):
    import matplotlib.pyplot as plt
    import pandas as pd
    zi = ZONES.index(a.zone)
    meas = pd.read_csv(a.file)
    meas["ghost"] = meas[f"g_{a.zone}"] / meas["frames"]
    fig, ax = plt.subplots(figsize=(7, 3.4))
    for m, g in meas.groupby("mode"):
        ax.plot(g.period_ms, 100 * g.ghost, marker="o", ms=4, label=f"{MODE.get(m, m)} (MEASURED)")
    if a.sim and os.path.exists(a.sim):
        sim = pd.read_csv(a.sim)
        names = [MODE[m] for m in sorted(meas["mode"].unique()) if m in MODE]
        s = sim[sim.method.isin(names)].groupby(["method", "period_ms"]).ghost.mean().reset_index()
        for m, g in s.groupby("method"):
            ax.plot(g.period_ms, 100 * g.ghost, ls="--", lw=1, alpha=0.7, label=f"{m} (SIMULATED)")
    ax.set_xlabel("Interferer period [ms]"); ax.set_ylabel(f"Ghost frames, zone {a.zone} [%]")
    ax.grid(alpha=0.3); ax.legend(fontsize=7, ncol=2)
    fig.tight_layout(); fig.savefig(a.out, dpi=200)
    print(f"wrote {a.out}  (zone index {zi})")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = p.add_subparsers(dest="cmd", required=True)

    def sweep_args(s, out):
        s.add_argument("--port", required=True)
        s.add_argument("--p0", type=float, default=40); s.add_argument("--p1", type=float, default=75)
        s.add_argument("--step", type=float, default=2.5); s.add_argument("--frames", type=int, default=1000)
        s.add_argument("--modes", type=int, nargs="+", default=[1, 2, 3, 7, 5, 6, 0, 4])
        s.add_argument("--out", default=out)

    s = sp.add_parser("exp"); sweep_args(s, "b1.csv")
    s.add_argument("--mask", type=int, default=1, help="INTF mask: bit0 PE5, bit1 PE6")
    s.set_defaults(f=cmd_exp)
    s = sp.add_parser("hil"); sweep_args(s, "b3.csv")
    s.add_argument("--zone", type=int, default=0); s.add_argument("--d", type=float, default=1.5)
    s.add_argument("--v", type=float, default=0.0); s.add_argument("--intf", type=float, default=47.3)
    s.add_argument("--intf-dist", dest="intf_dist", type=float, default=1.0)
    s.set_defaults(f=cmd_hil)
    s = sp.add_parser("perf"); s.add_argument("--port", required=True)
    s.add_argument("--seconds", type=int, default=60); s.add_argument("--mode", type=int, default=4)
    s.add_argument("--out"); s.set_defaults(f=cmd_perf)
    s = sp.add_parser("ida"); s.add_argument("--port", required=True); s.set_defaults(f=cmd_ida)
    s = sp.add_parser("tail"); s.add_argument("--port", required=True)
    s.add_argument("--zone", default="RL", choices=ZONES); s.add_argument("--seconds", type=int, default=120)
    s.add_argument("--period", type=float, default=47.3); s.add_argument("--mask", type=int, default=1)
    s.set_defaults(f=cmd_tail)
    s = sp.add_parser("plot"); s.add_argument("file"); s.add_argument("--zone", default="RL", choices=ZONES)
    s.add_argument("--sim", default=os.path.join(os.path.dirname(__file__), "..", "results", "sweep.csv"))
    s.add_argument("--out", default="b1.png"); s.set_defaults(f=cmd_plot)
    a = p.parse_args(); a.f(a)


if __name__ == "__main__":
    main()
