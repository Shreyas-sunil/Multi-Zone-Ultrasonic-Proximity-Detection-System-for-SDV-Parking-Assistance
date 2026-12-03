#!/usr/bin/env python3
"""
analyse.py - turns tools/results/*.csv (one row per Monte Carlo run, written by
tools/host_test/experiments) into tables with 95 % confidence intervals
(Student t over independent runs) and figures.

    python3 tools/analysis/analyse.py            # -> tools/results/SUMMARY.md, tools/results/figs/*.png

All numbers are SIMULATED (software in the loop on the firmware's own code).
"""
import os, sys
import numpy as np, pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from scipy import stats

HERE = os.path.dirname(os.path.abspath(__file__))
RES = os.path.join(HERE, "..", "results")
FIG = os.path.join(RES, "figs")
os.makedirs(FIG, exist_ok=True)

# fixed order and colour per method (colour follows the method in every figure)
ORDER = ["SEQ", "SEQ-M", "BASE", "RAND", "EERUF", "MofN", "CTCC", "CTCC-DA"]
LABEL = {"SEQ": "Sequential", "SEQ-M": "Sequential + median-3", "BASE": "Base paper adapted (chaotic only)",
         "RAND": "Random trigger [Singh 2020]", "EERUF": "EERUF [Borenstein 1995]", "MofN": "3-of-5 persistence",
         "CTCC": "CTCC v1 (previous)", "CTCC-DA": "CTCC-DA (proposed)"}
COL = {"SEQ": "#9c9c9c", "SEQ-M": "#666666", "BASE": "#f2a600", "RAND": "#ee7fac", "EERUF": "#6a4ce2",
       "MofN": "#00b894", "CTCC": "#f47230", "CTCC-DA": "#257de0", "CTCC-DA(KF)": "#008a17",
       "CTCC+equalised": "#008a17", "CTCC+uniform": "#00b894"}
MK = {"SEQ": "s", "SEQ-M": "D", "BASE": "^", "RAND": "v", "EERUF": "P", "MofN": "X", "CTCC": "o", "CTCC-DA": "o"}

plt.rcParams.update({"font.size": 9, "axes.spines.top": False, "axes.spines.right": False,
                     "axes.grid": True, "grid.color": "#e6e6e6", "grid.linewidth": 0.6,
                     "axes.edgecolor": "#666666", "lines.linewidth": 1.6, "legend.frameon": False,
                     "savefig.dpi": 200, "figure.dpi": 100})


def ci(x):
    x = np.asarray(x, float)
    x = x[~np.isnan(x)]
    n = len(x)
    if n == 0:
        return np.nan, np.nan
    if n == 1:
        return x.mean(), 0.0
    return x.mean(), stats.t.ppf(0.975, n - 1) * x.std(ddof=1) / np.sqrt(n)


def agg(df, by, col):
    rows = []
    for k, g in df.groupby(by):
        m, h = ci(g[col])
        rows.append((*(k if isinstance(k, tuple) else (k,)), m, h, len(g)))
    return pd.DataFrame(rows, columns=list(by) + ["mean", "ci", "n"])


def pct(m, h, d=2):
    return f"{100*m:.{d}f} ± {100*h:.{d}f}"


def load(name):
    p = os.path.join(RES, name + ".csv")
    return pd.read_csv(p) if os.path.exists(p) else None


md = ["# Simulated results (software in the loop)", "",
      "Every number below comes from `tools/host_test/experiments`, which runs the firmware's own "
      "`ctcc.c`, `ida.c` and `zone_fsm.c` on a PC against the HC-SR04 timing model in `simcore.c`. "
      "**All results are simulated, none are bench measurements.** Values are mean ± 95 % confidence "
      "half-width (Student t over independent runs; each run has its own interferer phase, chaotic seed and noise).", ""]

