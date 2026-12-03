#!/usr/bin/env python3
"""
parkassist.py - PC side of the bench tests (report "Validation plan", Table 9).

  python parkassist.py log   --port COM5 --out run.csv [--seconds 60]
        save every line from the board (R = reading, F = frame, # = event)
  python parkassist.py cmd   --port COM5 "SET gate_m 0.08" "STATUS"
        send commands and print the replies
  python parkassist.py sweep --port COM5 --zone RL --frames 2000 --out t3.csv
        test T3: for each method (modes 0..7, see MODES) and each
        interferer period 40..75 ms, count frames in which the EMPTY zone
        reports an obstacle (ghost rate, requirement R4)
  python parkassist.py analyze run.csv
        refresh interval per zone (R3), ghost rate per zone, confirmation counts

USB-UART adapter: TX -> PA3, RX -> PA2, GND -> GND, 115200 8N1.
"""
import argparse, csv, sys, time
from collections import defaultdict

ZONES = ["RL", "RCL", "RCR", "RR", "FL", "FR"]
MODES = {0: "CTCC v1", 1: "sequential raw", 2: "sequential median-3", 3: "base paper (chaotic)",
         4: "CTCC-DA", 5: "EERUF", 6: "3-of-5", 7: "random trigger"}


def crc8(data: bytes) -> int:
    c = 0xFF
    for b in data:
        c ^= b
        for _ in range(8):
            c = ((c << 1) ^ 0x1D) & 0xFF if c & 0x80 else (c << 1) & 0xFF
    return c ^ 0xFF


def open_port(port, baud=115200):
    import serial
    return serial.Serial(port, baud, timeout=0.2)


def send(ser, line, with_crc=False):
    if with_crc:
        line = f"{line}*{crc8(line.encode()):02X}"
    ser.write((line + "\r\n").encode())


def read_lines(ser, seconds):
    end = time.time() + seconds
    buf = b""
    while time.time() < end:
        buf += ser.read(4096)
        while b"\n" in buf:
            line, buf = buf.split(b"\n", 1)
            yield line.decode(errors="replace").strip()


def cmd_log(a):
    ser = open_port(a.port)
    n = 0
    with open(a.out, "w", newline="") as f:
        try:
            for line in read_lines(ser, a.seconds or 1e9):
                if line:
                    f.write(line + "\n"); n += 1
                    if not line.startswith("R,"):
                        print(line)
        except KeyboardInterrupt:
            pass
    print(f"saved {n} lines to {a.out}")


def cmd_cmd(a):
    ser = open_port(a.port)
    for c in a.commands:
        send(ser, c, a.crc)
        for line in read_lines(ser, 0.6):
            if line and not line.startswith(("R,", "F,")):
                print(line)


def ghost_rate(ser, zone, frames):
    """share of frames whose confirmed-mask has the empty zone's bit set"""
    bit = 1 << ZONES.index(zone)
    seen = ghosts = 0
    deadline = time.time() + frames * 0.4 + 10
    for line in read_lines(ser, deadline - time.time()):
        if not line.startswith("F,"):
            continue
        p = line.split(",")
        seen += 1
        if int(p[6], 16) & bit:
            ghosts += 1
        if seen >= frames:
            break
    return ghosts / max(seen, 1), seen


def cmd_sweep(a):
    ser = open_port(a.port)
    send(ser, "LOG 2")                      # frame lines only
    send(ser, "REV 1")
    rows = []
    periods = [round(40 + 0.25 * a.step * i, 2) for i in range(int(35 / (0.25 * a.step)) + 1)]
    for mode in a.modes:
        send(ser, f"MODE {mode}")
        time.sleep(1.0)
        for T in periods:
            send(ser, f"INTF {a.mask} {T}")
            time.sleep(1.0)                 # let tracks settle
            g, n = ghost_rate(ser, a.zone, a.frames)
            rows.append((MODES[mode], T, g, n))
            print(f"{MODES[mode]:22s} T={T:6.2f} ms  ghost {100*g:6.2f} %  ({n} frames)")
    send(ser, "INTF 0"); send(ser, "LOG 1"); send(ser, "MODE 4")
    with open(a.out, "w", newline="") as f:
        w = csv.writer(f); w.writerow(["mode", "period_ms", "ghost_rate", "frames"]); w.writerows(rows)
    for mode in a.modes:
        g = [r[2] for r in rows if r[0] == MODES[mode]]
        print(f"{MODES[mode]:22s} mean {100*sum(g)/len(g):.3f} %  worst {100*max(g):.2f} %")


def cmd_analyze(a):
    trig = defaultdict(list)
    frames = 0
    conf_frames = defaultdict(int)
    results = defaultdict(lambda: defaultdict(int))
    for line in open(a.file):
        p = line.strip().split(",")
        if p[0] == "R" and len(p) >= 15:
            z = int(p[3]); trig[z].append(int(p[14])); results[z][p[8]] += 1
        elif p[0] == "F" and len(p) >= 7:
            frames += 1
            m = int(p[6], 16)
            for z in range(6):
                if m & (1 << z):
                    conf_frames[z] += 1
    print(f"{frames} frames")
    for z in range(6):
        t = trig[z]
        if len(t) > 1:
            d = [((t[i] - t[i - 1]) & 0xFFFFFFFF) / 1000 for i in range(1, len(t))]
            d.sort()
            print(f"{ZONES[z]:4s} readings {len(t):6d}  interval median {d[len(d)//2]:6.1f} ms "
                  f"({1000/d[len(d)//2]:5.1f} Hz), max {d[-1]:6.1f} ms  "
                  f"obstacle in {100*conf_frames[z]/max(frames,1):5.2f} % of frames  {dict(results[z])}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest="cmd", required=True)
    s = sp.add_parser("log"); s.add_argument("--port", required=True); s.add_argument("--out", default="run.csv")
    s.add_argument("--seconds", type=float, default=0); s.set_defaults(f=cmd_log)
    s = sp.add_parser("cmd"); s.add_argument("--port", required=True); s.add_argument("--crc", action="store_true")
    s.add_argument("commands", nargs="+"); s.set_defaults(f=cmd_cmd)
    s = sp.add_parser("sweep"); s.add_argument("--port", required=True); s.add_argument("--zone", default="RL", choices=ZONES)
    s.add_argument("--frames", type=int, default=2000); s.add_argument("--mask", type=int, default=1)
    s.add_argument("--step", type=int, default=1, help="period step in units of 0.25 ms")
    s.add_argument("--modes", type=int, nargs="+", default=[1, 2, 3, 7, 5, 6, 0, 4]); s.add_argument("--out", default="t3.csv")
    s.set_defaults(f=cmd_sweep)
    s = sp.add_parser("analyze"); s.add_argument("file"); s.set_defaults(f=cmd_analyze)
    a = ap.parse_args(); a.f(a)


if __name__ == "__main__":
    main()
