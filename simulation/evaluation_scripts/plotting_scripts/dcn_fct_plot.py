##########################################################################
# pFabric experiment: plots the FCT over the network load (20% to 80%) for
# all schemes: the average and the 99th percentile FCT of small flows
# (<= 100 KB), one figure each. PipeSketch is shown with window size 10
# and 1 window, Dancing-Q with window size 10.
#
# Input:   schemes/<scheme>/results_dcn_pfabric/<dist>_<scheme>_fct_*results.csv
#          (from dcn_pfabric_avg_fct_process.py)
# Output:  figs/dcn_fct_figs/dcn_fct_pfabric_perpkt_<dist>_*.png
# Config:  common/config_pfabric.py
#
# Usage:
#   python3 dcn_fct_plot.py            # both flow size distributions
#   python3 dcn_fct_plot.py websearch  # only the given distribution(s)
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

##################### simulation parameters #####################
# The shared simulation parameters are in common/config_pfabric.py

# the PipeSketch and Dancing-Q configurations shown in the plots
pipesketch_wnd_size = 10
pipesketch_num_wnds = 1
dancingq_window_size = 10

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
        "legend.fontsize": 18,
    }
)

color_alpha = 1


def plot_fct(data_dict, dist_flow_size):
    """
    Plot the FCT under different link utlizations
    Args:
        data_dict: The key is used as legend in plot. The value is pandas DataFrame.
        dist_flow_size: The flow size distribution, e.g. websearch
    """
    flow_expon_mean_link_util_map = FLOW_EXPON_MEAN_LINK_UTIL_MAP[dist_flow_size]
    # plot_targets = ["avg_fct_small", "avg_fct_large", "fct_small_99th_percentile"]
    plot_targets = [
        "avg_fct_small",
        "fct_small_99th_percentile",
        # "fct_small_95th_percentile",
        # "fct_small_90th_percentile",
        # "avg_fct_large",
    ]

    for plot_target in plot_targets:
        if "small" in plot_target:
            y_lable_unit_str = r"$\mu$s"
            y_label_scale = 10**3
        elif "middle" in plot_target:
            y_lable_unit_str = "ms"
            y_label_scale = 10**6
        elif "large" in plot_target:
            y_lable_unit_str = "ms"
            y_label_scale = 10**6
        else:
            raise ValueError(f"The given plot target {plot_target} is invalid.")

        plot_index = 0

        X_data = list(flow_expon_mean_link_util_map.values())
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

            Y_data = df_data[plot_target] / y_label_scale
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
                print(e)

        xticks_original = list(flow_expon_mean_link_util_map.values())
        xticks_replaced = (np.array(xticks_original) * 100).astype(int)

        plt.legend(ncol=2, loc="upper left")
        plt.xlabel("Network Load (%)")
        plt.ylabel(f"FCT ({y_lable_unit_str})")
        plt.xticks(xticks_original, xticks_replaced)
        ymin, ymax = plt.ylim()
        ax = plt.gca()
        yticks = ax.get_yticks()
        step = yticks[1] - yticks[0]
        extra_step_num = 1
        ymin_plot = math.floor(ymin / step) * step
        ymax_plot = (math.ceil(ymax / step) + extra_step_num) * step
        new_yticks = np.arange(
            ymin_plot,
            ymax_plot + step * 0.5,
            step,
        )
        plt.ylim(ymin_plot, ymax_plot)
        plt.yticks(new_yticks)
        plt.tight_layout()
        fig_name = f"dcn_fct_{pfabric_str}_{dist_flow_size}_{plot_target}.png"

        fig_save_path = os.path.join(FIG_DCN_FCT_PATH_BASE, fig_name)
        plt.savefig(fig_save_path, dpi=300)
        plt.close()
        print(f"Plot completes: {fig_save_path}")


##################### handlers #####################
def select_rows(df, scheme, dist_flow_size):
    """
    Select the rows of the plotted configuration of the scheme,
    one row per link utilization in the order of the x axis.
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
    # a missing link utilization gives a gap in the curve
    flow_expon_means = list(FLOW_EXPON_MEAN_LINK_UTIL_MAP[dist_flow_size])
    return df.set_index("flow_expon_mean").reindex(flow_expon_means)


def handle_plot_fct(dist_flow_size):
    data_dict = dict()
    for label, scheme in LEGEND_SCHEMES.items():
        src_file_path = summary_file_path(scheme, dist_flow_size)
        try:
            df = pd.read_csv(src_file_path)
        except FileNotFoundError:
            print(f"Failed: loading {src_file_path}", flush=True)
            continue
        data_dict[label] = select_rows(df, scheme, dist_flow_size)

    plot_fct(data_dict, dist_flow_size)


##################### run #####################
def run():
    dist_list, _ = parse_args(sys.argv[1:], valid_schemes=[])
    os.makedirs(FIG_DCN_FCT_PATH_BASE, exist_ok=True)
    for dist_flow_size in dist_list:
        handle_plot_fct(dist_flow_size)


if __name__ == "__main__":
    run()
