#!/usr/bin/env python3
"""experiments/prepare_data.py - turns an Open-Meteo CSV download into a clean list of values.

Usage:   python3 experiments/prepare_data.py data/real/delhi_raw.csv data/real/delhi_pm25.txt
Output:  one value per line (hourly PM2.5 in ug/m3). A missing hour is filled with the previous value.
"""
import csv
import sys

THRESHOLD = 35.5      # ug/m3, only used for the summary printed below


def main(src, dst):
    with open(src, encoding="utf-8") as f:
        rows = list(csv.reader(f))

    # The download starts with a few lines of location information; the data follows the
    # header line that begins with "time".
    start = next((i for i, r in enumerate(rows) if r and r[0].strip() == "time"), None)
    if start is None:
        sys.exit("No 'time' header line found in %s. Is it an Open-Meteo CSV download?" % src)

    values, last, filled = [], None, 0
    for r in rows[start + 1:]:
        if len(r) < 2:
            continue
        try:
            v = float(r[1])
        except ValueError:
            if last is None:
                continue
            v, filled = last, filled + 1
        values.append(v)
        last = v

    if not values:
        sys.exit("No data rows found in %s" % src)

    with open(dst, "w", encoding="utf-8") as f:
        for v in values:
            f.write("%.1f\n" % v)

    above = sum(1 for v in values if v > THRESHOLD)
    print("%s: %d hourly values, min %.1f, mean %.1f, max %.1f, %d above %.1f (%.0f%%), %d filled"
          % (dst, len(values), min(values), sum(values) / len(values), max(values),
             above, THRESHOLD, 100.0 * above / len(values), filled))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: python3 experiments/prepare_data.py raw.csv clean.txt")
    main(sys.argv[1], sys.argv[2])
