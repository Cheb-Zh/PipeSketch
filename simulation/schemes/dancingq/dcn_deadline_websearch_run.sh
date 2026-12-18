#!/usr/bin/bash

############# paths #############
BASE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$BASE_DIR/../common.sh"

PROJECT_NAME=dcn-deadline

############# simulation parameters #############
source "$BASE_DIR/../config_deadline_websearch.sh"

scheduling_scheme=dancingq
l4_proto=pfabric
window_size=10

############# runs #############
total_runs=$(( ${#rng_expon_mean_flow_deadline_list[@]} * ${#rng_expon_mean_flow_interval_list[@]} ))
echo "=========== Total number of runs: $total_runs (max $MAX_JOBS in parallel) ==========="

sim_count=0
for rng_expon_mean_flow_deadline in "${rng_expon_mean_flow_deadline_list[@]}"; do
    for rng_expon_mean_flow_interval in "${rng_expon_mean_flow_interval_list[@]}"; do
        (
            echo "--------------------------- Simulation $sim_count started ---------------------------"
            $NS3_DIR/ns3 run --no-build "$PROJECT_NAME \
                --Seed=$sim_seed \
                --RngExponMeanFlowInterval=$rng_expon_mean_flow_interval \
                --RngExponMeanFlowDeadline=$rng_expon_mean_flow_deadline \
                --ThrFlowSizeDeadline=$thr_flow_size_deadline \
                --DistNameFlowSize=$dist_name_flow_size \
                --SchedulingScheme=$scheduling_scheme \
                --L4Proto=$l4_proto \
                --EnablePerFlowTag=$enable_per_flow_tag \
                --PortBufferSize=$port_buffer_size \
                --SharedBufferRatio=$shared_buffer_ratio \
                --DancingQWndSize=$window_size"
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

# wait for all background simulations before exiting
wait
