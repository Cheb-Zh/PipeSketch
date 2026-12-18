##########################################################################
# pFabric experiment: plots heatmaps of the average FCT of small flows of
# PipeSketch for all window sizes (y axis) and numbers of windows (x axis),
# normalized to the FCT of PIFO, Dancing-Q or SP-PIFO (< 1: PipeSketch is
# faster). One heatmap per compared scheme at 70% and 80% load; Dancing-Q
# is compared with each of its simulated window sizes
# (DANCINGQ_WND_SIZE_LIST in common/config_pfabric.py).
# Only the websearch workload is plotted (HEATMAP_DIST_LIST).
#
# Input:   schemes/<scheme>/results_dcn_pfabric/<dist>_<scheme>_fct_*results.csv
#          (from dcn_pfabric_avg_fct_process.py)
# Output:  figs/dcn_fct_figs/dcn_pipesketch_heatmap_pfabric_perpkt_websearch_*.png
# Config:  common/config_pfabric.py
#
# Usage:
#   python3 dcn_pipesketch_fct_cmp_heatmap.py             # websearch
#   python3 dcn_pipesketch_fct_cmp_heatmap.py datamining  # nothing to plot
#   (a flow size distribution is accepted as argument, as for the other
#   pFabric scripts, but only those in HEATMAP_DIST_LIST are plotted)
##########################################################################

import sys
from pathlib import Path

# add evaluation_scripts/ to the module search path, for "common"
sys.path.append(str(Path(__file__).resolve().parent.parent))

from common.paths import *
from common.constants import *
from common.config_pfabric import *
from plt_config import *
from plot_utils import *

import math
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.colors import Normalize, PowerNorm, TwoSlopeNorm
from matplotlib.patches import Rectangle

##################### simulation parameters #####################
# The shared simulation parameters (incl. PIPESKETCH_WND_SIZE_LIST and
# PIPESKETCH_NUM_WNDS_LIST) are in common/config_pfabric.py

# the flow size distributions plotted
HEATMAP_DIST_LIST = ["websearch"]

# the link utilizations shown in the heatmaps
link_util_list = [0.7, 0.8]

# schemes PipeSketch is compared with; the key is used in the figure name
# (for Dancing-Q, followed by the window size, e.g. dancingq_wndsize_100)
schemes_to_cmp = {
    "pifo": "priority",
    "dancingq": "dancingq",
    "sppifo": "sppifo",
}

# plot_targets = ["avg_fct_small", "fct_small_99th_percentile"]
plot_targets = ["avg_fct_small"]

##################### plot functions #####################
def plot_heatmap(data_array, fig_name, target, wnd_size_list, num_wnds_list):
    """
    Plot heatmap for the average FCT under a specific link untilization related to the number of windows
    and the window sizes.
    """
    print(f"min = {data_array.min()}, max = {data_array.max()}")
    # min_val = min(0.9, np.floor(data_array.min() * 10) / 10)
    # max_val = max(1.1, np.ceil(data_array.max() * 10) / 10)
    if target == "avg_fct_small":
        min_val = 0.7
        max_val = 1.3
        cbar_step = 0.3
    elif target == "fct_small_99th_percentile":
        min_val = 0.5
        max_val = 1.5
        cbar_step = 0.5
    # print(f"min = {min_val}, max = {max_val}")
    plt.rcParams.update(
        {
            "axes.labelsize": 33,
            "xtick.labelsize": 33,
            "ytick.labelsize": 33,
        }
    )
    norm = TwoSlopeNorm(
        vmin=min_val,
        vcenter=1.0,
        vmax=max_val,
    )
    cmap = plt.get_cmap("RdBu_r")
    im = plt.imshow(
        data_array,
        norm=norm,
        cmap=cmap,
        origin="lower",
        aspect="auto",
        # norm=PowerNorm(gamma=0.4),
    )

    xticks_step = 1
    plt.xticks(
        np.arange(len(num_wnds_list))[::xticks_step],
        num_wnds_list[::xticks_step],
    )
    plt.yticks(np.arange(len(wnd_size_list)), wnd_size_list)

    # plt.xlabel(r"Number of Windows $W_n$")
    # plt.ylabel(r"Window Size $W_s$")
    plt.xlabel(r"$W_n$")
    plt.ylabel(r"$W_s$")

    cbar_ticks = np.arange(min_val, (max_val + 0.01), cbar_step)
    cbar = plt.colorbar(im, ticks=cbar_ticks)
    # cbar = plt.colorbar(im)
    cbar.set_label("Normalized FCT")

    # plt.tight_layout()
    plt.grid(False)
    fig_save_path = os.path.join(FIG_DCN_FCT_PATH_BASE, fig_name)
    plt.savefig(
        fig_save_path,
        dpi=300,
        bbox_inches="tight",
    )
    plt.close()
    print(f"Plot completes: {fig_save_path}")


