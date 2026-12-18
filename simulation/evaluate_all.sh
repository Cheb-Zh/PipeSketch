#!/usr/bin/env bash
#############################################################
# Process the simulation results and plot the figures of all
# experiments.
#
# Run the simulations first with ./run_all.sh.
#
# Usage:
#   ./evaluate_all.sh [STAGE] [EXPERIMENT ...]
#
#   STAGE (optional, default: all)
#     all       process the data, then plot the figures
#     process   only process the data   (process_data.sh)
#     plot      only plot the figures   (plot_figs.sh)
#
# Examples:
#   ./evaluate_all.sh                              # process + plot, all experiments
#   ./evaluate_all.sh process                      # only process, all experiments
#   ./evaluate_all.sh plot increasing_uniform      # only plot, one experiment
#   ./evaluate_all.sh all increasing_uniform pfabric
#
# Experiments: increasing_uniform microbenchmark pfabric deadline
############################################################
# no 'set -e': if one experiment fails, continue with the others
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
EXPERIMENTS_DIR="$ROOT/experiments"

ALL_EXPERIMENTS=(increasing_uniform microbenchmark pfabric deadline)

############# arguments #############
STAGE="all"
if [ "$#" -gt 0 ]; then
    case "$1" in
        all|process|plot)
            STAGE="$1"
            shift
            ;;
    esac
fi

if [ "$#" -gt 0 ]; then
    EXPERIMENTS=("$@")
else
    EXPERIMENTS=("${ALL_EXPERIMENTS[@]}")
fi

# check all requested experiments before starting anything
for e in "${EXPERIMENTS[@]}"; do
    if [[ ! " ${ALL_EXPERIMENTS[*]} " == *" $e "* ]]; then
        echo "ERROR: unknown stage or experiment '$e'" >&2
        echo "Valid stages:      all process plot" >&2
        echo "Valid experiments: ${ALL_EXPERIMENTS[*]}" >&2
        exit 1
    fi
done

# the scripts to run for each experiment, in this order
case "$STAGE" in
    all)     STEPS=(process_data.sh plot_figs.sh) ;;
    process) STEPS=(process_data.sh) ;;
    plot)    STEPS=(plot_figs.sh) ;;
esac

echo "################ Evaluate experiments: ${EXPERIMENTS[*]} ################"
echo "Stage: $STAGE (${STEPS[*]})"
echo

############# run #############
failed=()
SECONDS=0

for e in "${EXPERIMENTS[@]}"; do
    echo "################ experiment_$e ################"
    for step in "${STEPS[@]}"; do
        script="$EXPERIMENTS_DIR/experiment_$e/$step"

        if [ ! -x "$script" ]; then
            echo "ERROR: $script not found or not executable" >&2
            failed+=("$e/$step")
            # do not plot if the processing could not run
            break
        fi

        if ! "$script"; then
            echo "experiment_$e: $step FAILED"
            failed+=("$e/$step")
            # do not plot if the processing failed
            break
        fi
        echo
    done
    echo
done

############# summary #############
echo "################ Summary ################"
echo "Total time: $((SECONDS / 3600)) h $((SECONDS % 3600 / 60)) min $((SECONDS % 60)) s"
if [ "${#failed[@]}" -gt 0 ]; then
    echo "FAILED: ${failed[*]}"
    echo "See the logs in experiments/experiment_<name>/logs/"
    exit 1
fi
echo "All evaluations completed successfully."
