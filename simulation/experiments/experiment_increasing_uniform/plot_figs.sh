#!/usr/bin/env bash
#############################################################
# Plot the figures of the increasing uniform case, namely
#   - inversions per packet over the shift speed
#     (PipeSketch, Dancing-Q, SP-PIFO)
#   - share of packets enqueued into each queue
#     (PipeSketch, Dancing-Q)
#
# Scripts:   evaluation_scripts/plotting_scripts/increasing_uniform_*.py
# Config:    evaluation_scripts/common/config_increasing_uniform.py
# Input:     schemes/<scheme>/results_microbenchmark_increasing_uniform/*.csv
# Figures:   figs/microbenchmark_figs/increasing_uniform/
# Logs:      experiments/experiment_increasing_uniform/logs/plot_figs.log
#
# Usage:
#   ./plot_figs.sh
#
# Run run_simulation.sh first.
############################################################
set -euo pipefail

############# paths #############
EXP_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$EXP_DIR/../common.sh"   # SIM_ROOT, SCHEMES_DIR, NS3_DIR, EVAL_DIR, FIGS_DIR
LOG_DIR="$EXP_DIR/logs"
LOG_FILE="$LOG_DIR/plot_figs.log"

PLOT_SCRIPTS=(
    "$EVAL_DIR/plotting_scripts/increasing_uniform_inversions_plot.py"
    "$EVAL_DIR/plotting_scripts/increasing_uniform_queue_pkt_count_allinone_plot.py"
)

mkdir -p "$LOG_DIR"
: > "$LOG_FILE"   # start with an empty log

echo "################ Plot figures: increasing uniform ################"
echo "Logs: $LOG_FILE"
echo

############# plot #############
failed_plots=()
SECONDS=0

for p in "${PLOT_SCRIPTS[@]}"; do
    echo "======================== $(basename "$p") ========================"
    # a missing result file makes the python script exit with an error;
    # continue with the other plots in that case
    if ! python3 "$p" 2>&1 | tee -a "$LOG_FILE"; then
        failed_plots+=("$(basename "$p")")
    fi
    echo
done

############# summary #############
echo "################ Summary ################"
echo "Total time: $((SECONDS / 60)) min $((SECONDS % 60)) s"
if [ "${#failed_plots[@]}" -gt 0 ]; then
    echo "FAILED: ${failed_plots[*]}"
    echo "Check the log $LOG_FILE"
    exit 1
fi
echo "All figures plotted successfully."
echo "Figures: $FIGS_DIR/microbenchmark_figs/increasing_uniform/"
