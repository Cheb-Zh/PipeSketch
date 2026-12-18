#!/usr/bin/bash

############# paths #############
BASE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$BASE_DIR/../common.sh"

PROJECT_NAME=approx-prio

############# simulation parameters #############
source "$BASE_DIR/../config_microbenchmark_random_dist.sh"

approx_algo=dancingq
# wnd_size_list=(10 20 30 40 50 100)
wnd_size_list=(100)   # only window size 100 is processed and plotted

############# runs #############
total_runs=$(( ${#tx_util_list[@]} * ${#num_queues_list[@]} * ${#priority_dist_name_list[@]} * ${#wnd_size_list[@]} * ${#prio_rng_switch_prob_list[@]} ))
echo "=========== Total number of runs: $total_runs (max $MAX_JOBS in parallel) ==========="

sim_count=0
for tx_util in "${tx_util_list[@]}"; do
    for num_queues in "${num_queues_list[@]}"; do
        for prio_dist in "${priority_dist_name_list[@]}"; do
            for wnd_size in "${wnd_size_list[@]}"; do
                for prio_rng_switch_prob in "${prio_rng_switch_prob_list[@]}"; do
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
                        --PrioRngSwitchProb=$prio_rng_switch_prob \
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
    done
done



# wait for all background simulations before exiting
wait
