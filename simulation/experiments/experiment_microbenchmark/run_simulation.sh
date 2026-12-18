#!/usr/bin/env bash
#############################################################
# Run simulations for the microbenchmark case for all
# related schemes, namely
#   - PipeSketch
#   - Dancing-Q
#   - SP-PIFO
#   - Priority
#   - FIFO
#
# Scenario:  ns-3/scratch/approx-prio
# Workloads: microbenchmark_run.sh         (fixed priority distributions)
#            random_microbenchmark_run.sh  (randomly switching priority distributions)
# Results:   schemes/<scheme>/results_microbenchmark/
# Logs:      experiments/experiment_microbenchmark/logs/<scheme>_<workload>.log
#
# Usage:
#   ./run_simulation.sh                  # run all schemes
#   ./run_simulation.sh sppifo fifo      # run only the given schemes
#
# Processing and plotting are done separately by
# process_data.sh and plot_figs.sh in this directory.
############################################################
set -euo pipefail

############# paths #############
EXP_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$EXP_DIR/../common.sh"   # SIM_ROOT, SCHEMES_DIR, NS3_DIR, EVAL_DIR, FIGS_DIR
LOG_DIR="$EXP_DIR/logs"

############# run scripts #############
# run scripts called in each scheme folder, in this order
RUN_SCRIPTS=(microbenchmark_run.sh random_microbenchmark_run.sh)

############# schemes #############
# folder names under schemes/
ALL_SCHEMES=(pipesketch dancingq sppifo priority fifo)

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
    # and all its run scripts must exist
    for r in "${RUN_SCRIPTS[@]}"; do
        if [ ! -x "$SCHEMES_DIR/$s/$r" ]; then
            echo "ERROR: $SCHEMES_DIR/$s/$r not found or not executable" >&2
            exit 1
        fi
    done
done

mkdir -p "$LOG_DIR"

echo "################ Experiment: microbenchmark ################"
echo "Schemes:     ${SCHEMES[*]}"
echo "Run scripts: ${RUN_SCRIPTS[*]}"
echo "Logs:        $LOG_DIR"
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
failed_runs=()
SECONDS=0

for s in "${SCHEMES[@]}"; do
    for r in "${RUN_SCRIPTS[@]}"; do
        log_file="$LOG_DIR/${s}_${r%_run.sh}.log"   # e.g. logs/fifo_dcn_pfabric_websearch.log
        echo "======================== $s: $r ========================"
        run_start=$SECONDS

        (cd "$SCHEMES_DIR/$s" && "./$r") 2>&1 | tee "$log_file"

        # the scheme scripts always exit 0, so detect failed runs from the log
        num_failed=$(grep -c -- "Simulation [0-9]* failed" "$log_file" || true)
        if [ "$num_failed" -gt 0 ]; then
            failed_runs+=("$s/$r ($num_failed failed)")
        fi
        echo "$s/$r finished in $((SECONDS - run_start)) s, $num_failed failed run(s)"
        echo
    done
done

############# summary #############
echo "################ Summary ################"
echo "Total time: $((SECONDS / 3600)) h $((SECONDS % 3600 / 60)) min $((SECONDS % 60)) s"
if [ "${#failed_runs[@]}" -gt 0 ]; then
    echo "FAILED: ${failed_runs[*]}"
    echo "Check the logs in $LOG_DIR"
    exit 1
fi
echo "All simulations completed successfully."