# ---------------------------------------------------------------- E1 sweep
d = load("sweep")
if d is not None:
    per = d.groupby(["method", "period_ms"]).ghost.mean().reset_index()
    fig, ax = plt.subplots(1, 2, figsize=(10, 3.6), gridspec_kw={"width_ratios": [2.2, 1]})
    for m in ORDER:
        s = per[per.method == m]
        ax[0].plot(s.period_ms, 100 * s.ghost, color=COL[m], lw=1.2 if m != "CTCC-DA" else 2, label=LABEL[m])
    ax[0].set_xlabel("Interferer period [ms]"); ax[0].set_ylabel("Ghost frames [%]")
    ax[0].set_title("(a) Empty zone, one periodic interferer at 1 m", loc="left")
    ax[0].legend(fontsize=7, ncol=2, loc="upper right")
    for m in ["CTCC", "CTCC+equalised", "CTCC+uniform", "CTCC-DA"]:
        s = per[per.method == m]
        ax[1].plot(s.period_ms, 100 * s.ghost, color=COL[m], lw=1.4, label=LABEL.get(m, m))
    ax[1].set_xlabel("Interferer period [ms]"); ax[1].set_ylabel("Ghost frames [%]")
    ax[1].set_title("(b) Enlarged: CTCC variants", loc="left"); ax[1].legend(fontsize=7)
    fig.tight_layout(); fig.savefig(os.path.join(FIG, "e1_period_sweep.png")); plt.close(fig)

    md += ["## E1. Ghost rate against interferer period (40 to 75 ms, 0.25 ms steps)", "",
           f"One periodic HC-SR04 at 1 m facing an empty zone; {d.run.nunique()} runs × 2,000 frames per period.", "",
           "| Method | Mean ghost frames [%] (95 % CI over runs) | Worst period [%] | at [ms] |", "|---|---|---|---|"]
    for m in ORDER + ["CTCC+equalised", "CTCC+uniform"]:
        s = d[d.method == m]
        if s.empty: continue
        runmean = s.groupby("run").ghost.mean()
        mm, hh = ci(runmean)
        pp = s.groupby("period_ms").ghost.mean()
        md.append(f"| {LABEL.get(m, m)} | {pct(mm, hh, 3)} | {100*pp.max():.2f} | {pp.idxmax():.2f} |")
    md.append("")

# ---------------------------------------------------------------- E2 number of interferers
d = load("nint")
if d is not None:
    fig, ax = plt.subplots(1, 2, figsize=(10, 3.4))
    for m in ORDER:
        for tgt, a, col in [(0, ax[0], "ghost"), (1, ax[1], "avail")]:
            s = agg(d[(d.method == m) & (d.target == tgt)], ["K"], col)
            a.errorbar(s.K, 100 * s["mean"], yerr=100 * s["ci"], color=COL[m], marker=MK[m], ms=4, capsize=2,
                       lw=1.2 if m != "CTCC-DA" else 2, label=LABEL[m])
    ax[0].set_title("(a) Empty zone: ghost frames", loc="left"); ax[0].set_ylabel("%"); ax[0].set_xlabel("Number of periodic interferers")
    ax[1].set_title("(b) Pole at 1.5 m: frames with a correct track", loc="left"); ax[1].set_ylabel("%"); ax[1].set_xlabel("Number of periodic interferers")
    for a in ax: a.set_xticks(range(0, 5))
    ax[1].legend(fontsize=7, loc="lower left")
    fig.tight_layout(); fig.savefig(os.path.join(FIG, "e2_interferer_count.png")); plt.close(fig)
    md += ["## E2. Number of interferers (periods 40 to 75 ms and distances 0.5 to 3 m drawn per run)", "",
           f"{d.run.nunique()} runs × 2,000 frames per cell. Ghost = empty zone; availability and wrong-distance = pole at 1.5 m.", "",
           "| Method | K | Ghost [%] | Availability [%] | Wrong distance [%] |", "|---|---|---|---|---|"]
    for m in ORDER:
        for K in sorted(d.K.unique()):
            g = d[(d.method == m) & (d.K == K)]
            md.append(f"| {LABEL[m]} | {K} | {pct(*ci(g[g.target==0].ghost))} | {pct(*ci(g[g.target==1].avail))} | {pct(*ci(g[g.target==1].wrong))} |")
    md.append("")

