#!/bin/bash
# demo.sh - live demonstration of EcoRTOS (Milestone 8)
#
# 1. Shows the simulated battery draining and the system changing mode.
# 2. Runs the other two policies on the same battery and compares the three.
#
# Usage:  ./demo.sh [battery units]      (default 1500; the full experiments use 10000)
BATTERY="${1:-1500}"
cd "$(dirname "$0")" || exit 1
make -s || exit 1
OUT="$(mktemp -d)"

echo "=== 1. Live view: battery-aware policy, battery of $BATTERY units ==="
./build/ecortos --policy battery_aware --battery "$BATTERY" --demo | tee "$OUT/battery_aware.txt" \
  | grep --line-buffered '^DEMO ' | sed -u 's/^DEMO //'

echo
echo "=== 2. Running the other two policies on the same battery ==="
for p in baseline adaptive; do
  echo "    $p ..."
  ./build/ecortos --policy "$p" --battery "$BATTERY" > "$OUT/$p.txt"
done

field() { grep "^$2" "$1" | sed 's/^[^:]*: *//'; }

echo
echo "=== 3. Comparison (same battery, same workload) ==="
printf "%-15s %-10s %-17s %-22s %s\n" "Policy" "Lifetime" "Energy used" "Jobs S / P / C / L" "Deadline misses"
for p in baseline battery_aware adaptive; do
  f="$OUT/$p.txt"
  printf "%-15s %-10s %-17s %-22s %s\n" "$p" "$(field "$f" 'Simulated time')" \
         "$(field "$f" 'Energy consumed')" "$(field "$f" 'Jobs')" "$(field "$f" 'Deadline misses')"
done

base="$(field "$OUT/baseline.txt" 'Simulated time' | awk '{print $1}')"
echo
for p in battery_aware adaptive; do
  life="$(field "$OUT/$p.txt" 'Simulated time' | awk '{print $1}')"
  awk -v p="$p" -v l="$life" -v b="$base" 'BEGIN { printf "Lifetime of %-14s vs baseline: %+.0f%%\n", p, 100 * (l - b) / b }'
done

echo
echo "Full-size results (10000-unit battery): data/summary_same_duration.csv, data/summary_full_run.csv"
echo "and the charts in plots/ (battery.png, energy.png, jobs.png)."
