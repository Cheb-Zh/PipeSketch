##########################################################################
# Deadline experiment, step 3 of 3: summarises all runs of each scheme.
#
# For each run, it computes the application throughput (the share of the
# finished deadline-constrained flows that meet their deadline), the FCT
# of the deadline-constrained flows, the share of finished flows and
# bytes, and the link utilization (the average over the second half of
# the simulation). The result has one row per run, and is the input of
# the application-throughput plots. A run in which every byte arrived did
# not run to its end (unfinished flows are only written at the end), so it
# is reported as "Not finished" and left out.
#
# Input:   schemes/<scheme>/results_dcn_deadline/<run>_fct.csv        (from step 1)
#          schemes/<scheme>/results_dcn_deadline/<run>_link_util.csv  (from step 2)
# Output:  schemes/<scheme>/results_dcn_deadline/websearch_<scheme>_fct_*results.csv
# Config:  common/config_deadline.py
#
# Usage:
#   python3 dcn_deadline_application_throughput_process.py                   # all schemes
#   python3 dcn_deadline_application_throughput_process.py pipesketch dctcp  # only the given schemes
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
from common.config_deadline import *
import pandas as pd

##################### simulation parameters #####################
# The shared simulation parameters are in common/config_deadline.py

# Flow size distributions and schemes to process: all by default, or the
# ones given as arguments, e.g.
#   python3 dcn_deadline_application_throughput_process.py websearch pipesketch sppifo
dist_list, scheme_list = parse_args(sys.argv[1:])

# only these columns of the merged FCT file are needed
FCT_COLS = [
    "CreationTsNs",
    "EndTsNs",
    "FlowSize",
    "RemainingFlowSize",
    "FlowDeadline",
    "DeadlineDiff",
    "FCT",
]


##################### process #####################
kb_val = 10**3
mb_val = 10**6


def process_func_fct(src_file_path):
    thr_deadline_flow = thr_flow_size_deadline

    df_row = dict()

    ############# general-flow statistics #############
    df_fct = pd.read_csv(src_file_path, usecols=FCT_COLS)
    df_fct = df_fct[
        (df_fct["CreationTsNs"] >= sim_start_ts_ns)
        & (df_fct["CreationTsNs"] <= sim_end_ts_ns)
    ]

    flow_finished = df_fct[
        (df_fct["RemainingFlowSize"] == 0) & (df_fct["EndTsNs"] <= sim_end_ts_ns)
    ]

    num_flow = len(df_fct)
    num_flow_finished = len(flow_finished)
    byte_flow = df_fct["FlowSize"].sum()
    byte_flow_finished = flow_finished["FlowSize"].sum()
    byte_flow_rec = (df_fct["FlowSize"] - df_fct["RemainingFlowSize"]).sum()

    ############# deadline-constrained flow statistics #############
    deadline_flow = df_fct[df_fct["FlowDeadline"] > 0]
    # safe check the deadline-constrained flows
    if len(deadline_flow) != len(df_fct[df_fct["FlowSize"] <= thr_deadline_flow]):
        raise RuntimeError("The number of deadline-constrained flows does no match.")

    deadline_flow_finished = flow_finished[flow_finished["FlowDeadline"] > 0]
    deadline_flow_met = deadline_flow_finished[
        deadline_flow_finished["DeadlineDiff"] >= 0
    ]
    deadline_flow_missed = deadline_flow_finished[
        deadline_flow_finished["DeadlineDiff"] < 0
    ]

    num_deadline_flow = len(deadline_flow)
    num_deadline_flow_finished = len(deadline_flow_finished)
    num_deadline_flow_met = len(deadline_flow_met)
    byte_deadline_flow = deadline_flow["FlowSize"].sum()
    byte_deadline_flow_finished = deadline_flow_finished["FlowSize"].sum()
    byte_deadline_flow_met = deadline_flow_met["FlowSize"].sum()

    df_row["application_throughput"] = (
        num_deadline_flow_met / num_deadline_flow_finished
    )  # application throughtput over the deadline-constrained flows that are finished.
    df_row["application_throughput_overall"] = (
        num_deadline_flow_met / num_deadline_flow
    )  # application throughtput over all deadline-constrained flows.
    df_row["avg_deadline_diff_met"] = deadline_flow_met["DeadlineDiff"].mean()
    df_row["avg_fct_deadline_flow_finished"] = deadline_flow_finished["FCT"].mean()
    df_row["avg_fct_deadline_flow_met"] = deadline_flow_met["FCT"].mean()
    df_row["num_flow"] = num_flow
    df_row["num_flow_finished"] = num_flow_finished
    df_row["num_deadline_flow"] = num_deadline_flow
    df_row["num_deadline_flow_finished"] = num_deadline_flow_finished
    df_row["num_deadline_flow_met"] = num_deadline_flow_met
    df_row["byte_flow"] = byte_flow
    df_row["byte_flow_finished"] = byte_flow_finished
    df_row["byte_flow_rec"] = byte_flow_rec
    df_row["byte_deadline_flow"] = byte_deadline_flow
    df_row["byte_deadline_flow_finished"] = byte_deadline_flow_finished
    df_row["byte_deadline_flow_met"] = byte_deadline_flow_met
    df_row["per_deadline_byte"] = byte_deadline_flow / byte_flow
    df_row["per_finished_byte"] = byte_flow_finished / byte_flow
    df_row["per_finished_byte_deadline"] = byte_deadline_flow_finished / byte_flow
    df_row["per_rec_byte"] = byte_flow_rec / byte_flow
    df_row["per_deadline_num"] = num_deadline_flow / num_flow
    df_row["per_finished_num"] = num_flow_finished / num_flow
    df_row["per_finished_num_deadline"] = num_deadline_flow_finished / num_deadline_flow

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
    scheme_row["flow_deadline_expon_mean"] = c.flow_deadline_expon_mean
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
    files are missing or it cannot be processed.
    """
    base_name = result_base_name(sim_config)
    src_dir_path = RESULT_DIRS[sim_config.scheduling_scheme]
    src_file_fct_path = os.path.join(src_dir_path, f"{base_name}_fct.csv")
    src_file_link_util_path = os.path.join(src_dir_path, f"{base_name}_link_util.csv")

    if not os.path.exists(src_file_link_util_path):
        print(f"No such file: {src_file_link_util_path}", flush=True)
        return None
    if not os.path.exists(src_file_fct_path):
        print(f"No such file: {src_file_fct_path}", flush=True)
        return None

    scheme_row = scheme_row_of(sim_config)
    # compute FCT and application throughput
    try:
        fct_row = process_func_fct(src_file_fct_path)
    except Exception as e:
        print(f"Error: processing {src_file_fct_path} failed: {e!r}", flush=True)
        return None

    re_row = scheme_row | fct_row
    # compute the real link utilization
    re_row["link_util"] = process_func_link_util(src_file_link_util_path)
    if re_row["per_rec_byte"] == 1:
        print(f"Not finished: {scheme_row}", flush=True)
        return None
    return re_row


def handle_process(pool, scheme, dist_flow_size):
    # the simulation runs are independent, so process them in parallel;
    # map keeps the order of the runs
    rows = pool.map(process_one, sim_configs(scheme, dist_flow_size), chunksize=1)
    df = pd.DataFrame([row for row in rows if row is not None])
    output_file_path = summary_file_path(scheme, dist_flow_size)
    os.makedirs(os.path.dirname(output_file_path), exist_ok=True)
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
