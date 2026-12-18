#!/usr/bin/env bash
#############################################################
# Run simulations for the increasing uniform case for all
# related schemes, namely
#   - PipeSketch
#   - Dancing-Q
#   - SP-PIFO
#
# Scenario:  ns-3/scratch/approx-prio-increasing-uniform
# Results:   schemes/<scheme>/results_microbenchmark_increasing_uniform/
# Logs:      experiments/experiment_increasing_uniform/logs/<scheme>.log
#
# Usage:
#   ./run_simulation.sh                  # run all schemes
#   ./run_simulation.sh sppifo dancingq  # run only the given schemes
#
# Processing and plotting are done separately by
# process_data.sh and plot_figs.sh in this directory.
############################################################
set -euo pipefail

############# paths #############
EXP_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$EXP_DIR/../common.sh"   # SIM_ROOT, SCHEMES_DIR, NS3_DIR, EVAL_DIR, FIGS_DIR
LOG_DIR="$EXP_DIR/logs"

RUN_SCRIPT="increasing_uniform_microbenchmark_run.sh"

############# schemes #############
# folder names under schemes/
ALL_SCHEMES=(pipesketch dancingq sppifo)

if [ "$#" -gt 0 ]; then
    SCHEMES=("$@")
else
    SCHEMES=("${ALL_SCHEMES[@]}")
fi

# check all requested schemes before starting anything
for s in "${SCHEMES[@]}"; do
    # the scheme must belong to this experiment
    if [[ ! " ${ALL_SCHEMES[*]} " == *" $s "* ]]; then
        echo "ERROR: '$s' is not a scheme of this experiment" >&2
        echo "Valid schemes: ${ALL_SCHEMES[*]}" >&2
        exit 1
    fi
    # and its run script must exist
    if [ ! -x "$SCHEMES_DIR/$s/$RUN_SCRIPT" ]; then
        echo "ERROR: $SCHEMES_DIR/$s/$RUN_SCRIPT not found or not executable" >&2
        echo "Valid schemes: ${ALL_SCHEMES[*]}" >&2
        exit 1
    fi
done

mkdir -p "$LOG_DIR"

echo "################ Experiment: increasing uniform ################"
echo "Schemes: ${SCHEMES[*]}"
echo "Logs:    $LOG_DIR"
echo

############# build ns-3 once #############
# Build before starting the parallel runs, so the concurrent
# 'ns3 run' calls inside the scheme scripts do not race on the build.
echo "Building ns-3 ..."
"$NS3_DIR/ns3" build > "$LOG_DIR/build.log" 2>&1 || {
    echo "ERROR: ns-3 build failed, see $LOG_DIR/build.log" >&2
    exit 1
}
echo

############# runs #############
failed_schemes=()
SECONDS=0

for s in "${SCHEMES[@]}"; do
    echo "======================== $s ========================"
    scheme_start=$SECONDS

    (cd "$SCHEMES_DIR/$s" && "./$RUN_SCRIPT") 2>&1 | tee "$LOG_DIR/$s.log"

    # the scheme scripts always exit 0, so detect failed runs from the log
    num_failed=$(grep -c -- "Simulation [0-9]* failed" "$LOG_DIR/$s.log" || true)
    if [ "$num_failed" -gt 0 ]; then
        failed_schemes+=("$s ($num_failed failed)")
    fi
    echo "$s finished in $((SECONDS - scheme_start)) s, $num_failed failed run(s)"
    echo
done

############# summary #############
echo "################ Summary ################"
echo "Total time: $((SECONDS / 3600)) h $((SECONDS % 3600 / 60)) min $((SECONDS % 60)) s"
if [ "${#failed_schemes[@]}" -gt 0 ]; then
    echo "FAILED: ${failed_schemes[*]}"
    echo "Check the logs in $LOG_DIR"
    exit 1
fi
echo "All simulations completed successfully."
