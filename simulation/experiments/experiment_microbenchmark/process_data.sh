#!/usr/bin/env bash
#############################################################
# Process the simulation results of the microbenchmark case
# for all related schemes, namely
#   - PipeSketch
#   - Dancing-Q
#   - SP-PIFO
#   - Priority (queuing delays only; it has no inversions)
#   - FIFO
#
# Scripts:   evaluation_scripts/processing_scripts/microbenchmark_inversion_process.py
#            evaluation_scripts/processing_scripts/microbenchmark_queuing_delay_process.py
# Config:    evaluation_scripts/common/config_microbenchmark.py
# Input:     schemes/<scheme>/results_microbenchmark/*.csv
# Output:    schemes/<scheme>/results_microbenchmark/*_inversions.csv and *_queuing_delays.csv
# Logs:      experiments/experiment_microbenchmark/logs/process_data.log
#
# Usage:
#   ./process_data.sh                    # process all schemes
#   ./process_data.sh sppifo dancingq    # process only the given schemes
#
# Run run_simulation.sh first.
############################################################
set -euo pipefail

############# paths #############
EXP_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$EXP_DIR/../common.sh"   # SIM_ROOT, SCHEMES_DIR, NS3_DIR, EVAL_DIR, FIGS_DIR
LOG_DIR="$EXP_DIR/logs"
LOG_FILE="$LOG_DIR/process_data.log"

PROCESS_SCRIPTS=(
    "$EVAL_DIR/processing_scripts/microbenchmark_inversion_process.py"
    "$EVAL_DIR/processing_scripts/microbenchmark_queuing_delay_process.py"
)

mkdir -p "$LOG_DIR"
: > "$LOG_FILE"   # start with an empty log

echo "################ Process data: microbenchmark ################"
echo "Logs: $LOG_FILE"
echo

############# process #############
SECONDS=0
for p in "${PROCESS_SCRIPTS[@]}"; do
    echo "======================== $(basename "$p") ========================"
    # the scheme arguments (if any) are passed on to the python script,
    # which checks them against the schemes of this experiment
    if ! python3 "$p" "$@" 2>&1 | tee -a "$LOG_FILE"; then
        echo "ERROR: $(basename "$p") failed, see $LOG_FILE" >&2
        exit 1
    fi
    echo
done

############# summary #############
# the processing script only prints a message for missing result files,
# so detect them from the log
num_missing=$(grep -c -- "^No such file" "$LOG_FILE" || true)

echo "################ Summary ################"
echo "Total time: $((SECONDS / 60)) min $((SECONDS % 60)) s"
if [ "$num_missing" -gt 0 ]; then
    echo "FAILED: $num_missing simulation result file(s) not found:"
    grep -- "^No such file" "$LOG_FILE"
    echo "Run run_simulation.sh first."
    exit 1
fi
echo "Data processing completed successfully."
