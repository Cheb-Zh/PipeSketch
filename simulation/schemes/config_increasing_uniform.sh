#############################################################
# Simulation configurations for the increasing uniform case
############################################################

sim_seconds_list=(0.001 0.005 0.01 0.05 0.1 0.2 0.3)
trace_enabled=0
data_rate=100Gbps
pkt_size=1000
tx_util=0.9
# num_queues_list=(4 8 16)
num_queues_list=(8)

min_priority_first=1 # min. priority of the first uniform distribution
max_priority_first=1000 # max. priority of the first uniform distribution
min_priority_second=9000 # min. priority of the second uniform distribution
max_priority_second=10000 # max. priority of the second uniform distribution
