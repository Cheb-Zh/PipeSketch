#!/usr/bin/bash

############# paths #############
BASE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$BASE_DIR/../common.sh"

PROJECT_NAME=approx-prio-increasing-uniform

############# simulation parameters #############
source "$BASE_DIR/../config_increasing_uniform.sh"

approx_algo=pipesketch
valueBitWidth=32
factorA=32
# wndSizeList=(10 50 100 200 500 1000)
wndSizeList=(100)
# numWndsList=(1 2 3 4 5 6 7 8 9 10)
numWndsList=(1)

############# runs #############
total_runs=$(( ${#num_queues_list[@]} * ${#sim_seconds_list[@]} * ${#wndSizeList[@]} * ${#numWndsList[@]} ))
echo "=========== Total number of runs: $total_runs (max $MAX_JOBS in parallel) ==========="

sim_count=0
for num_queues in "${num_queues_list[@]}"; do
    for sim_seconds in "${sim_seconds_list[@]}"; do
        for wndSize in "${wndSizeList[@]}"; do
            for numWnds in "${numWndsList[@]}"; do
                (
                    echo "--------------------------- Simulation $sim_count started ---------------------------"
                    "$NS3_DIR/ns3" run --no-build "$PROJECT_NAME \
                    --ApproxAlgo=$approx_algo \
                    --SimSeconds=$sim_seconds \
                    --TraceEnabled=$trace_enabled \
                    --DataRate=$data_rate \
                    --PktSize=$pkt_size \
                    --TxUtil=$tx_util \
                    --NumQueues=$num_queues \
                    --MinPriorityFirst=$min_priority_first  \
                    --MaxPriorityFirst=$max_priority_first  \
                    --MinPrioritySecond=$min_priority_second  \
                    --MaxPrioritySecond=$max_priority_second  \
                    --PipeSketchValueBitWidth=$valueBitWidth  \
                    --PipeSketchFactorA=$factorA  \
                    --PipeSketchWndSize=$wndSize  \
                    --PipeSketchNumWnds=$numWnds"
                    if [ $? -ne 0 ]; then
                        echo "--------------------------- Simulation $sim_count failed ---------------------------"
                    else
                        echo "--------------------------- Simulation $sim_count completed ---------------------------"
                    fi
                ) &
                ((sim_count++))
                # limit number of concurrent jobs
                while [ "$(jobs -rp | wc -l)" -ge "$MAX_JOBS" ]; do
                    wait -n
                done
            done
        done
    done
done


# wait for all background simulations before exiting
wait
