#!/usr/bin/env python3
"""experiments/analyze_scenarios.py - compares the policies on the recorded-data scenarios.

Reads   experiments/scenarios/*.txt (console output of each run), data/scenarios/*.csv,
        and the data files in data/real/
Writes  data/summary_scenarios.csv
        plots/scenario_lifetime.png, plots/scenario_delay.png, plots/scenario_tradeoff.png

Run from the project root, after experiments/run_scenarios.sh has finished:
        python3 experiments/analyze_scenarios.py
"""
import os
import re
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd

sys.path.insert(0, "experiments")
from explore_data import episodes, load          # reuse the helpers

SCENARIOS = [("calm", "Calm (Reykjavik)", "reykjavik", 0),
             ("delhi", "Frequent episodes (Delhi)", "delhi", 0),
             ("hyderabad", "Occasional episodes (Hyderabad)", "hyderabad", 1728)]
POLICIES = [("baseline", "Baseline", "#6b7280"),
            ("battery_aware", "Battery-aware", "#2563eb"),
            ("battery_aware_events", "Battery-aware + events", "#93c5fd"),
            ("adaptive", "Adaptive", "#16a34a"),
            ("adaptive_events", "Adaptive + events", "#86efac")]
LIMIT = 50.0           # alarm limit used in every run (ug/m3)
COMPARE_AT_S = 300     # common duration for the energy comparison


def parse(path):
    """Read the numbers from the summary at the end of a run's console output."""
    text = open(path).read()

    def find(pattern, cast=float):
        m = re.search(pattern, text, re.M)
        return cast(m.group(1)) if m else None

    jobs = re.search(r"^Jobs.*?:\s*(\d+) / (\d+) / (\d+) / (\d+)", text, re.M)
    return {"lifetime": find(r"^Simulated time\s*:\s*([\d.]+)"),
            "jobs": [int(x) for x in jobs.groups()] if jobs else [0, 0, 0, 0],
            "misses": find(r"^Deadline misses\s*:\s*(\d+)", int),
            "seen": find(r"^Alarm episodes\s*:\s*(\d+)", int),
            "alerted": find(r"^Episodes alerted\s*:\s*(\d+)", int),
            "delay_avg": find(r"^Alert delay\s*:\s*average ([\d.]+) s"),
            "delay_max": find(r"longest ([\d.]+) s")}


def build_rows():
    rows = []
    for key, title, city, offset in SCENARIOS:
        values = load(city)
        for label, name, _ in POLICIES:
            txt = "experiments/scenarios/%s_%s.txt" % (key, label)
            csv = "data/scenarios/%s_%s.csv" % (key, label)
            if not (os.path.exists(txt) and os.path.exists(csv)):
                continue
            r = parse(txt)
            df = pd.read_csv(csv)
            at = df[df["time_s"] <= COMPARE_AT_S].iloc[-1]
            window = values[offset:offset + int(r["lifetime"])]       # the data this run covered
            truth = len(episodes(window, LIMIT))
            rows.append({"Scenario": key, "Policy": name, "Lifetime (s)": r["lifetime"],
                         "Sensor jobs": r["jobs"][0], "Processing jobs": r["jobs"][1],
                         "Communications": r["jobs"][2], "Logging jobs": r["jobs"][3],
                         "All jobs": sum(r["jobs"]), "Deadline misses": r["misses"],
                         "Episodes in the data": truth, "Episodes seen": r["seen"],
                         "Episodes alerted": r["alerted"],
                         "Alert delay avg (s)": r["delay_avg"], "Alert delay max (s)": r["delay_max"],
                         "Energy in first 300 s": at["energy_consumed"], "_label": label})
    table = pd.DataFrame(rows)
    # energy saving over the same duration, relative to the baseline of the same scenario
    base = table[table["_label"] == "baseline"].set_index("Scenario")["Energy in first 300 s"]
    table["Saving vs baseline (%)"] = [100.0 * (base[s] - e) / base[s]
                                       for s, e in zip(table["Scenario"], table["Energy in first 300 s"])]
    return table


def grouped_bars(table, column, ylabel, title, fname, scenarios):
    fig, ax = plt.subplots(figsize=(9, 4.8))
    width = 0.16
    for k, (label, name, colour) in enumerate(POLICIES):
        xs, ys = [], []
        for i, (key, _, _, _) in enumerate(scenarios):
            sel = table[(table["Scenario"] == key) & (table["_label"] == label)]
            if len(sel):
                xs.append(i + (k - 2) * width)
                ys.append(float(sel[column].iloc[0]))
        bars = ax.bar(xs, ys, width, label=name, color=colour)
        for b, v in zip(bars, ys):
            ax.text(b.get_x() + b.get_width() / 2, v, "%.0f" % v if v >= 20 else "%.1f" % v,
                    ha="center", va="bottom", fontsize=7)
    ax.set_xticks(range(len(scenarios)))
    ax.set_xticklabels([t for _, t, _, _ in scenarios])
    ax.set_ylabel(ylabel)
    ax.set_title(title)
    ax.set_ylim(0, ax.get_ylim()[1] * 1.15)      # room for the legend above the bars
    ax.legend(fontsize=8, ncol=5, loc="upper center")
    fig.tight_layout()
    fig.savefig(os.path.join("plots", fname), dpi=150)
    plt.close(fig)


def tradeoff(table):
    fig, axes = plt.subplots(1, 2, figsize=(10, 4.5), sharey=True)
    for ax, (key, title, _, _) in zip(axes, SCENARIOS[1:]):
        for label, name, colour in POLICIES:
            sel = table[(table["Scenario"] == key) & (table["_label"] == label)]
            if len(sel):
                ax.scatter(sel["Lifetime (s)"], sel["Alert delay avg (s)"], s=90, color=colour,
                           edgecolor="black", label=name)
        ax.set_title(title)
        ax.set_xlabel("Battery lifetime (s)")
        ax.grid(alpha=0.3)
    axes[0].set_ylabel("Average alert delay (simulated s)")
    axes[1].legend(fontsize=8)
    fig.suptitle("Longer battery life or faster alerts: the trade-off")
    fig.tight_layout()
    fig.savefig("plots/scenario_tradeoff.png", dpi=150)
    plt.close(fig)


def main():
    os.makedirs("plots", exist_ok=True)
    table = build_rows()
    out = table.drop(columns=["_label"])
    out.to_csv("data/summary_scenarios.csv", index=False)
    for key, title, _, _ in SCENARIOS:
        part = out[out["Scenario"] == key].drop(columns=["Scenario"]).set_index("Policy")
        print("\n%s" % title)
        print("-" * len(title))
        print(part.round(1).T.to_string())
    grouped_bars(table, "Lifetime (s)", "Battery lifetime (simulated s)", "Battery lifetime by policy and scenario",
                 "scenario_lifetime.png", SCENARIOS)
    grouped_bars(table, "Alert delay avg (s)", "Average alert delay (simulated s)",
                 "Average delay from the start of an alarm episode to the first alert",
                 "scenario_delay.png", SCENARIOS[1:])
    tradeoff(table)
    print("\nWrote data/summary_scenarios.csv and 3 plots in plots/")


if __name__ == "__main__":
    main()