# ---------------------------------------------------------------- E3 types
d = load("types")
if d is not None:
    md += ["## E3. Interferer type (one interferer at 1 m)", "",
           "periodic; jittered = periodic ± 2 ms; random = interval uniform in 40 to 75 ms; ctcc_car = another car running paired chaotic slots.", "",
           "| Method | Type | Ghost [%] | Availability, pole at 1.5 m [%] |", "|---|---|---|---|"]
    for m in ORDER:
        for ty in ["periodic", "jittered", "random", "ctcc_car"]:
            g = d[(d.method == m) & (d.type == ty)]
            md.append(f"| {LABEL[m]} | {ty} | {pct(*ci(g[g.target==0].ghost))} | {pct(*ci(g[g.target==1].avail))} |")
    md.append("")

# ---------------------------------------------------------------- E4 detect
d = load("detect")
if d is not None:
    fig, ax = plt.subplots(1, 2, figsize=(10, 3.4))
    for m in ORDER:
        s = agg(d[(d.method == m) & (d.K == 2)], ["D"], "avail")
        ax[0].errorbar(s.D, 100 * s["mean"], yerr=100 * s["ci"], color=COL[m], marker=MK[m], ms=4, capsize=2, label=LABEL[m],
                       lw=1.2 if m != "CTCC-DA" else 2)
        dd = d[(d.method == m) & (d.K == 2) & (d.conf_delay >= 0)]
        s2 = agg(dd, ["D"], "conf_delay")
        ax[1].errorbar(s2.D, 1000 * s2["mean"], yerr=1000 * s2["ci"], color=COL[m], marker=MK[m], ms=4, capsize=2,
                       lw=1.2 if m != "CTCC-DA" else 2)
    ax[0].set_title("(a) Correct-track frames, 2 interferers", loc="left"); ax[0].set_xlabel("Pole distance [m]"); ax[0].set_ylabel("%")
    ax[1].set_title("(b) Time to first correct track, 2 interferers", loc="left"); ax[1].set_xlabel("Pole distance [m]"); ax[1].set_ylabel("ms")
    ax[0].legend(fontsize=7, loc="lower left")
    fig.tight_layout(); fig.savefig(os.path.join(FIG, "e4_detection_vs_distance.png")); plt.close(fig)
    md += ["## E4. Static pole at 0.5 to 2.4 m with 0, 1 or 2 interferers", "",
           "| Method | K | Availability [%] (mean over distances) | Confirmation delay [ms] (median over runs) | Never confirmed [% of runs] |", "|---|---|---|---|---|"]
    for m in ORDER:
        for K in [0, 1, 2]:
            g = d[(d.method == m) & (d.K == K)]
            cd = g.conf_delay[g.conf_delay >= 0]
            md.append(f"| {LABEL[m]} | {K} | {pct(*ci(g.avail))} | {1000*cd.median():.0f} | {100*(g.conf_delay<0).mean():.1f} |")
    md.append("")