################################### Handlers ###################################
def load_summary(scheme, dist_flow_size):
    """Read the summary file of the scheme, or return None if it is missing."""
    src_file_path = summary_file_path(scheme, dist_flow_size)
    try:
        df = pd.read_csv(src_file_path)
    except FileNotFoundError:
        print(f"Failed: loading {src_file_path}", flush=True)
        return None
    if scheme == "pipesketch":
        df = df[
            (df["value_bit_width"] == pipesketch_value_bit_width)
            & (df["factor_a"] == pipesketch_factor_a)
            & (df["wnd_size"].isin(PIPESKETCH_WND_SIZE_LIST[dist_flow_size]))
            & (df["num_wnds"].isin(PIPESKETCH_NUM_WNDS_LIST[dist_flow_size]))
            & (df["shared_buffer_ratio"] == shared_buffer_ratio)
        ]
    return df


def handle_plot(dist_flow_size):
    # link utilization -> mean flow inter-arrival time
    link_util_flow_expon_mean_map = {
        util: mean for mean, util in FLOW_EXPON_MEAN_LINK_UTIL_MAP[dist_flow_size].items()
    }
    flow_expon_mean_list = [link_util_flow_expon_mean_map[l] for l in link_util_list]
    wnd_size_list = PIPESKETCH_WND_SIZE_LIST[dist_flow_size]
    num_wnds_list = PIPESKETCH_NUM_WNDS_LIST[dist_flow_size]

    # each summary file is read only once
    pipesketch_df = load_summary("pipesketch", dist_flow_size)
    if pipesketch_df is None:
        return
    # compared configuration (used in the figure name) -> its summary rows;
    # Dancing-Q gives one entry per simulated window size
    other_dfs = dict()
    for name, scheme in schemes_to_cmp.items():
        df = load_summary(scheme, dist_flow_size)
        if df is None:
            continue
        if scheme == "dancingq":
            for wnd_size in DANCINGQ_WND_SIZE_LIST[dist_flow_size]:
                other_dfs[f"dancingq_wndsize_{wnd_size}"] = df[df["window_size"] == wnd_size]
        else:
            other_dfs[name] = df

    for target in plot_targets:
        for other_scheme_str, other_df in other_dfs.items():
            for flow_expon_mean in flow_expon_mean_list:
                df_tmp_pipesketch = pipesketch_df[
                    pipesketch_df["flow_expon_mean"] == flow_expon_mean
                ]
                other_rows = other_df.loc[other_df["flow_expon_mean"] == flow_expon_mean, target]
                if other_rows.empty:
                    print(
                        f"Failed: no result of {other_scheme_str} for flow_expon_mean "
                        f"{flow_expon_mean} ({dist_flow_size})",
                        flush=True,
                    )
                    continue
                other_base = float(other_rows.iloc[0])
                # rows: window sizes, columns: number of windows
                data_array = (
                    df_tmp_pipesketch.pivot(index="wnd_size", columns="num_wnds", values=target)
                    .reindex(index=wnd_size_list, columns=num_wnds_list)
                    .to_numpy()
                    / other_base
                )
                fig_name = f"dcn_pipesketch_heatmap_{pfabric_str}_{dist_flow_size}_{target}_{flow_expon_mean}_vs_{other_scheme_str}.png"
                plot_heatmap(data_array, fig_name, target, wnd_size_list, num_wnds_list)


##################### run #####################
def run():
    dist_list, _ = parse_args(sys.argv[1:], valid_schemes=[])
    dist_list = [d for d in dist_list if d in HEATMAP_DIST_LIST]
    if not dist_list:
        print(f"Nothing to plot: heatmaps are only plotted for {HEATMAP_DIST_LIST}")
        return
    os.makedirs(FIG_DCN_FCT_PATH_BASE, exist_ok=True)
    for dist_flow_size in dist_list:
        handle_plot(dist_flow_size)


if __name__ == "__main__":
    run()
