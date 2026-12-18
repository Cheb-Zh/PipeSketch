#!/usr/bin/bash

############# paths #############
BASE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$BASE_DIR/../common.sh"

PROJECT_NAME=approx-prio

############# simulation parameters #############
source "$BASE_DIR/../config_microbenchmark_fixed_dist.sh"

approx_algo=pipesketch
valueBitWidth=32
factorA=32
wndSizeList=(100)
numWndsList=(5)

############# runs #############
total_runs=$(( ${#tx_util_list[@]} * ${#num_queues_list[@]} * ${#priority_dist_name_list[@]} * ${#wndSizeList[@]} * ${#numWndsList[@]} ))
echo "=========== Total number of runs: $total_runs (max $MAX_JOBS in parallel) ==========="

sim_count=0
for tx_util in "${tx_util_list[@]}"; do
    for num_queues in "${num_queues_list[@]}"; do
        for prio_dist in "${priority_dist_name_list[@]}"; do
            for wndSize in "${wndSizeList[@]}"; do
                for numWnds in "${numWndsList[@]}"; do
                    (
                        echo "--------------------------- Simulation $sim_count started ---------------------------"
                        $NS3_DIR/ns3 run --no-build "$PROJECT_NAME \
                        --ApproxAlgo=$approx_algo \
                        --SimSeconds=$sim_seconds \
                        --TraceEnabled=$trace_enabled \
                        --DataRate=$data_rate \
                        --PktSize=$pkt_size \
                        --TxUtil=$tx_util \
                        --NumQueues=$num_queues \
                        --PriorityDistName=$prio_dist  \
                        --MinPriority=$min_priority  \
                        --MaxPriority=$max_priority  \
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
done



# wait for all background simulations before exiting
wait
