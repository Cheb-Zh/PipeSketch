##########################################################################
# pFabric experiment, step 3 of 3: summarises all runs of each scheme.
#
# For each run, it computes the average and tail (90th/95th/99th
# percentile) FCT of small (<= 100 KB), middle and large (> 10 MB) flows,
# the share of finished flows and bytes, and the link utilization (the
# average over the second half of the simulation). The result has one row
# per run, and is the input of the pFabric plots.
#
# Input:   schemes/<scheme>/results_dcn_pfabric/<run>_fct.csv        (from step 1)
#          schemes/<scheme>/results_dcn_pfabric/<run>_link_util.csv  (from step 2)
# Output:  schemes/<scheme>/results_dcn_pfabric/<dist>_<scheme>_fct_*results.csv
# Config:  common/config_pfabric.py
#
# Usage:
#   python3 dcn_pfabric_avg_fct_process.py                       # all distributions and schemes
#   python3 dcn_pfabric_avg_fct_process.py websearch             # only the given distribution(s)
#   python3 dcn_pfabric_avg_fct_process.py pipesketch dctcp      # only the given schemes
#   python3 dcn_pfabric_avg_fct_process.py websearch pipesketch  # both combined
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

##################### simulation parameters #####################
# The shared simulation parameters are in common/config_pfabric.py

# Flow size distributions and schemes to process: all by default, or the
# ones given as arguments, e.g.
#   python3 dcn_pfabric_avg_fct_process.py websearch pipesketch sppifo
dist_list, scheme_list = parse_args(sys.argv[1:])

# only these columns of the merged FCT file are needed
FCT_COLS = ["CreationTsNs", "EndTsNs", "FlowSize", "RemainingFlowSize", "FCT"]


##################### process #####################
kb_val = 10**3
mb_val = 10**6