# ---------------------------------------------------------------- E5 noise
d = load("noise")
if d is not None:
    fig, ax = plt.subplots(1, 2, figsize=(10, 3.4))
    for m in ORDER:
        s = agg(d[(d.method == m) & (d.pdrop == 0)], ["sigma"], "avail")
        ax[0].errorbar(1000 * s.sigma, 100 * s["mean"], yerr=100 * s["ci"], color=COL[m], marker=MK[m], ms=4, capsize=2,
                       lw=1.2 if m != "CTCC-DA" else 2, label=LABEL[m])
        s = agg(d[(d.method == m) & (d.sigma == 0.003)], ["pdrop"], "avail")
        ax[1].errorbar(100 * s.pdrop, 100 * s["mean"], yerr=100 * s["ci"], color=COL[m], marker=MK[m], ms=4, capsize=2,
                       lw=1.2 if m != "CTCC-DA" else 2)
    ax[0].set_xscale("log"); ax[0].set_xlabel("Range noise σ [mm]"); ax[0].set_ylabel("Correct-track frames [%]")
    ax[0].set_title("(a) Noise, no interferer, pole at 1.5 m", loc="left"); ax[0].legend(fontsize=7, loc="lower left")
    ax[1].set_xlabel("Missed echoes [%]"); ax[1].set_ylabel("Correct-track frames [%]"); ax[1].set_title("(b) Echo drop-out, σ = 3 mm", loc="left")
    fig.tight_layout(); fig.savefig(os.path.join(FIG, "e5_noise_dropout.png")); plt.close(fig)
    md += ["## E5. Range noise and echo drop-out (no interferer, pole at 1.5 m)", "",
           "| Method | σ = 1 mm | 3 mm | 8 mm | 12 mm | 20 mm | drop-out 30 % (σ 3 mm) |", "|---|---|---|---|---|---|---|"]
    for m in ORDER:
        row = [LABEL[m]]
        for sg in [0.001, 0.003, 0.008, 0.012, 0.020]:
            row.append(pct(*ci(d[(d.method == m) & (d.pdrop == 0) & (np.isclose(d.sigma, sg))].avail), 1))
        row.append(pct(*ci(d[(d.method == m) & (d.pdrop == 0.3) & (np.isclose(d.sigma, 0.003))].avail), 1))
        md.append("| " + " | ".join(row) + " |")
    md += ["", "Availability [%]. With the 2 cm consistency tolerance CTCC and CTCC-DA lose about 1 % of frames at σ = 20 mm "
           "(slower confirmation); `ec_m` is a run-time parameter and E8 shows the trade-off.", ""]

# ---------------------------------------------------------------- E6 moving
d = load("moving")
if d is not None:
    fig, ax = plt.subplots(1, 2, figsize=(10, 3.4))
    for i, prof in enumerate(["constant", "braking"]):
        for m in ORDER + ["CTCC-DA(KF)"]:
            if m in ("MofN",): continue
            g = d[(d.method == m) & (d.profile == prof) & (d.K == 0) & (d.ttc_rmse >= 0)]
            s = agg(g, ["v"], "ttc_rmse")
            ax[i].errorbar(s.v, 100 * s["mean"], yerr=100 * s["ci"], color=COL.get(m, "#000"), marker=MK.get(m, "o"), ms=4,
                           capsize=2, lw=1.2 if m != "CTCC-DA" else 2, label=LABEL.get(m, "CTCC-DA with Kalman tracker"))
        ax[i].set_yscale("log"); ax[i].set_xlabel("Approach speed [m/s]"); ax[i].set_ylabel("RMS TTC error [%]")
        ax[i].set_title(f"({'ab'[i]}) {prof} approach, no interferer", loc="left")
    ax[0].legend(fontsize=7)
    fig.tight_layout(); fig.savefig(os.path.join(FIG, "e6_ttc.png")); plt.close(fig)
    md += ["## E6. Approaching target from 2.4 m (constant speed, and braking at 0.6 m/s² to a quarter of the speed)", "",
           "TTC error is RMS relative error between 2.0 and 0.5 m while the track is within 10 cm of truth. "
           "STOP lateness = time the zone reaches STOP minus the ideal time (true TTC < 1 s or d < 0.3 m); negative = earlier. "
           "99 means STOP was never reached.", "",
           "| Method | Profile | v [m/s] | K | RMS TTC error [%] | STOP lateness [ms] | Availability [%] |", "|---|---|---|---|---|---|---|"]
    for m in ORDER + ["CTCC-DA(KF)"]:
        for prof in ["constant", "braking"]:
            for v in sorted(d.v.unique()):
                for K in [0, 1]:
                    g = d[(d.method == m) & (d.profile == prof) & (d.v == v) & (d.K == K)]
                    if g.empty: continue
                    t = g.ttc_rmse[g.ttc_rmse >= 0]
                    tt = pct(*ci(t), 1) if len(t) else "n/a"
                    sl = g.stop_late[g.stop_late < 50]
                    sls = (f"{1000*sl.median():.0f}" if len(sl) else "never") + ("" if len(sl) == len(g) else f" ({100*(1-len(sl)/len(g)):.0f} % never)")
                    md.append(f"| {LABEL.get(m, 'CTCC-DA, Kalman tracker')} | {prof} | {v} | {K} | {tt} | {sls} | {pct(*ci(g.avail), 1)} |")
    md.append("")

