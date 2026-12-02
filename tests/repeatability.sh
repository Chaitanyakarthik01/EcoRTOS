#!/bin/bash
# tests/repeatability.sh - does the same run give the same result every time?
#
# Runs each policy RUNS times on the same (small) battery and compares lifetime, energy
# and job counts. The workload and the energy model are deterministic, so the results
# should be identical or differ only by a second or so.
#
# Usage:  tests/repeatability.sh [battery units] [runs per policy]     (default 1000 and 3)
BATTERY="${1:-1000}"
RUNS="${2:-3}"
cd "$(dirname "$0")/.." || exit 1
make -s || exit 1
OUT="$(mktemp -d)"

field() { grep "^$2" "$1" | sed 's/^[^:]*: *//'; }

echo "Repeatability: $RUNS runs per policy, battery of $BATTERY units"
echo
printf "%-15s %-26s %-30s %s\n" "Policy" "Lifetime (s)" "Jobs S / P / C / L" "Result"
for p in baseline battery_aware adaptive; do
  lifes=""; jobs=""; energies=""
  for i in $(seq 1 "$RUNS"); do
    f="$OUT/$p-$i.txt"
    ./build/ecortos --policy "$p" --battery "$BATTERY" > "$f"
    lifes="$lifes $(field "$f" 'Simulated time' | awk '{print $1}')"
    jobs="$jobs|$(field "$f" 'Jobs')"
    energies="$energies $(field "$f" 'Energy consumed' | awk '{print $1}')"
  done
  n_life=$(echo $lifes | tr ' ' '\n' | sort -u | wc -l)
  n_jobs=$(echo "$jobs" | tr '|' '\n' | sed '/^$/d' | sort -u | wc -l)
  if [ "$n_life" -eq 1 ] && [ "$n_jobs" -eq 1 ]; then result="identical"; else result="differs"; fi
  first_jobs=$(echo "$jobs" | tr '|' '\n' | sed '/^$/d' | head -1)
  printf "%-15s %-26s %-30s %s\n" "$p" "$(echo $lifes)" "$first_jobs" "$result"
  if [ "$result" = "differs" ]; then
    echo "   energy per run: $(echo $energies)"
    echo "   jobs per run:   $(echo "$jobs" | tr '|' ';' | sed 's/^;//')"
  fi
done
