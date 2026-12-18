##########################################################################
# pFabric experiment, step 1 of 3: merges the FCT files of each run.
#
# Each server writes the flows it received to its own file. For each run,
# this script merges these files, drops empty and duplicated flows and
# flows created after the end of the simulation, and adds the FCT of each
# flow.
#
# Input:   schemes/<scheme>/results_dcn_pfabric/<run>/fct/*.csv
# Output:  schemes/<scheme>/results_dcn_pfabric/<run>_fct.csv
# Config:  common/config_pfabric.py
#
# Usage:
#   python3 dcn_pfabric_fct_process.py                       # all distributions and schemes
#   python3 dcn_pfabric_fct_process.py websearch             # only the given distribution(s)
#   python3 dcn_pfabric_fct_process.py pipesketch dctcp      # only the given schemes
#   python3 dcn_pfabric_fct_process.py websearch pipesketch  # both combined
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
#   python3 dcn_pfabric_fct_process.py websearch pipesketch sppifo
dist_list, scheme_list = parse_args(sys.argv[1:])


##################### process #####################
def process_func(data_dir_path, output_file_path):
    """
    data_dir_path: The path of the directory for all fct fils.
    output_file_path: The path of the output file.
    """

    files = glob.glob(f"{data_dir_path}/*.csv")
    df = pd.concat((pd.read_csv(f) for f in files), ignore_index=True)
    df = df[(df["CreationTsNs"] <= sim_end_ts_ns) & (df["FlowSize"] > 0)]

    df["FCT"] = df["EndTsNs"] - df["StartTsNs"]
    df = df.sort_values(by="FlowId")
    df = df.drop_duplicates(subset="FlowId", keep="first")
    df.to_csv(output_file_path, index=False)
    print(f"Process Completed: {output_file_path}", flush=True)


##################### handlers #####################
def handle_process(sim_config):
    base_name = result_base_name(sim_config)
    src_dir_path = RESULT_DIRS[sim_config.scheduling_scheme]

    data_dir_path = os.path.join(src_dir_path, base_name, "fct")
    output_file_path = os.path.join(src_dir_path, f"{base_name}_fct.csv")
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
