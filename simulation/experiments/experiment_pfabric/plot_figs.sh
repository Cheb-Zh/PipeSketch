#!/usr/bin/env bash
#############################################################
# Plot the figures of the pFabric case, namely
#   - FCT (average and 99th percentile of small flows) over the
#     network load for all schemes
#   - heatmaps of the average FCT of small flows of PipeSketch with
#     different window sizes and numbers of windows, normalized to
#     PIFO, Dancing-Q and SP-PIFO (websearch only)
# under the websearch and datamining flow size distributions.
#
# Scripts:   evaluation_scripts/plotting_scripts/dcn_fct_plot.py
#            evaluation_scripts/plotting_scripts/dcn_pipesketch_fct_cmp_heatmap.py
# Config:    evaluation_scripts/common/config_pfabric.py
# Input:     schemes/<scheme>/results_dcn_pfabric/<dist>_<scheme>_fct_*results.csv
# Figures:   figs/dcn_fct_figs/
# Logs:      experiments/experiment_pfabric/logs/plot_figs.log
#
# Usage:
#   ./plot_figs.sh               # both flow size distributions
#   ./plot_figs.sh websearch     # only one distribution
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
    "$EVAL_DIR/plotting_scripts/dcn_fct_plot.py"
    "$EVAL_DIR/plotting_scripts/dcn_pipesketch_fct_cmp_heatmap.py"
)

mkdir -p "$LOG_DIR"
: > "$LOG_FILE"   # start with an empty log

echo "################ Plot figures: pFabric ################"
echo "Logs: $LOG_FILE"
echo

############# plot #############
failed_plots=()
SECONDS=0

for p in "${PLOT_SCRIPTS[@]}"; do
    echo "======================== $(basename "$p") ========================"
    # the arguments (if any) are passed on to the python script, which
    # checks them against the distributions of this experiment;
    # continue with the other plots if a script fails
    if ! python3 "$p" "$@" 2>&1 | tee -a "$LOG_FILE"; then
        failed_plots+=("$(basename "$p")")
    fi
    echo
done

############# summary #############
# the plotting scripts only print a message for a missing summary file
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
echo "Figures: $FIGS_DIR/dcn_fct_figs/"
