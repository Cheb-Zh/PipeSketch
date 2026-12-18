#############################################################
# Simulation configurations for the deadline under websearch
# flow size distribution case
############################################################

sim_seed=1
dist_name_flow_size=websearch
rng_expon_mean_flow_interval_list=(1200 1500 2000 2500 3200 4500 7000)
enable_per_flow_tag=false
port_buffer_size=80
shared_buffer_ratio=1

thr_flow_size_deadline=200000
rng_expon_mean_flow_deadline_list=(10000 20000 30000 40000 50000 60000)