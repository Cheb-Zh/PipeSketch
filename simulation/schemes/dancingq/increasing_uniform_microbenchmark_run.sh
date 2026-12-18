#!/usr/bin/bash

############# paths #############
BASE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$BASE_DIR/../common.sh"

PROJECT_NAME=approx-prio-increasing-uniform

echo $NS3_DIR

############# simulation parameters #############
source "$BASE_DIR/../config_increasing_uniform.sh"

approx_algo=dancingq
# wnd_size_list=(10 100)
wnd_size_list=(100)

############# runs #############
total_runs=$(( ${#num_queues_list[@]} * ${#wnd_size_list[@]} * ${#sim_seconds_list[@]} ))
echo "=========== Total number of runs: $total_runs (max $MAX_JOBS in parallel) ==========="

sim_count=0
for num_queues in "${num_queues_list[@]}"; do
    for wnd_size in "${wnd_size_list[@]}"; do
        for sim_seconds in "${sim_seconds_list[@]}"; do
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
                --DancingQWndSize=$wnd_size"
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


# wait for all background simulations before exiting
wait