def process_func_fct(src_file_path):
    small_flow_size = 100 * kb_val  # in Byte
    large_flow_size = 10 * mb_val  # in Byte
    df_row = dict()

    df_fct = pd.read_csv(src_file_path, usecols=FCT_COLS)
    df_fct = df_fct[
        (df_fct["CreationTsNs"] >= sim_start_ts_ns)
        & (df_fct["CreationTsNs"] <= sim_end_ts_ns)
    ]

    small_flows = df_fct[df_fct["FlowSize"] <= small_flow_size]
    middle_flows = df_fct[
        (df_fct["FlowSize"] > small_flow_size) & (df_fct["FlowSize"] <= large_flow_size)
    ]
    large_flows = df_fct[df_fct["FlowSize"] > large_flow_size]

    flow_finished = df_fct[
        (df_fct["RemainingFlowSize"] == 0) & (df_fct["EndTsNs"] <= sim_end_ts_ns)
    ]
    small_flow_finished = flow_finished[flow_finished["FlowSize"] <= small_flow_size]
    middle_flow_finished = flow_finished[
        (flow_finished["FlowSize"] > small_flow_size)
        & (flow_finished["FlowSize"] <= large_flow_size)
    ]
    large_flow_finished = flow_finished[flow_finished["FlowSize"] > large_flow_size]

    flow_unfinished = df_fct[
        (df_fct["RemainingFlowSize"] > 0) & (df_fct["EndTsNs"] > sim_end_ts_ns)
    ]
    small_flow_unfinished = flow_unfinished[
        flow_unfinished["FlowSize"] <= small_flow_size
    ]
    middle_flow_unfinished = flow_unfinished[
        (flow_unfinished["FlowSize"] > small_flow_size)
        & (flow_unfinished["FlowSize"] <= large_flow_size)
    ]
    large_flow_unfinished = flow_unfinished[
        flow_unfinished["FlowSize"] > large_flow_size
    ]

    num_flow = len(df_fct)
    num_flow_small = len(small_flows)
    num_flow_middle = len(middle_flows)
    num_flow_large = len(large_flows)

    num_flow_finished = len(flow_finished)
    num_flow_finished_small = len(small_flow_finished)
    num_flow_finished_middle = len(middle_flow_finished)
    num_flow_finished_large = len(large_flow_finished)

    byte_flows = df_fct["FlowSize"].sum()
    byte_flows_small = small_flows["FlowSize"].sum()
    byte_flows_middle = middle_flows["FlowSize"].sum()
    byte_flows_large = large_flows["FlowSize"].sum()

    byte_flow_finished = flow_finished["FlowSize"].sum()
    byte_flow_finished_small = small_flow_finished["FlowSize"].sum()
    byte_flow_finished_middle = middle_flow_finished["FlowSize"].sum()
    byte_flow_finished_large = large_flow_finished["FlowSize"].sum()

    byte_flows_rec = (df_fct["FlowSize"] - df_fct["RemainingFlowSize"]).sum()
    byte_flows_rec_small = (
        small_flows["FlowSize"] - small_flows["RemainingFlowSize"]
    ).sum()
    byte_flows_rec_middle = (
        middle_flows["FlowSize"] - middle_flows["RemainingFlowSize"]
    ).sum()
    byte_flows_rec_large = (
        large_flows["FlowSize"] - large_flows["RemainingFlowSize"]
    ).sum()

    per_num_small = num_flow_small / num_flow
    per_num_middle = num_flow_middle / num_flow
    per_num_large = num_flow_large / num_flow

    per_byte_small = byte_flows_small / byte_flows
    per_byte_middle = byte_flows_middle / byte_flows
    per_byte_large = byte_flows_large / byte_flows

    per_finished_num = num_flow_finished / num_flow
    per_finished_num_small = num_flow_finished_small / num_flow_small
    per_finished_num_middle = num_flow_finished_middle / num_flow_middle
    per_finished_num_large = num_flow_finished_large / num_flow_large

    per_finished_byte = byte_flow_finished / byte_flows
    per_finished_byte_small = byte_flow_finished_small / byte_flows_small
    per_finished_byte_middle = byte_flow_finished_middle / byte_flows_middle
    per_finished_byte_large = byte_flow_finished_large / byte_flows_large

    per_rec_byte = byte_flows_rec / byte_flows
    per_rec_byte_ratio_small = byte_flows_rec_small / byte_flows_rec

    avg_fct_small = small_flow_finished["FCT"].mean()
    avg_fct_middle = middle_flow_finished["FCT"].mean()
    avg_fct_large = large_flow_finished["FCT"].mean()

    fct_std_small = small_flow_finished["FCT"].std()

    fct_small_99th_percentile = small_flow_finished["FCT"].quantile(0.99)
    fct_small_95th_percentile = small_flow_finished["FCT"].quantile(0.95)
    fct_small_90th_percentile = small_flow_finished["FCT"].quantile(0.90)
    fct_middle_99th_percentile = middle_flow_finished["FCT"].quantile(0.99)
    fct_middle_95th_percentile = middle_flow_finished["FCT"].quantile(0.95)
    fct_middle_90th_percentile = middle_flow_finished["FCT"].quantile(0.90)

    df_row["avg_fct_small"] = avg_fct_small
    df_row["avg_fct_middle"] = avg_fct_middle
    df_row["avg_fct_large"] = avg_fct_large
    df_row["fct_std_small"] = fct_std_small
    df_row["fct_small_99th_percentile"] = fct_small_99th_percentile
    df_row["fct_small_95th_percentile"] = fct_small_95th_percentile
    df_row["fct_small_90th_percentile"] = fct_small_90th_percentile
    df_row["fct_middle_99th_percentile"] = fct_middle_99th_percentile
    df_row["fct_middle_95th_percentile"] = fct_middle_95th_percentile
    df_row["fct_middle_90th_percentile"] = fct_middle_90th_percentile
    df_row["byte_flows"] = byte_flows
    df_row["byte_flows_rec"] = byte_flows_rec
    df_row["byte_flows_small"] = byte_flows_small
    df_row["byte_flows_middle"] = byte_flows_middle
    df_row["byte_flows_large"] = byte_flows_large
    df_row["byte_flow_finished"] = byte_flow_finished
    df_row["byte_flow_finished_small"] = byte_flow_finished_small
    df_row["byte_flow_finished_middle"] = byte_flow_finished_middle
    df_row["byte_flow_finished_large"] = byte_flow_finished_large
    df_row["num_flow"] = len(df_fct)
    df_row["num_flow_small"] = len(small_flows)
    df_row["num_flow_middle"] = len(middle_flows)
    df_row["num_flow_large"] = len(large_flows)
    df_row["num_flow_finished"] = num_flow_finished
    df_row["num_flow_finished_small"] = num_flow_finished_small
    df_row["num_flow_finished_middle"] = num_flow_finished_middle
    df_row["num_flow_finished_large"] = num_flow_finished_large
    df_row["per_num_small"] = per_num_small
    df_row["per_num_middle"] = per_num_middle
    df_row["per_num_large"] = per_num_large
    df_row["per_byte_small"] = per_byte_small
    df_row["per_byte_middle"] = per_byte_middle
    df_row["per_byte_large"] = per_byte_large
    df_row["per_finished_byte"] = per_finished_byte
    df_row["per_finished_byte_small"] = per_finished_byte_small
    df_row["per_finished_byte_middle"] = per_finished_byte_middle
    df_row["per_finished_byte_large"] = per_finished_byte_large
    df_row["per_finished_num"] = per_finished_num
    df_row["per_finished_num_small"] = per_finished_num_small
    df_row["per_finished_num_middle"] = per_finished_num_middle
    df_row["per_finished_num_large"] = per_finished_num_large
    df_row["per_rec_byte"] = per_rec_byte
    df_row["per_rec_byte_ratio_small"] = per_rec_byte_ratio_small

    return df_row


