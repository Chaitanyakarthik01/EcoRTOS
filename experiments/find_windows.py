#!/usr/bin/env python3
"""experiments/find_windows.py - find the stretches of data that make good scenarios.

A run replays about 370 hours of data. This looks at every window of that length (starting
once a day) and lists the ones with the most alarm episodes, together with how many of those
episodes a node would still see if it read only every 2, 5 or 10 hours.

Usage:  python3 experiments/find_windows.py [city] [limit] [window]
        (defaults: all cities, limit 50, window 370)
"""
import sys
from datetime import datetime, timedelta

sys.path.insert(0, "experiments")
from explore_data import episodes, load, seen        # reuse the helpers

START = datetime(2026, 9, 2)        # the first value of every file is 2 September 2026, 00:00 GMT
STEP = 24                           # test one window per day


def window_row(values, offset, window, limit):
    part = values[offset:offset + window]
    eps = episodes(part, limit)
    detect = ["-" if not eps else "%3.0f%%" % (100.0 * sum(seen(s, e, k) for s, e in eps) / len(eps))
              for k in (2, 5, 10)]
    return (len(eps), sum(1 for v in part if v > limit), max((e - s + 1 for s, e in eps), default=0), detect)


def main():
    cities = [sys.argv[1]] if len(sys.argv) > 1 else ["delhi", "hyderabad", "reykjavik"]
    limit = float(sys.argv[2]) if len(sys.argv) > 2 else 50.0
    window = int(sys.argv[3]) if len(sys.argv) > 3 else 370
    for city in cities:
        values = load(city)
        rows = []
        for offset in range(0, len(values) - window + 1, STEP):
            n_eps, above, longest, detect = window_row(values, offset, window, limit)
            rows.append((n_eps, above, offset, longest, detect))
        rows.sort(key=lambda r: (-r[0], -r[1]))
        print("\n%s, limit %.1f, windows of %d hours: the 5 windows with the most alarm episodes" % (city, limit, window))
        print("%7s  %-11s %9s %6s %8s   seen if read every 2h / 5h / 10h" % ("offset", "starts", "episodes", "above", "longest"))
        for n_eps, above, offset, longest, detect in rows[:5]:
            print("%7d  %-11s %9d %6d %8d   %s" % (offset, (START + timedelta(hours=offset)).strftime("%d %b"),
                                                  n_eps, above, longest, " / ".join(detect)))


if __name__ == "__main__":
    main()
