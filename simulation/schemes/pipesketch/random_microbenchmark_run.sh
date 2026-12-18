#!/usr/bin/bash

############# paths #############
BASE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$BASE_DIR/../common.sh"

PROJECT_NAME=approx-prio

############# simulation parameters #############
source "$BASE_DIR/../config_microbenchmark_random_dist.sh"

approx_algo=pipesketch
valueBitWidth=32
factorA=32
# parameter sweep (window sizes x numbers of windows), only with sweepNumQueues queues
sweepNumQueues=8
wndSizeList=(50 100 200 500)
numWndsList=(1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20)
# the default configuration, used with all other numbers of queues
defaultWndSizeList=(100)
defaultNumWndsList=(5)

############# runs #############
total_runs=0
for num_queues in "${num_queues_list[@]}"; do
    if [ "$num_queues" -eq "$sweepNumQueues" ]; then
        num_configs=$(( ${#wndSizeList[@]} * ${#numWndsList[@]} ))
    else
        num_configs=$(( ${#defaultWndSizeList[@]} * ${#defaultNumWndsList[@]} ))
    fi
    total_runs=$(( total_runs + ${#tx_util_list[@]} * ${#priority_dist_name_list[@]} * num_configs * ${#prio_rng_switch_prob_list[@]} ))
done
echo "=========== Total number of runs: $total_runs (max $MAX_JOBS in parallel) ==========="

sim_count=0
for tx_util in "${tx_util_list[@]}"; do
    for num_queues in "${num_queues_list[@]}"; do
        if [ "$num_queues" -eq "$sweepNumQueues" ]; then
            wndSizes=("${wndSizeList[@]}")
            numWndsValues=("${numWndsList[@]}")
        else
            wndSizes=("${defaultWndSizeList[@]}")
            numWndsValues=("${defaultNumWndsList[@]}")
        fi
        for prio_dist in "${priority_dist_name_list[@]}"; do
            for wndSize in "${wndSizes[@]}"; do
                for numWnds in "${numWndsValues[@]}"; do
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
done



# wait for all background simulations before exiting
wait
