#!/bin/bash
# experiments/run_scenarios.sh - runs every policy on every scenario, several runs at a time.
#
# Scenarios (alarm limit 50 ug/m3 for all):
#   calm       Reykjavik, from the start of the data   (no alarms)
#   delhi      Delhi, from the start of the data       (frequent alarm episodes)
#   hyderabad  Hyderabad, from value number 1728       (occasional alarm episodes)
# Policies: baseline, battery_aware, adaptive; and, where alarms exist, the two energy-aware
# policies again with event mode (--events).
#
# Usage:   experiments/run_scenarios.sh [runs at a time]            (default 4)
#          EXTRA="--battery 400" experiments/run_scenarios.sh 4     (a quick test with a small battery)
# Output:  data/scenarios/<scenario>_<policy>.csv and experiments/scenarios/<scenario>_<policy>.txt
cd "$(dirname "$0")/.." || exit 1
make -s || exit 1
PARALLEL="${1:-4}"
export LIMIT=50
export EXTRA="${EXTRA:-}"
mkdir -p data/scenarios experiments/scenarios

one_run() {   # scenario file offset label policy [extra option]
    scenario="$1"; file="$2"; offset="$3"; label="$4"; policy="$5"; more="$6"
    out="experiments/scenarios/${scenario}_${label}.txt"
    ./build/ecortos --policy "$policy" $more $EXTRA --data "$file" --offset "$offset" --alarm "$LIMIT" \
        --csv "data/scenarios/${scenario}_${label}.csv" > "$out"
    echo "finished: ${scenario} / ${label}  (lifetime $(grep '^Simulated time' "$out" | sed 's/^[^:]*: *//'))"
}
export -f one_run

{
  for s in "calm data/real/reykjavik_pm25.txt 0" "delhi data/real/delhi_pm25.txt 0" "hyderabad data/real/hyderabad_pm25.txt 1728"; do
    set -- $s
    echo "$1 $2 $3 baseline baseline"
    echo "$1 $2 $3 battery_aware battery_aware"
    echo "$1 $2 $3 adaptive adaptive"
    if [ "$1" != "calm" ]; then
      echo "$1 $2 $3 battery_aware_events battery_aware --events"
      echo "$1 $2 $3 adaptive_events adaptive --events"
    fi
  done
} | xargs -P "$PARALLEL" -L 1 bash -c 'one_run "$@"' _
