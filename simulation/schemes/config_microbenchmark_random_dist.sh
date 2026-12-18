#############################################################
# Simulation configurations for the random distribution case
############################################################

sim_seconds=0.5
trace_enabled=0
data_rate=100Gbps
pkt_size=1000

tx_util_list=(0.9)

num_queues_list=(4 8)

priority_dist_name_list=(random)
prio_rng_switch_prob_list=(0.001 0.0001)

min_priority=1
max_priority=1000
