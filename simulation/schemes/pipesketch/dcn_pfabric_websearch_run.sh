#!/usr/bin/bash

############# paths #############
BASE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$BASE_DIR/../common.sh"

PROJECT_NAME=dcn-pfabric

############# simulation parameters #############
source "$BASE_DIR/../config_pfabric.sh"
source "$BASE_DIR/../config_pfabric_websearch.sh"

scheduling_scheme=pipesketch
l4_proto=pfabric
value_bit_width=32
factor_a=32
wnd_size_list=(10 20 30 40 50)
num_wnds_list=(1 2 3 4 5 6)

############# runs #############
total_runs=$(( ${#wnd_size_list[@]} * ${#num_wnds_list[@]} * ${#rng_expon_mean_flow_interval_list[@]} ))
echo "=========== Total number of runs: $total_runs (max $MAX_JOBS in parallel) ==========="

sim_count=0
for wnd_size in "${wnd_size_list[@]}"; do
    for num_wnds in "${num_wnds_list[@]}"; do
        for rng_expon_mean_flow_interval in "${rng_expon_mean_flow_interval_list[@]}"; do
            (
                echo "--------------------------- Simulation $sim_count started ---------------------------"
                $NS3_DIR/ns3 run --no-build "$PROJECT_NAME \
                    --Seed=$sim_seed \
                    --RngExponMeanFlowInterval=$rng_expon_mean_flow_interval \
                    --DistNameFlowSize=$dist_name_flow_size \
                    --SchedulingScheme=$scheduling_scheme \
                    --L4Proto=$l4_proto \
                    --EnablePfabricPerFlowTag=$enable_pfabric_per_flow_tag \
                    --PortBufferSize=$port_buffer_size \
                    --SharedBufferRatio=$shared_buffer_ratio \
                    --PipeSketchValueBitWidth=$value_bit_width \
                    --PipeSketchFactorA=$factor_a \
                    --PipeSketchWndSize=$wnd_size \
                    --PipeSketchNumWnds=$num_wnds"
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