# ---------------------------------------------------------------- E7 ablation
d = load("ablation")
if d is not None:
    vars_ = list(dict.fromkeys(d.variant))
    fig, ax = plt.subplots(1, 2, figsize=(10, 3.6), sharey=True)
    y = np.arange(len(vars_))
    for j, (tgt, col, ttl) in enumerate([(1, "avail", "(a) Correct-track frames, 3 interferers [%]"), (0, "ghost", "(b) Ghost frames, 3 interferers [%]")]):
        ms, hs = [], []
        for v in vars_:
            m, h = ci(d[(d.variant == v) & (d.K == 3) & (d.target == tgt)][col]); ms.append(100 * m); hs.append(100 * h)
        ax[j].barh(y, ms, xerr=hs, color=["#257de0" if v == "full CTCC-DA" else "#9c9c9c" for v in vars_], height=0.6, capsize=2)
        ax[j].set_title(ttl, loc="left")
        if tgt == 1: ax[j].set_xlim(min(ms) - 5, 100.5)
    ax[0].set_yticks(y); ax[0].set_yticklabels(vars_); ax[0].invert_yaxis()
    fig.tight_layout(); fig.savefig(os.path.join(FIG, "e7_ablation.png")); plt.close(fig)
    md += ["## E7. Ablation of CTCC-DA (one component removed or replaced at a time)", "",
           "| Variant | K | Ghost [%] | Availability [%] | Wrong distance [%] | Sensor triggers per 2,000 frames, empty zone |", "|---|---|---|---|---|---|"]
    for v in vars_:
        for K in sorted(d.K.unique()):
            g = d[(d.variant == v) & (d.K == K)]
            md.append(f"| {v} | {K} | {pct(*ci(g[g.target==0].ghost))} | {pct(*ci(g[g.target==1].avail))} | {pct(*ci(g[g.target==1].wrong))} | {g[g.target==0].readings.mean():.0f} |")
    md.append("")

# ---------------------------------------------------------------- E8 ROC
d = load("roc")
if d is not None:
    fig, ax = plt.subplots(figsize=(5.2, 3.6))
    md += ["## E8. Threshold trade-off (2 interferers, σ = 8 mm)", "",
           "Each method's own tolerance is swept (CTCC: e_c; EERUF: agreement tolerance; M-of-N: cluster tolerance). "
           "Miss = 1 − availability for a pole at 1.5 m.", "", "| Method | Value [m] | Ghost [%] | Miss [%] |", "|---|---|---|---|"]
    for m in ["EERUF", "MofN", "CTCC", "CTCC-DA"]:
        g = d[d.method == m]
        xs, ys = [], []
        for v in sorted(g.value.unique()):
            gh = ci(g[(g.value == v) & (g.target == 0)].ghost); av = ci(g[(g.value == v) & (g.target == 1)].avail)
            xs.append(100 * (1 - av[0])); ys.append(100 * gh[0])
            md.append(f"| {LABEL[m]} | {v} | {pct(*gh)} | {pct(1-av[0], av[1])} |")
        ax.plot(xs, np.maximum(ys, 1e-3), color=COL[m], marker=MK[m], ms=4, label=LABEL[m], lw=1.2 if m != "CTCC-DA" else 2)
    ax.set_xscale("symlog", linthresh=1); ax.set_yscale("log")
    ax.set_xlabel("Missed frames, pole at 1.5 m [%]"); ax.set_ylabel("Ghost frames, empty zone [%] (floor 0.001)")
    ax.set_title("Ghost against miss as each tolerance is swept", loc="left"); ax.legend(fontsize=7)
    fig.tight_layout(); fig.savefig(os.path.join(FIG, "e8_tradeoff.png")); plt.close(fig)
    md.append("")

