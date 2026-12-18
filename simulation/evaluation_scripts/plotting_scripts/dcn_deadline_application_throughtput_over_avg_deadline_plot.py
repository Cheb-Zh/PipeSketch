##########################################################################
# Deadline experiment: plots the application throughput (the share of the
# finished deadline-constrained flows that meet their deadline) over the
# average deadline (10 to 60 us) at 80% load, for all schemes. PipeSketch
# is shown with its main configuration (window size 5000, 3 windows),
# Dancing-Q with window size 10.
#
# Input:   schemes/<scheme>/results_dcn_deadline/websearch_<scheme>_fct_*results.csv
#          (from dcn_deadline_application_throughput_process.py)
# Output:  figs/dcn_deadline_figs/dcn_deadline_perpkt_websearch_application_throughput_flow_gen_mean_1200.png
# Config:  common/config_deadline.py
#
# Usage:
#   python3 dcn_deadline_application_throughtput_over_avg_deadline_plot.py
##########################################################################

import sys
from pathlib import Path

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

##################### simulation parameters #####################
# The shared simulation parameters are in common/config_deadline.py

# the PipeSketch and Dancing-Q configurations shown in the plots
pipesketch_wnd_size = 5000
pipesketch_num_wnds = 3
dancingq_window_size = 10

# the link utilizations to plot, one figure each
link_util_list = [0.8]

# legend label -> scheme, in the order of the legend
LEGEND_SCHEMES = {
    "PipeSketch": "pipesketch",
    "Dancing-Q": "dancingq",
    "SP-PIFO": "sppifo",
    "FIFO+DCTCP": "dctcp",
    "FIFO+TCP": "fifo",
    "PIFO": "priority",
}


##################### plot functions #####################

plt.rcParams.update(
    {
        "legend.fontsize": 16,
    }
)

color_alpha = 1


def plot_fct(data_dict, dist_flow_size, flow_expon_mean):
    """
    Plot the application throughput under different link utlizations
    Args:
        data_dict: The key is used as legend in plot. The value is pandas DataFrame.
    """
    flow_deadline_expon_mean_list = FLOW_DEADLINE_EXPON_MEAN_MAP[dist_flow_size]
    plot_targets = [
        "application_throughput",
    ]

    for plot_target in plot_targets:
        plot_index = 0
        X_data = flow_deadline_expon_mean_list
        for data_name, df_data in data_dict.items():
            marker = None
            marker_edge_width = None
            color = None
            zorder = None
            if data_name == "FIFO+TCP":
                marker = fifo_marker
                color = fifo_color
                zorder = 2
            elif data_name == "FIFO+DCTCP":
                marker = dctcp_marker
                color = dctcp_color
                zorder = 2
            elif data_name == "SP-PIFO":
                marker = sppifo_marker
                color = sppifo_color
                zorder = 2
            elif data_name == "Dancing-Q":
                marker = dancingq_marker
                color = dancingq_color
                zorder = 2
            elif data_name == "PipeSketch":
                marker = pipesketch_marker
                marker_edge_width = 2
                color = pipesketch_color
                zorder = 3
            elif data_name == "PIFO":
                marker = pifo_marker
                color = pifo_color
                zorder = 1

            Y_data = df_data[plot_target]
            try:
                plt.plot(
                    X_data,
                    Y_data,
                    color=color,
                    zorder=zorder,
                    marker=marker,
                    markersize=marker_size,
                    markeredgewidth=marker_edge_width,
                    # markerfacecolor='none',
                    clip_on=False,
                    alpha=color_alpha,
                    label=data_name,
                )
                plot_index += 1
            except Exception as e:
                print(f"{data_name}: {e}")

        xticks_original = flow_deadline_expon_mean_list
        xticks_replaced = (np.array(xticks_original) / 10**3).astype(int)
        ylim_min = 0.2
        ylim_max = 1
        yticks_original = np.arange(ylim_min, ylim_max + 0.01, 0.2)
        yticks_replaced = (yticks_original * 100).astype(int)

        # plt.legend(ncol=2, loc="lower left")
        plt.legend(ncol=2, loc="lower right")
        plt.xlabel(r"Average Deadline ($\mu$s)")
        plt.ylabel(f"App. \nThroughput (%)")
        # plt.xticks(xticks_original, xticks_replaced)
        plt.ylim(ylim_min, ylim_max)
        plt.xticks(xticks_original, xticks_replaced)
        plt.yticks(yticks_original, yticks_replaced)

        plt.tight_layout()
        fig_name = f"dcn_{deadline_str}_{dist_flow_size}_{plot_target}_flow_gen_mean_{flow_expon_mean}.png"

        fig_save_path = os.path.join(FIG_DCN_DEADLINE_PATH_BASE, fig_name)
        plt.savefig(fig_save_path, dpi=300)
        plt.close()
        print(f"Plot completes: {fig_save_path}")


##################### handlers #####################
def select_rows(df, scheme, dist_flow_size, flow_expon_mean):
    """
    Select the rows of the plotted configuration of the scheme at the given
    flow_expon_mean, one row per x value in the order of the x axis.
    """
    if scheme == "pipesketch":
        df = df[
            (df["value_bit_width"] == pipesketch_value_bit_width)
            & (df["factor_a"] == pipesketch_factor_a)
            & (df["wnd_size"] == pipesketch_wnd_size)
            & (df["num_wnds"] == pipesketch_num_wnds)
            & (df["shared_buffer_ratio"] == shared_buffer_ratio)
        ]
    elif scheme == "dancingq":
        df = df[
            (df["window_size"] == dancingq_window_size)
            & (df["shared_buffer_ratio"] == shared_buffer_ratio)
        ]
    elif scheme == "sppifo":
        df = df[df["shared_buffer_ratio"] == shared_buffer_ratio]
    df = df[df["flow_expon_mean"] == flow_expon_mean]
    # a missing x value gives a gap in the curve
    return df.set_index("flow_deadline_expon_mean").reindex(FLOW_DEADLINE_EXPON_MEAN_MAP[dist_flow_size])


def load_summaries(dist_flow_size):
    """Read the summary file of each scheme; a missing file is reported and skipped."""
    summaries = dict()
    for label, scheme in LEGEND_SCHEMES.items():
        src_file_path = summary_file_path(scheme, dist_flow_size)
        try:
            summaries[label] = (scheme, pd.read_csv(src_file_path))
        except FileNotFoundError:
            print(f"Failed: loading {src_file_path}", flush=True)
    return summaries


def handle_plot_fct(dist_flow_size, flow_expon_mean, summaries):
    data_dict = dict()
    for label, (scheme, df) in summaries.items():
        data_dict[label] = select_rows(df, scheme, dist_flow_size, flow_expon_mean)

    plot_fct(data_dict, dist_flow_size, flow_expon_mean)


##################### run #####################
def run():
    dist_list, _ = parse_args(sys.argv[1:], valid_schemes=[])
    os.makedirs(FIG_DCN_DEADLINE_PATH_BASE, exist_ok=True)
    for dist_flow_size in dist_list:
        # each summary file is read only once
        summaries = load_summaries(dist_flow_size)
        # link utilization -> mean flow inter-arrival time
        link_util_flow_expon_mean_map = {
            util: mean
            for mean, util in FLOW_EXPON_MEAN_LINK_UTIL_MAP[dist_flow_size].items()
        }
        for link_util in link_util_list:
            flow_expon_mean = link_util_flow_expon_mean_map[link_util]
            handle_plot_fct(dist_flow_size, flow_expon_mean, summaries)


if __name__ == "__main__":
    run()
