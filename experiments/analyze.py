#!/usr/bin/env python3
"""experiments/analyze.py - compares the three policies from their CSV files.

Reads   data/baseline.csv, data/battery_aware.csv, data/adaptive.csv
Writes  data/summary_same_duration.csv, data/summary_full_run.csv
        plots/battery.png, plots/energy.png, plots/cpu.png, plots/deadlines.png, plots/jobs.png

Run from the project root:   python3 experiments/analyze.py
"""
import os
import sys

import matplotlib
matplotlib.use("Agg")            # draw to files; no display needed in WSL
import matplotlib.pyplot as plt
import pandas as pd

DATA, PLOTS = "data", "plots"
RUNS = [("Baseline", "baseline.csv", "#6b7280"),
        ("Battery-aware", "battery_aware.csv", "#2563eb"),
        ("Adaptive", "adaptive.csv", "#16a34a")]
JOBS = ["sensor_jobs", "processing_jobs", "communication_jobs", "logging_jobs"]
TASKS = ["Sensor", "Processing", "Communication", "Logging"]
COSTS_MS = [20, 80, 150, 80]     # job costs from include/app_config.h (Sensor, Processing, Communication, Logging)
COMPARE_AT_S = 300               # common duration; lowered automatically if a run is shorter


def load():
    runs = {}
    for name, fname, _ in RUNS:
        path = os.path.join(DATA, fname)
        if not os.path.exists(path):
            sys.exit("Missing %s - run that experiment first." % path)
        df = pd.read_csv(path)
        df["total_jobs"] = df[JOBS].sum(axis=1)
        # CPU utilization from the declared job costs and simulated time: it does not depend on
        # the speed of the computer or on how fast the simulated clock ran in that run.
        busy_ms = df[JOBS].mul(COSTS_MS, axis=1).sum(axis=1)
        df["cpu_model_pct"] = 100.0 * busy_ms / (df["time_s"].replace(0, float("nan")) * 1000.0)
        runs[name] = df
    return runs


def row_at(df, t):
    """The last logged row at or before time t."""
    return df[df["time_s"] <= t].iloc[-1]


def summarise(runs, t):
    """One row per policy, measured at time t (use t=None for the whole run)."""
    base_energy = row_at(runs["Baseline"], t if t else 1e9)["energy_consumed"]
    rows = []
    for name, _, _ in RUNS:
        df = runs[name]
        r = row_at(df, t) if t else df.iloc[-1]
        total = r["total_jobs"]
        rows.append({
            "Policy": name,
            "Time (s)": r["time_s"],
            "Energy consumed": r["energy_consumed"],
            "Battery remaining (%)": r["battery_pct"],
            "Energy saving vs baseline (%)": 100.0 * (base_energy - r["energy_consumed"]) / base_energy,
            "Sensor jobs": int(r["sensor_jobs"]),
            "Processing jobs": int(r["processing_jobs"]),
            "Communications": int(r["communication_jobs"]),
            "Logging jobs": int(r["logging_jobs"]),
            "All jobs": int(total),
            "Deadline misses": int(r["deadline_misses"]),
            "Deadline miss rate (%)": 100.0 * r["deadline_misses"] / total if total else 0.0,
            "CPU utilization, model (%)": r["cpu_model_pct"],
            "CPU utilization, measured (%)": r["cpu_total_pct"],
        })
    return pd.DataFrame(rows)


def show(title, table):
    print("\n" + title)
    print("-" * len(title))
    print(table.round(2).T.to_string())


def line_plot(runs, column, ylabel, title, fname, marks=None, start=0):
    fig, ax = plt.subplots(figsize=(8, 4.5))
    for name, _, colour in RUNS:
        df = runs[name]
        df = df[df["time_s"] >= start]
        ax.plot(df["time_s"], df[column], label=name, color=colour, linewidth=2)
    for level in (marks or []):
        ax.axhline(level, color="#9ca3af", linestyle=":", linewidth=1)
    ax.set_xlabel("Simulated time (s)")
    ax.set_ylabel(ylabel)
    ax.set_title(title)
    ax.grid(alpha=0.3)
    ax.legend()
    fig.tight_layout()
    fig.savefig(os.path.join(PLOTS, fname), dpi=150)
    plt.close(fig)


def bar_plots(runs):
    # Deadline misses over the whole run
    fig, ax = plt.subplots(figsize=(6, 4))
    names = [n for n, _, _ in RUNS]
    misses = [int(runs[n]["deadline_misses"].iloc[-1]) for n in names]
    bars = ax.bar(names, misses, color=[c for _, _, c in RUNS])
    for b, m in zip(bars, misses):
        ax.text(b.get_x() + b.get_width() / 2, m, str(m), ha="center", va="bottom")
    ax.set_ylabel("Deadline misses (whole run)")
    ax.set_title("Deadline misses")
    ax.set_ylim(0, max(1, max(misses)) * 1.3)
    fig.tight_layout()
    fig.savefig(os.path.join(PLOTS, "deadlines.png"), dpi=150)
    plt.close(fig)

    # Jobs completed per task over the whole run
    fig, ax = plt.subplots(figsize=(8, 4.5))
    width = 0.26
    for k, (name, _, colour) in enumerate(RUNS):
        counts = [int(runs[name][c].iloc[-1]) for c in JOBS]
        xs = [i + (k - 1) * width for i in range(len(TASKS))]
        bars = ax.bar(xs, counts, width, label=name, color=colour)
        for b, v in zip(bars, counts):
            ax.text(b.get_x() + b.get_width() / 2, v, str(v), ha="center", va="bottom", fontsize=8)
    ax.set_xticks(range(len(TASKS)))
    ax.set_xticklabels(TASKS)
    ax.set_ylabel("Jobs completed (whole run)")
    ax.set_title("Work done by each task until the battery was empty")
    ax.legend()
    fig.tight_layout()
    fig.savefig(os.path.join(PLOTS, "jobs.png"), dpi=150)
    plt.close(fig)


def main():
    os.makedirs(PLOTS, exist_ok=True)
    runs = load()

    common = min(COMPARE_AT_S, min(df["time_s"].iloc[-1] for df in runs.values()))
    same = summarise(runs, common)
    full = summarise(runs, None).drop(columns=["Energy saving vs baseline (%)"])
    # (every run ends with an empty battery, so the whole-run energy is the same for all policies)
    same.to_csv(os.path.join(DATA, "summary_same_duration.csv"), index=False)
    full.to_csv(os.path.join(DATA, "summary_full_run.csv"), index=False)

    show("Same duration: first %d s of every run" % common, same.set_index("Policy"))
    show("Whole run: until the battery was empty", full.set_index("Policy"))

    line_plot(runs, "battery_pct", "Battery remaining (%)", "Battery level over time",
              "battery.png", marks=[60, 30, 10])
    line_plot(runs, "energy_consumed", "Energy consumed (units)", "Cumulative energy consumed",
              "energy.png")
    line_plot(runs, "cpu_model_pct", "CPU utilization (%)",
              "CPU utilization (from job costs and simulated time, average since start)",
              "cpu.png", start=20)
    bar_plots(runs)
    print("\nWrote 5 plots to %s/ and 2 summary tables to %s/" % (PLOTS, DATA))


if __name__ == "__main__":
    main()
