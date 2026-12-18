#!/usr/bin/bash

############# paths #############
BASE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "$BASE_DIR/../common.sh"

PROJECT_NAME=dcn-deadline

############# simulation parameters #############
source "$BASE_DIR/../config_deadline_websearch.sh"

scheduling_scheme=pipesketch
l4_proto=pfabric
value_bit_width=32
factor_a=32

# main PipeSketch configuration: run for all flow intervals and flow deadlines
main_wnd_size=5000
main_num_wnds=3

# all other PipeSketch configurations: run only for this flow interval and flow deadline
other_flow_interval=1200
other_flow_deadline=10000
wnd_size_list=(100 500 1000 2000 3000 4000 5000 6000 7000 8000 9000 10000)
num_wnds_list=(1 2 3 4 5 6)

############# runs #############
main_runs=$(( ${#rng_expon_mean_flow_interval_list[@]} * ${#rng_expon_mean_flow_deadline_list[@]} ))
other_runs=$(( ${#wnd_size_list[@]} * ${#num_wnds_list[@]} - 1 ))   # -1: the main configuration is already run above
total_runs=$(( main_runs + other_runs ))
echo "=========== Total number of runs: $total_runs (max $MAX_JOBS in parallel) ==========="

sim_count=0

# start one simulation in the background
# arguments: flow interval, flow deadline, window size, number of windows
run_sim() {
    local rng_expon_mean_flow_interval=$1
    local rng_expon_mean_flow_deadline=$2
    local wnd_size=$3
    local num_wnds=$4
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
}

# 1. main configuration, all flow intervals and flow deadlines
for rng_expon_mean_flow_deadline in "${rng_expon_mean_flow_deadline_list[@]}"; do
    for rng_expon_mean_flow_interval in "${rng_expon_mean_flow_interval_list[@]}"; do
        run_sim "$rng_expon_mean_flow_interval" "$rng_expon_mean_flow_deadline" "$main_wnd_size" "$main_num_wnds"
    done
done

# 2. all other configurations, one flow interval and flow deadline
for wnd_size in "${wnd_size_list[@]}"; do
    for num_wnds in "${num_wnds_list[@]}"; do
        if [ "$wnd_size" -eq "$main_wnd_size" ] && [ "$num_wnds" -eq "$main_num_wnds" ]; then
            continue
        fi
        run_sim "$other_flow_interval" "$other_flow_deadline" "$wnd_size" "$num_wnds"
    done
done

# wait for all background simulations before exiting
wait
