#!/usr/bin/env python3
"""experiments/readme_scenarios.py - adds the scenario results to README.md.

The tables are made from data/summary_scenarios.csv, so every number is copied exactly.
Run once from the project root after experiments/analyze_scenarios.py:
        python3 experiments/readme_scenarios.py
"""
import sys

import pandas as pd

TITLES = {"calm": "Calm: Reykjavik (no alarms)",
          "delhi": "Frequent episodes: Delhi, from the start of the data",
          "hyderabad": "Occasional episodes: Hyderabad, from value 1728 (13 November)"}

INTRO = """
## Recorded-data scenarios

The three policies, and the two energy-aware ones again with event mode (`--events`), were run
on recorded PM2.5 data from three cities with an alarm limit of 50 ug/m3 (the start of the
"poor" band of the European hourly air quality scale), a 10000-unit battery, and one data
value per simulated second (one hour of data). 13 runs in all: `experiments/run_scenarios.sh`
runs them (four at a time; a check showed the results are identical to running them one by one),
and `python3 experiments/analyze_scenarios.py` makes the tables and the charts
`plots/scenario_lifetime.png`, `plots/scenario_delay.png` and `plots/scenario_tradeoff.png`.
An episode is a run of consecutive readings above the limit; the alert delay is the time from
the first alarm reading of an episode to the packet that carries it (simulated seconds, so
1 s is 1 hour of data).
"""

OUTRO = """
Observations:

- Calm scenario: the lifetimes (303, 334 and 367 s) are exactly those of the synthetic
  workload, so the data values do not change the energy model; only alarms can make the
  policies behave differently.
- Saving energy delays alerts. The adaptive policy lives longest but alerts slowest, and its
  longest delay is about 16 hours of data time in both cities.
- Event mode brings the delay back close to the baseline. For the adaptive policy it cuts the
  average delay by about 40% in Delhi and 47% in Hyderabad and the longest delay by about half,
  and it shortens the battery life by about 10% (it still beats the baseline). For the
  battery-aware policy it cuts the longest delay by 49 to 62% for about 4% less life.
- No deadline was missed in any run (see the Misses column).

Limitations: the data is modelled (archived CAMS forecasts), at 3-hourly steps and about 45 km
for these cities; one run per case; the new period of a task is applied at its next wake-up, so
event mode cannot wake a task that is in a long sleep; the alarm limit and the 12 s hold are not
tuned. Differences of about 1 s in alert delay depend on how an alarm lines up with the next
transmission slot and should not be over-read.

Data credit: Open-Meteo.com Air Quality API, based on Copernicus Atmosphere Monitoring Service
(CAMS) information.
"""


def fmt(v, digits=1):
    return "-" if pd.isna(v) else ("%d" % v if float(v) == int(v) else ("%.*f" % (digits, v)))


def table(part):
    lines = ["| Policy | Lifetime (s) | Jobs S / P / C / L | Misses | Episodes in data / seen / alerted | "
             "Alert delay avg / longest (s) | Energy saved in first 300 s |",
             "|---|---|---|---|---|---|---|"]
    for _, r in part.iterrows():
        lines.append("| %s | %s | %d / %d / %d / %d | %s | %s / %s / %s | %s / %s | %s%% |" % (
            r["Policy"], fmt(r["Lifetime (s)"]), r["Sensor jobs"], r["Processing jobs"], r["Communications"],
            r["Logging jobs"], fmt(r["Deadline misses"]), fmt(r["Episodes in the data"]),
            fmt(r["Episodes seen"]), fmt(r["Episodes alerted"]), fmt(r["Alert delay avg (s)"]),
            fmt(r["Alert delay max (s)"]), fmt(r["Saving vs baseline (%)"])))
    return "\n".join(lines)


def main():
    readme = open("README.md").read()
    if "## Recorded-data scenarios" in readme:
        print("README: scenario section already present - nothing added")
        return
    t = pd.read_csv("data/summary_scenarios.csv")
    parts = [INTRO]
    for key in ["calm", "delhi", "hyderabad"]:
        part = t[t["Scenario"] == key]
        parts.append("\n%s\n\n%s\n" % (TITLES[key], table(part)))
        print("\n%s\n%s" % (TITLES[key], table(part)))
    parts.append(OUTRO)
    with open("README.md", "a") as f:
        f.write("".join(parts))
    print("\nREADME: scenario section added")


if __name__ == "__main__":
    main()
