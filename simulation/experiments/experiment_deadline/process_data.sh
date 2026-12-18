#!/usr/bin/env bash
#############################################################
# Process the simulation results of the deadline case for all
# related schemes, namely
#   - PipeSketch
#   - Dancing-Q
#   - SP-PIFO
#   - Priority
#   - FIFO
#   - DCTCP
# under the websearch flow size distribution.
#
# Scripts (run in this order):
#   1. evaluation_scripts/processing_scripts/dcn_deadline_process.py
#        merges the per-server FCT files of each run into <run>_fct.csv
#        and computes how much each flow met or missed its deadline
#   2. evaluation_scripts/processing_scripts/dcn_deadline_link_util_process.py
#        merges the per-link utilization files of each run into <run>_link_util.csv
#   3. evaluation_scripts/processing_scripts/dcn_deadline_application_throughput_process.py
#        summarises all runs of a scheme (application throughput, ...)
#        into <dist>_<scheme>_fct_*results.csv
#   4. evaluation_scripts/processing_scripts/dcn_deadline_application_throughput_diff_process.py
#        prints the min and max difference of the application throughput
#        between PipeSketch and each other scheme (in the log only)
# Config:    evaluation_scripts/common/config_deadline.py
# Input:     schemes/<scheme>/results_dcn_deadline/<run>/{fct,link_util}/
# Output:    schemes/<scheme>/results_dcn_deadline/*.csv
# Logs:      experiments/experiment_deadline/logs/process_data.log
#
# Usage:
#   ./process_data.sh                        # all schemes
#   ./process_data.sh pipesketch dctcp       # only the given schemes
#
# The number of runs processed in parallel can be set with NUM_WORKERS
# (default: min(8, number of CPUs)), e.g. NUM_WORKERS=4 ./process_data.sh
#
# Run run_simulation.sh first.
############################################################
set -euo pipefail

############# paths #############
EXP_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$EXP_DIR/../common.sh"   # SIM_ROOT, SCHEMES_DIR, NS3_DIR, EVAL_DIR, FIGS_DIR
LOG_DIR="$EXP_DIR/logs"
LOG_FILE="$LOG_DIR/process_data.log"

# the order matters: the last script reads the outputs of the first two
PROCESS_SCRIPTS=(
    "$EVAL_DIR/processing_scripts/dcn_deadline_process.py"
    "$EVAL_DIR/processing_scripts/dcn_deadline_link_util_process.py"
    "$EVAL_DIR/processing_scripts/dcn_deadline_application_throughput_process.py"
    "$EVAL_DIR/processing_scripts/dcn_deadline_application_throughput_diff_process.py"
)

mkdir -p "$LOG_DIR"
: > "$LOG_FILE"   # start with an empty log

echo "################ Process data: deadline ################"
echo "Logs: $LOG_FILE"
echo

############# process #############
SECONDS=0
for p in "${PROCESS_SCRIPTS[@]}"; do
    echo "======================== $(basename "$p") ========================"
    # the arguments (if any) are passed on to the python script,
    # which checks them against the distributions and schemes of this experiment
    if ! python3 "$p" "$@" 2>&1 | tee -a "$LOG_FILE"; then
        echo "ERROR: $(basename "$p") failed, see $LOG_FILE" >&2
        exit 1
    fi
    echo
done

############# summary #############
# the processing scripts only print a message for missing result files
# or runs that cannot be processed, so detect them from the log
num_missing=$(grep -c -- "^No such file" "$LOG_FILE" || true)
num_errors=$(grep -c -- "^Error:" "$LOG_FILE" || true)

echo "################ Summary ################"
echo "Total time: $((SECONDS / 60)) min $((SECONDS % 60)) s"
if [ "$num_missing" -gt 0 ] || [ "$num_errors" -gt 0 ]; then
    if [ "$num_missing" -gt 0 ]; then
        echo "FAILED: $num_missing simulation result(s) not found:"
        grep -- "^No such file" "$LOG_FILE"
        echo "Run run_simulation.sh first."
    fi
    if [ "$num_errors" -gt 0 ]; then
        echo "FAILED: $num_errors run(s) could not be processed:"
        grep -- "^Error:" "$LOG_FILE"
    fi
    exit 1
fi
echo "Data processing completed successfully."
