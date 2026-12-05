#!/usr/bin/env python3
"""experiments/explore_data.py - how often does the air-quality data cross the alarm limit,
and how many of those episodes would a node miss by reading less often?

An episode is a run of consecutive hours above the limit. A node that reads every k hours
sees an episode only if one of its readings falls inside it.

Usage:  python3 experiments/explore_data.py [limit] [window]      (defaults: 35.5 and 370)
"""
import sys

CITIES = ["delhi", "hyderabad", "reykjavik"]
READ_EVERY = [1, 2, 5, 10]      # hours between readings (1 = baseline Sensor, 10 = slowest)
RISE = 20.0                     # a "sudden rise" is an increase of at least this much in one hour


def load(city):
    with open("data/real/%s_pm25.txt" % city) as f:
        return [float(x) for x in f.read().split()]


def episodes(values, limit):
    """(first hour, last hour) of every run of consecutive values above the limit."""
    found, start = [], None
    for i, v in enumerate(values):
        if v > limit and start is None:
            start = i
        elif v <= limit and start is not None:
            found.append((start, i - 1))
            start = None
    if start is not None:
        found.append((start, len(values) - 1))
    return found


def seen(first, last, k):
    """True if a reading at hours 0, k, 2k, ... falls inside hours first..last."""
    return ((first + k - 1) // k) * k <= last


def report(title, values, limit):
    eps = episodes(values, limit)
    above = sum(1 for v in values if v > limit)
    rises = sum(1 for a, b in zip(values, values[1:]) if b - a >= RISE)
    longest = max((e - s + 1 for s, e in eps), default=0)
    detect = ["%9s" % ("-" if not eps else "%.0f%%" % (100.0 * sum(seen(s, e, k) for s, e in eps) / len(eps)))
              for k in READ_EVERY]
    print("%-24s %5d %6d %9d %8d %6d %s" % (title, len(values), above, len(eps), longest, rises,
                                            " ".join(detect)))


def main():
    limit = float(sys.argv[1]) if len(sys.argv) > 1 else 35.5
    window = int(sys.argv[2]) if len(sys.argv) > 2 else 370
    print("Alarm limit %.1f ug/m3; a sudden rise is +%.0f or more in one hour" % (limit, RISE))
    print("Detected = share of alarm episodes in which at least one reading falls\n")
    print("%-24s %5s %6s %9s %8s %6s %s" % ("City / data", "hours", "above", "episodes", "longest",
          "rises", " ".join("%9s" % ("every %dh" % k) for k in READ_EVERY)))
    for city in CITIES:
        values = load(city)
        report("%s, first %d h" % (city, window), values[:window], limit)
        report("%s, all %d h" % (city, len(values)), values, limit)


if __name__ == "__main__":
    main()
