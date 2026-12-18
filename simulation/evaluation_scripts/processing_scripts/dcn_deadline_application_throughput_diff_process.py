##########################################################################
# Deadline experiment: compares the application throughput of PipeSketch
# with that of each other scheme, and prints the minimum and maximum
# difference.
#
# The application throughput is the share of the finished
# deadline-constrained flows that meet their deadline (column
# "application_throughput"). Only the hardest setting is compared: the
# highest network load (80%) and the tightest average deadline (10 us).
# PipeSketch is taken with every simulated configuration
# (pipesketch_wnd_size_list x pipesketch_num_wnds_list), so the minimum and
# maximum are over its configurations. For each configuration, the
# difference is computed as
#   - absolute: PipeSketch - other, in percentage points (pp)
#   - relative: (PipeSketch - other) / other, in %
# A positive difference means that PipeSketch is better. Dancing-Q is
# compared with each of its simulated window sizes.
#
# Input:   schemes/<scheme>/results_dcn_deadline/websearch_<scheme>_fct_*results.csv
#          (from dcn_deadline_application_throughput_process.py)
# Output:  printed only
# Config:  common/config_deadline.py
#
# Usage:
#   python3 dcn_deadline_application_throughput_diff_process.py               # all schemes
#   python3 dcn_deadline_application_throughput_diff_process.py sppifo dctcp  # only the given schemes
##########################################################################

import os
import sys
from pathlib import Path

# add evaluation_scripts/ to the module search path, for "common"
sys.path.append(str(Path(__file__).resolve().parent.parent))

from common.paths import *
from common.constants import *
from common.config_deadline import *

import pandas as pd

##################### parameters #####################
# The shared simulation parameters (incl. pipesketch_wnd_size_list and
# pipesketch_num_wnds_list) are in common/config_deadline.py

# compared metric (column of the summary files)
TARGET = "application_throughput"


def hardest_setting(dist_flow_size):
    """
    (flow_expon_mean, flow_deadline_expon_mean) of the highest network load
    and the tightest average deadline.
    """
    link_util_map = FLOW_EXPON_MEAN_LINK_UTIL_MAP[dist_flow_size]
    flow_expon_mean = max(link_util_map, key=link_util_map.get)
    flow_deadline_expon_mean = min(FLOW_DEADLINE_EXPON_MEAN_MAP[dist_flow_size])
    # all PipeSketch configurations are only simulated for this setting
    assert (flow_expon_mean, flow_deadline_expon_mean) == (
        pipesketch_other_flow_expon_mean,
        pipesketch_other_flow_deadline_expon_mean,
    ), "the PipeSketch configurations are not simulated for the hardest setting"
    return flow_expon_mean, flow_deadline_expon_mean


##################### handlers #####################
def load_summary(scheme, dist_flow_size, flow_expon_mean, flow_deadline_expon_mean):
    """
    Rows of the summary file of the scheme at the given setting, or None if
    the file is missing.
    """
    src_file_path = summary_file_path(scheme, dist_flow_size)
    if not os.path.exists(src_file_path):
        print(f"No such file: {src_file_path}", flush=True)
        return None
    df = pd.read_csv(src_file_path)
    return df[
        (df["flow_expon_mean"] == flow_expon_mean)
        & (df["flow_deadline_expon_mean"] == flow_deadline_expon_mean)
    ]


def compared_configs(scheme, df):
    """
    The configurations of the other scheme that are compared, as
    {name: application throughput}.
    """
    if scheme == "dancingq":
        configs = {f"dancingq_wndsize_{w}": df[df["window_size"] == w] for w in dancingq_wnd_size_list}
    else:
        configs = {scheme: df}
    return {name: rows[TARGET].iloc[0] for name, rows in configs.items() if not rows.empty}


def print_summary(name, other, pipesketch_df):
    df = pipesketch_df.copy()
    df["diff_pp"] = (df[TARGET] - other) * 100
    df["diff_rel"] = (df[TARGET] - other) / other * 100 if other else float("nan")
    print(f"--- PipeSketch vs. {name} ({name}: {other * 100:.2f}%) ---")
    for col, unit in (("diff_pp", "pp"), ("diff_rel", "%")):
        if df[col].isna().all():
            print(f"    {col}: undefined (application throughput of {name} is 0)")
            continue
        for label, idx in (("min", df[col].idxmin()), ("max", df[col].idxmax())):
            row = df.loc[idx]
            print(
                f"    {label} {col}: {row[col]:+.2f} {unit} at wnd_size {row['wnd_size']:.0f}, "
                f"num_wnds {row['num_wnds']:.0f} (PipeSketch {row[TARGET] * 100:.2f}%)"
            )


def handle_process(dist_flow_size, scheme_list):
    flow_expon_mean, flow_deadline_expon_mean = hardest_setting(dist_flow_size)
    load = FLOW_EXPON_MEAN_LINK_UTIL_MAP[dist_flow_size][flow_expon_mean]

    pipesketch_df = load_summary("pipesketch", dist_flow_size, flow_expon_mean, flow_deadline_expon_mean)
    if pipesketch_df is None:
        return
    pipesketch_df = pipesketch_df[
        (pipesketch_df["value_bit_width"] == pipesketch_value_bit_width)
        & (pipesketch_df["factor_a"] == pipesketch_factor_a)
        & (pipesketch_df["wnd_size"].isin(pipesketch_wnd_size_list))
        & (pipesketch_df["num_wnds"].isin(pipesketch_num_wnds_list))
    ]
    num_expected = len(pipesketch_wnd_size_list) * len(pipesketch_num_wnds_list)

    print(
        f"Application throughput difference ({dist_flow_size}), PipeSketch - other, "
        f"at load {load * 100:.0f}% and avg deadline {flow_deadline_expon_mean / 1000:g} us:"
    )
    print(f"PipeSketch configurations: {len(pipesketch_df)} of {num_expected}")
    if pipesketch_df.empty:
        return
    for scheme in scheme_list:
        if scheme == "pipesketch":
            continue
        other_df = load_summary(scheme, dist_flow_size, flow_expon_mean, flow_deadline_expon_mean)
        if other_df is None:
            continue
        configs = compared_configs(scheme, other_df)
        if not configs:
            print(f"--- PipeSketch vs. {scheme}: no result at this setting ---")
        for name, other in configs.items():
            print_summary(name, other, pipesketch_df)
    print("Process completes: application throughput difference", flush=True)


##################### run #####################
def run():
    dist_list, scheme_list = parse_args(sys.argv[1:])
    if scheme_list == ["pipesketch"]:
        print("Nothing to compare: give at least one scheme other than pipesketch")
        return
    for dist_flow_size in dist_list:
        handle_process(dist_flow_size, scheme_list)


if __name__ == "__main__":
    run()
