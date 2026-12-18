#!/usr/bin/env bash
#############################################################
# Run the simulations of all experiments.
#
# This script only runs the simulations. Processing and
# plotting are done by process_data.sh and plot_figs.sh in
# each experiments/experiment_<name>/ directory.
#
# Usage:
#   ./run_all.sh                               # all experiments
#   ./run_all.sh increasing_uniform pfabric    # only the given ones
#
# Experiments: increasing_uniform microbenchmark pfabric deadline
############################################################
# no 'set -e': if one experiment fails, continue with the others
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
EXPERIMENTS_DIR="$ROOT/experiments"

# ordered from cheapest to most expensive, so problems show up early
ALL_EXPERIMENTS=(increasing_uniform microbenchmark pfabric deadline)

if [ "$#" -gt 0 ]; then
    EXPERIMENTS=("$@")
else
    EXPERIMENTS=("${ALL_EXPERIMENTS[@]}")
fi

# check all requested experiments before starting anything
for e in "${EXPERIMENTS[@]}"; do
    if [[ ! " ${ALL_EXPERIMENTS[*]} " == *" $e "* ]]; then
        echo "ERROR: unknown experiment '$e'" >&2
        echo "Valid experiments: ${ALL_EXPERIMENTS[*]}" >&2
        exit 1
    fi
done

echo "################ Running experiments: ${EXPERIMENTS[*]} ################"
echo

failed=()
SECONDS=0

for e in "${EXPERIMENTS[@]}"; do
    script="$EXPERIMENTS_DIR/experiment_$e/run_simulation.sh"
    echo "################ experiment_$e ################"

    if [ ! -x "$script" ]; then
        echo "ERROR: $script not found or not executable" >&2
        failed+=("$e")
        echo
        continue
    fi

    exp_start=$SECONDS
    "$script"
    status=$?
    exp_time=$((SECONDS - exp_start))
    if [ "$status" -eq 0 ]; then
        echo "experiment_$e finished in $((exp_time / 3600)) h $((exp_time % 3600 / 60)) min $((exp_time % 60)) s"
    else
        echo "experiment_$e FAILED after $((exp_time / 3600)) h $((exp_time % 3600 / 60)) min $((exp_time % 60)) s"
        failed+=("$e")
    fi
    echo
done

echo "################ Summary ################"
echo "Total time: $((SECONDS / 3600)) h $((SECONDS % 3600 / 60)) min $((SECONDS % 60)) s"
if [ "${#failed[@]}" -gt 0 ]; then
    echo "FAILED experiments: ${failed[*]}"
    echo "See the logs in experiments/experiment_<name>/logs/"
    exit 1
fi
echo "All experiments completed successfully."
