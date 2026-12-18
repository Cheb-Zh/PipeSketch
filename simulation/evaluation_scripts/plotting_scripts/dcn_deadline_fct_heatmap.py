##########################################################################
# Deadline experiment: plots a 2D histogram of the FCT (y axis) over the
# deadline (x axis) of the finished deadline-constrained flows, one figure
# per scheme, at 80% load and an average deadline of 10 us. Flows above
# the white diagonal missed their deadline. PipeSketch is shown with its
# main configuration (window size 5000, 3 windows), Dancing-Q with window
# size 10.
#
# Input:   schemes/<scheme>/results_dcn_deadline/<run>_fct.csv
#          (from dcn_deadline_process.py)
# Output:  figs/dcn_deadline_figs/dcn_deadline_fct_heatmap_<scheme>.png
# Config:  common/config_deadline.py
#
# Usage:
#   python3 dcn_deadline_fct_heatmap.py                    # all schemes
#   python3 dcn_deadline_fct_heatmap.py pipesketch sppifo  # only the given schemes
#
# The figures are plotted in parallel on NUM_WORKERS processes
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
from plt_config import *
from plot_utils import *

import math
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.colors import LogNorm, Normalize

##################### simulation parameters #####################
# The shared simulation parameters are in common/config_deadline.py

# the simulation run plotted for each scheme
link_util = 0.8
flow_deadline_expon_mean = 10000
pipesketch_wnd_size = 5000
pipesketch_num_wnds = 3
dancingq_window_size = 10

# only these columns of the merged FCT file are needed
FCT_COLS = ["CreationTsNs", "EndTsNs", "RemainingFlowSize", "FlowDeadline", "FCT"]


##################### plot functions #####################

plt.rcParams.update(
    {
        "axes.labelsize": 35,
        "xtick.labelsize": 35,
        "ytick.labelsize": 35,
    }
)

color_alpha = 1


def plot_fct(data_df, plot_cbar, fig_name):
    min_val = 0
    max_val = 20

    fct = data_df["FCT"] / 1e3
    deadline = data_df["FlowDeadline"] / 1e3

    plotted_mask = (data_df["FCT"] < max_val * 1e3) & (
        data_df["FlowDeadline"] < max_val * 1e3
    )
    num_plot_ratio = plotted_mask.mean()
    print(f"{num_plot_ratio:.2%} of flows are plotted")

    norm_min = 0
    norm_max = 150
    norm = Normalize(vmin=norm_min, vmax=norm_max)

    fig = plt.figure(figsize=(6, 4))

    # Reserve the same space for the colorbar in every figure.
    gs = fig.add_gridspec(
        nrows=1,
        ncols=2,
        width_ratios=[1, 0.06],
        wspace=0.08,
    )

    ax = fig.add_subplot(gs[0, 0])
    cax = fig.add_subplot(gs[0, 1])

    hist = ax.hist2d(
        deadline,
        fct,
        bins=(30, 30),
        range=[[min_val, max_val], [min_val, max_val]],
        cmap="viridis",
        norm=norm,
    )

    ax.plot(
        [min_val, max_val],
        [min_val, max_val],
        color="white",
    )

    ax.set_xlabel(r"Deadline ($\mu$s)")
    ax.set_ylabel(r"FCT ($\mu$s)")
    ax.set_xlim(min_val, max_val)
    ax.set_ylim(min_val, max_val)
    # ax.set_yticks(np.arange(min_val, max_val, 1))

    plot_cbar = True
    if plot_cbar:
        # cbar_ticks = np.arange(norm_min, norm_max + 1, 20)
        cbar = fig.colorbar(
            hist[3],
            cax=cax,
            # ticks=cbar_ticks,
        )
        cbar.set_label("# of Flows")
    else:
        # Keep the reserved space but do not draw anything in it.
        cax.set_visible(False)

    # plt.grid(False)
    fig_save_path = os.path.join(
        FIG_DCN_DEADLINE_PATH_BASE,
        fig_name,
    )

    fig.savefig(
        fig_save_path,
        dpi=300,
        bbox_inches="tight",
    )
    plt.close(fig)

    print(f"Plot completes: {fig_save_path}")


##################### handlers #####################
def plotted_config(scheme, dist_flow_size):
    """The simulation configuration of the scheme shown in the heatmap."""
    link_util_flow_expon_mean_map = {
        util: mean for mean, util in FLOW_EXPON_MEAN_LINK_UTIL_MAP[dist_flow_size].items()
    }
    flow_expon_mean = link_util_flow_expon_mean_map[link_util]
    for c in sim_configs(scheme, dist_flow_size):
        if (
            c.flow_expon_mean == flow_expon_mean
            and c.flow_deadline_expon_mean == flow_deadline_expon_mean
            and (
                scheme != "pipesketch"
                or (c.pipesketch_wnd_size, c.pipesketch_num_wnds)
                == (pipesketch_wnd_size, pipesketch_num_wnds)
            )
            and (scheme != "dancingq" or c.dancingq_window_size == dancingq_window_size)
        ):
            return c
    raise RuntimeError(f"The plotted configuration of {scheme} is not simulated.")


def handle_plot(sim_config):
    scheduling_scheme = sim_config.scheduling_scheme
    # note: plot_fct currently ignores this and draws the colorbar for all schemes
    plot_cbar = scheduling_scheme in ("dancingq", "fifo")

    src_dir_path = RESULT_DIRS[scheduling_scheme]
    src_file_path = os.path.join(src_dir_path, f"{result_base_name(sim_config)}_fct.csv")
    if not os.path.exists(src_file_path):
        print(f"Failed: loading {src_file_path}", flush=True)
        return
    fig_name = f"dcn_deadline_fct_heatmap_{scheduling_scheme}.png"
    df_fct = pd.read_csv(src_file_path, usecols=FCT_COLS)
    # only process the finished deadline-constrained flows
    data_df = df_fct[
        (df_fct["CreationTsNs"] >= sim_start_ts_ns)
        & (df_fct["CreationTsNs"] <= sim_end_ts_ns)
        & (df_fct["RemainingFlowSize"] == 0)
        & (df_fct["EndTsNs"] <= sim_end_ts_ns)
        & (df_fct["FlowDeadline"] > 0)
    ]

    plot_fct(data_df, plot_cbar, fig_name)


##################### runs #####################
def run():
    dist_list, scheme_list = parse_args(sys.argv[1:])
    os.makedirs(FIG_DCN_DEADLINE_PATH_BASE, exist_ok=True)
    configs = [
        plotted_config(scheme, dist_flow_size)
        for dist_flow_size in dist_list
        for scheme in scheme_list
    ]
    # the figures are independent, so plot them in parallel
    with Pool(NUM_WORKERS) as pool:
        pool.map(handle_plot, configs, chunksize=1)


if __name__ == "__main__":
    run()
