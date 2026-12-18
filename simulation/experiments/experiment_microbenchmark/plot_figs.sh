#!/usr/bin/env bash
#############################################################
# Plot the figures of the microbenchmark case, namely
#   - per-rank inversions (PipeSketch, Dancing-Q, SP-PIFO)
#   - per-rank inversions of FIFO
#   - share of packets enqueued into each queue
#     (PipeSketch, Dancing-Q, SP-PIFO)
#   - per-rank queuing delays (all schemes)
#   - CDF portion of each queue over the update rounds (PipeSketch)
#   - average queue depth of each queue (PipeSketch)
#   - heatmaps of the inversions over the window size and the number of
#     windows (PipeSketch parameter sweep)
#
# Scripts:   evaluation_scripts/plotting_scripts/microbenchmark_inversion_plot.py
#            evaluation_scripts/plotting_scripts/microbenchmark_fifo_inversions_plot.py
#            evaluation_scripts/plotting_scripts/microbenchmark_queue_pkt_count_plot.py
#            evaluation_scripts/plotting_scripts/microbenchmark_queuing_delay_plot.py
#            evaluation_scripts/plotting_scripts/microbenchmark_pipesketch_cdf_portion_plot.py
#            evaluation_scripts/plotting_scripts/microbenchmark_pipesketch_avg_queue_depth_plot.py
#            evaluation_scripts/plotting_scripts/microbenchmark_pipesketch_inversions_heatmap_plot.py
# Config:    evaluation_scripts/common/config_microbenchmark.py
# Input:     schemes/<scheme>/results_microbenchmark/*.csv
# Figures:   figs/microbenchmark_figs/{inversions,queue_pkt_counts,queuing_delays,cdf_portions,avg_queue_depths,pipesketch_parameters}/
# Logs:      experiments/experiment_microbenchmark/logs/plot_figs.log
#
# Usage:
#   ./plot_figs.sh
#
# Run run_simulation.sh and process_data.sh first.
############################################################
set -euo pipefail

############# paths #############
EXP_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$EXP_DIR/../common.sh"   # SIM_ROOT, SCHEMES_DIR, NS3_DIR, EVAL_DIR, FIGS_DIR
LOG_DIR="$EXP_DIR/logs"
LOG_FILE="$LOG_DIR/plot_figs.log"

PLOT_SCRIPTS=(
    "$EVAL_DIR/plotting_scripts/microbenchmark_inversion_plot.py"
    "$EVAL_DIR/plotting_scripts/microbenchmark_fifo_inversions_plot.py"
    "$EVAL_DIR/plotting_scripts/microbenchmark_queue_pkt_count_plot.py"
    "$EVAL_DIR/plotting_scripts/microbenchmark_queuing_delay_plot.py"
    "$EVAL_DIR/plotting_scripts/microbenchmark_pipesketch_cdf_portion_plot.py"
    "$EVAL_DIR/plotting_scripts/microbenchmark_pipesketch_avg_queue_depth_plot.py"
    "$EVAL_DIR/plotting_scripts/microbenchmark_pipesketch_inversions_heatmap_plot.py"
)

mkdir -p "$LOG_DIR"
: > "$LOG_FILE"   # start with an empty log

echo "################ Plot figures: microbenchmark ################"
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
# some plotting scripts only print a message for a missing processed file
# and plot the remaining schemes, so detect them from the log
num_missing=$(grep -c -- "^Failed: loading" "$LOG_FILE" || true)

echo "################ Summary ################"
echo "Total time: $((SECONDS / 60)) min $((SECONDS % 60)) s"
if [ "${#failed_plots[@]}" -gt 0 ] || [ "$num_missing" -gt 0 ]; then
    [ "${#failed_plots[@]}" -gt 0 ] && echo "FAILED: ${failed_plots[*]}"
    if [ "$num_missing" -gt 0 ]; then
        echo "FAILED: $num_missing processed file(s) not found:"
        grep -- "^Failed: loading" "$LOG_FILE"
        echo "Run process_data.sh first."
    fi
    echo "Check the log $LOG_FILE"
    exit 1
fi
echo "All figures plotted successfully."
echo "Figures: $FIGS_DIR/microbenchmark_figs/"