# ---------------------------------------------------------------- E9 offsets
d = load("offsets")
if d is not None:
    fig, ax = plt.subplots(figsize=(5.2, 3.2))
    for gname, col in [("logistic", "#f47230"), ("equalised", "#257de0"), ("uniform_prng", "#00b894")]:
        h = d[(d.generator == gname) & (d.stat == "hist")]
        ax.step((h.bin + 0.5) / 20, h.value, where="mid", color=col, label=gname.replace("_", " "))
    ax.set_xlabel("Offset / J"); ax.set_ylabel("Density"); ax.set_title("Trigger-offset distribution (200,000 draws)", loc="left"); ax.legend(fontsize=7)
    fig.tight_layout(); fig.savefig(os.path.join(FIG, "e9_offsets.png")); plt.close(fig)
    md += ["## E9. Trigger-offset generators (200,000 draws)", "", "| Generator | KS distance from uniform | Lag-1 autocorrelation |", "|---|---|---|"]
    for gname in d.generator.unique():
        ks = d[(d.generator == gname) & (d.stat == "ks")].value.iloc[0]; l1 = d[(d.generator == gname) & (d.stat == "lag1")].value.iloc[0]
        md.append(f"| {gname} | {ks:.3f} | {l1:+.3f} |")
    md.append("")

# ---------------------------------------------------------------- E10 interferer distance
d = load("dist")
if d is not None:
    md += ["## E10. Interferer distance (one periodic interferer, pole at 1.5 m)", "",
           "| Method | " + " | ".join(f"{x} m" for x in sorted(d.intf_dist.unique())) + " |", "|---|" + "---|" * d.intf_dist.nunique()]
    for m in ORDER:
        md.append(f"| {LABEL[m]} | " + " | ".join(pct(*ci(d[(d.method == m) & (d.intf_dist == x)].avail), 1) for x in sorted(d.intf_dist.unique())) + " |")
    md += ["", "Availability [%]. A pulse from an interferer closer than the target arrives first and masks the echo.", ""]

# ---------------------------------------------------------------- E11 two cars
d = load("twocar")
if d is not None:
    md += ["## E11. Two cars that both run the firmware (symmetric coexistence)", "",
           "Each car has one empty zone that hears the other car's trigger pulse; clocks drift apart by 800 ppm; 3,000 slots per run.", "",
           "| Variant | Distance [m] | Ghost slots [%] | Triggers with the other car's pulse in range [%] | IDA lock held [%] | Offsets held by the yield rule [%] |", "|---|---|---|---|---|---|"]
    for v in d.variant.unique():
        for dm in sorted(d.dist_m.unique()):
            g = d[(d.variant == v) & (d.dist_m == dm)]
            md.append(f"| {v} | {dm} | {pct(*ci(g.ghost))} | {pct(*ci(g.hit))} | {100 * g.lock_frac.mean():.1f} | {100 * g.yield_frac.mean():.2f} |")
    md += ["", "Two chaotic-trigger cars leave no periodic pattern to learn, so IDA seldom locks and the yield rule seldom fires: "
           "CTCC-DA and CTCC v1 give the same ghost rate here, with or without the rule (**SIMULATED**). "
           "The rule only matters once a lock exists, which is why it is off by default (`yield_p = 1`).", ""]

# ---------------------------------------------------------------- resources (written by tools/host_test/Makefile 'resources')
p = os.path.join(RES, "resources.md")
if os.path.exists(p):
    md += [open(p).read(), ""]

open(os.path.join(RES, "SUMMARY.md"), "w").write("\n".join(md))
print("wrote", os.path.join(RES, "SUMMARY.md"), "and", len(os.listdir(FIG)), "figures")
