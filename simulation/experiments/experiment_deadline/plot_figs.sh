#!/usr/bin/env bash
#############################################################
# Plot the figures of the deadline case, namely
#   - application throughput over the average deadline (at 80% load)
#     for all schemes
#   - application throughput over the network load (at an average
#     deadline of 10 us) for all schemes
#   - heatmaps of FCT vs. deadline of the deadline-constrained flows
#     (at 80% load and an average deadline of 10 us), one per scheme
# under the websearch flow size distribution.
#
# Scripts:   evaluation_scripts/plotting_scripts/dcn_deadline_application_throughtput_over_avg_deadline_plot.py
#            evaluation_scripts/plotting_scripts/dcn_deadline_application_throughtput_over_link_util_plot.py
#            evaluation_scripts/plotting_scripts/dcn_deadline_fct_heatmap.py
# Config:    evaluation_scripts/common/config_deadline.py
# Input:     schemes/<scheme>/results_dcn_deadline/websearch_<scheme>_fct_*results.csv
#            schemes/<scheme>/results_dcn_deadline/<run>_fct.csv (heatmaps)
# Figures:   figs/dcn_deadline_figs/
# Logs:      experiments/experiment_deadline/logs/plot_figs.log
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
    "$EVAL_DIR/plotting_scripts/dcn_deadline_application_throughtput_over_avg_deadline_plot.py"
    "$EVAL_DIR/plotting_scripts/dcn_deadline_application_throughtput_over_link_util_plot.py"
    "$EVAL_DIR/plotting_scripts/dcn_deadline_fct_heatmap.py"
)

mkdir -p "$LOG_DIR"
: > "$LOG_FILE"   # start with an empty log

echo "################ Plot figures: deadline ################"
echo "Logs: $LOG_FILE"
echo

############# plot #############
failed_plots=()
SECONDS=0

for p in "${PLOT_SCRIPTS[@]}"; do
    echo "======================== $(basename "$p") ========================"
    # continue with the other plots if a script fails
    if ! python3 "$p" 2>&1 | tee -a "$LOG_FILE"; then
        failed_plots+=("$(basename "$p")")
    fi
    echo
done

############# summary #############
# the plotting scripts only print a message for a missing processed file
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
echo "Figures: $FIGS_DIR/dcn_deadline_figs/"
