##########################################################################
# pFabric experiment, step 2 of 3: computes the link utilization of each run.
#
# For each run, it sums the bytes sent over all links between the servers
# and the leaf switches, and computes the network-wide link utilization
# for each measurement interval and since the start of the simulation.
#
# Input:   schemes/<scheme>/results_dcn_pfabric/<run>/link_util/link_util_leaf*.csv
# Output:  schemes/<scheme>/results_dcn_pfabric/<run>_link_util.csv
# Config:  common/config_pfabric.py
#
# Usage:
#   python3 dcn_pfabric_link_util_process.py                       # all distributions and schemes
#   python3 dcn_pfabric_link_util_process.py websearch             # only the given distribution(s)
#   python3 dcn_pfabric_link_util_process.py pipesketch dctcp      # only the given schemes
#   python3 dcn_pfabric_link_util_process.py websearch pipesketch  # both combined
#
# The runs are processed in parallel on NUM_WORKERS processes
# (environment variable, default: min(8, number of CPUs)).
##########################################################################
import os, sys
from pathlib import Path
from multiprocessing import Pool

# add evaluation_scripts/ to the module search path, for "common"
sys.path.append(str(Path(__file__).resolve().parent.parent))

from common.paths import *
from common.constants import *
from common.config_pfabric import *
import pandas as pd
import glob

##################### simulation parameters #####################
# The shared simulation parameters are in common/config_pfabric.py

# Flow size distributions and schemes to process: all by default, or the
# ones given as arguments, e.g.
#   python3 dcn_pfabric_link_util_process.py websearch pipesketch sppifo
dist_list, scheme_list = parse_args(sys.argv[1:])

columns_static = ["TimestampNs", "IntervalNs"]
columns_to_accumulate = [
    "LastSentByteServerToLeaf",
    "TotalSentByteServerToLeaf",
    "LastSentByteLeafToServer",
    "TotalSentByteLeafToServer",
]


##################### process #####################
def process_func(data_dir_path, output_file_path):
    # only the output files between the leaf switches and severs are used to compute
    # the link utilizations.
    files = glob.glob(f"{data_dir_path}/link_util_leaf*.csv")
    # only the needed columns are read
    df_list = [pd.read_csv(f, usecols=columns_static + columns_to_accumulate) for f in files]

    # the first file only provides the static columns; the other columns
    # are the sum over all files, so start the sum from zero
    df_re = df_list[0][columns_static + columns_to_accumulate].copy()
    df_re[columns_to_accumulate] = 0
    for df in df_list:
        for column in columns_to_accumulate:
            df_re[column] += df[column]
    invertal_second = df_re["IntervalNs"].iloc[1] * 10 ** (-9)
    total_bandwidth = link_rate_leaf_server * n_leaf * n_servers_per_leaf

    df_re["LastLinkUtilServerToLeaf"] = (
        df_re["LastSentByteServerToLeaf"] * 8 / invertal_second / total_bandwidth
    )
    df_re["LastLinkUtilLeafToServer"] = (
        df_re["LastSentByteLeafToServer"] * 8 / invertal_second / total_bandwidth
    )

    df_re["TotalLinkUtilServerToLeaf"] = (
        df_re["TotalSentByteServerToLeaf"]
        * 8
        / (df_re["TimestampNs"] * 10 ** (-9))
        / total_bandwidth
    )
    df_re["TotalLinkUtilLeafToServer"] = (
        df_re["TotalSentByteLeafToServer"]
        * 8
        / (df_re["TimestampNs"] * 10 ** (-9))
        / total_bandwidth
    )
    # remove the redundant rows if they exist
    df_re = df_re.drop_duplicates(subset="TimestampNs", keep="first")
    df_re.to_csv(output_file_path, index=False)
    # compute the resulting global link utilization over all links
    # Currently, it is computed as the average LastLinkUtilServerToLeaf over the most recent half of the measurements.
    link_util = df_re.tail(int(len(df_re) / 2))["LastLinkUtilServerToLeaf"].mean()
    print(f"{output_file_path} link_util = {link_util}", flush=True)


##################### handlers #####################
def handle_process(sim_config):
    base_name = result_base_name(sim_config)
    src_dir_path = RESULT_DIRS[sim_config.scheduling_scheme]

    data_dir_path = os.path.join(src_dir_path, base_name, "link_util")
    output_file_path = os.path.join(src_dir_path, f"{base_name}_link_util.csv")
    if os.path.exists(data_dir_path):
        process_func(data_dir_path, output_file_path)
    else:
        print(f"No such file: {data_dir_path}", flush=True)


##################### runs #####################
def run():
    configs = [
        sim_config
        for dist_flow_size in dist_list
        for scheme in scheme_list
        for sim_config in sim_configs(scheme, dist_flow_size)
    ]
    # the simulation runs are independent, so process them in parallel
    with Pool(NUM_WORKERS) as pool:
        pool.map(handle_process, configs, chunksize=1)


if __name__ == "__main__":
    run()