def process_func_link_util(src_file_path):
    df = pd.read_csv(src_file_path, usecols=["LastLinkUtilServerToLeaf"])
    link_util = df.tail(int(len(df) / 2))["LastLinkUtilServerToLeaf"].mean()
    return link_util


##################### handlers #####################
def scheme_row_of(sim_config):
    """The columns that describe the simulation configuration."""
    c = sim_config
    scheme_row = dict()
    scheme_row["scheduling_scheme"] = c.scheduling_scheme
    scheme_row["l4_protocol"] = c.l4_proto
    scheme_row["dist_flow_size"] = c.dist_flow_size
    scheme_row["flow_expon_mean"] = c.flow_expon_mean
    if c.scheduling_scheme in ("pipesketch", "dancingq", "sppifo"):
        scheme_row["num_queue"] = c.num_q
        scheme_row["shared_buffer_ratio"] = c.shared_buffer_ratio
    if c.scheduling_scheme == "pipesketch":
        scheme_row["value_bit_width"] = c.pipesketch_value_bit_width
        scheme_row["factor_a"] = c.pipesketch_factor_a
        scheme_row["wnd_size"] = c.pipesketch_wnd_size
        scheme_row["num_wnds"] = c.pipesketch_num_wnds
    elif c.scheduling_scheme == "dancingq":
        scheme_row["window_size"] = c.dancingq_window_size
    return scheme_row


def process_one(sim_config):
    """
    Compute the result row of one simulation run, or None if its merged
    files are missing.
    """
    base_name = result_base_name(sim_config)
    src_dir_path = RESULT_DIRS[sim_config.scheduling_scheme]
    src_file_fct_path = os.path.join(src_dir_path, f"{base_name}_fct.csv")
    src_file_link_util_path = os.path.join(src_dir_path, f"{base_name}_link_util.csv")

    scheme_row = scheme_row_of(sim_config)
    # compute the real link utilization
    if not os.path.exists(src_file_link_util_path):
        print(f"No such file: {src_file_link_util_path}", flush=True)
        return None
    scheme_row["link_util"] = process_func_link_util(src_file_link_util_path)
    # compute FCT
    if not os.path.exists(src_file_fct_path):
        print(f"No such file: {src_file_fct_path}", flush=True)
        return None
    try:
        fct_row = process_func_fct(src_file_fct_path)
    except Exception as e:
        print(f"Error: processing {src_file_fct_path} failed: {e!r}", flush=True)
        return None
    return scheme_row | fct_row


def handle_process(pool, scheme, dist_flow_size):
    # the simulation runs are independent, so process them in parallel;
    # map keeps the order of the runs
    rows = pool.map(process_one, sim_configs(scheme, dist_flow_size), chunksize=1)
    df = pd.DataFrame([row for row in rows if row is not None])
    output_file_path = summary_file_path(scheme, dist_flow_size)
    df.to_csv(output_file_path, index=False)
    print(f"Process Completed: file saved at {output_file_path}", flush=True)


##################### runs #####################
def run():
    with Pool(NUM_WORKERS) as pool:
        for dist_flow_size in dist_list:
            for scheme in scheme_list:
                handle_process(pool, scheme, dist_flow_size)


if __name__ == "__main__":
    run()
