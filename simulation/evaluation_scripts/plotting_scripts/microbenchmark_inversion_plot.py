##########################################################################
# Microbenchmark experiment: plots the inversions per packet rank of
# PipeSketch, Dancing-Q and SP-PIFO, one figure per number of queues and
# rank distribution (normal, uniform, exponential and mixture with switch
# probability 0.0001). Both the number (num) and the size (absolute) of
# the inversions are plotted, per rank and cumulated over the ranks.
#
# Input:   schemes/<scheme>/results_microbenchmark/<run>_inversions.csv
#          (from microbenchmark_inversion_process.py)
# Output:  figs/microbenchmark_figs/inversions/microbenchmark_inversions_*.png
# Config:  common/config_microbenchmark.py
#
# Usage:
#   python3 microbenchmark_inversion_plot.py
##########################################################################


import sys
from pathlib import Path

# add evaluation_scripts/ to the module search path, for "common"
sys.path.append(str(Path(__file__).resolve().parent.parent))

from common.paths import *
from common.constants import *
from common.config_microbenchmark import *
from plt_config import *
from plot_utils import *

import matplotlib.pyplot as plt
from matplotlib.colors import Normalize
from matplotlib.ticker import FuncFormatter, MaxNLocator


import pandas as pd
import numpy as np
import math

################################### Experiment Config ###################################
# The shared simulation parameters are in common/config_microbenchmark.py
# the plots use one tx_util
tx_util = tx_util_list[0]

# distributions shown in the plots; only one switch probability is plotted
random_prio_dist_switch_prob = 0.0001
priority_dist_name_list = fixed_priority_dist_name_list + [
    f"{RANDOM_DIST_STR}_{random_prio_dist_switch_prob}"
]


################################### Plot Funcs ###################################

plt.rcParams.update(
    {
        "legend.fontsize": 19,
    }
)


def plot_func_inversion(data_dict, plot_mode, fig_name, legend_loc=None):
    """
    Plot the per-ranbk inversions caused by different scheduling algorithms under a
    specific rank distribution.

    data_dict: A dictionary storing the plotting data for each scheduling
        algoirithm.
    plot_mode: ["num", "absolute"].
        "num": Plot the number of inversions.
        "absolute": Plot the absolute values of inversions (i.e., inversion
        magnitude in Dancing-Q paper).
    fig_name: figure name
    """
    sched_index = 0
    for sched, data in data_dict.items():
        X_data = data["CreationPriority"]
        Y_data = None
        y_lable_prefix = ""
        if plot_mode == "num":
            Y_data = data["DeqNInversion"]
            y_lable_prefix = "Inversions"
        elif plot_mode == "absolute":
            Y_data = data["DeqInversions"]
            y_lable_prefix = "Weighted \n Inversions"
        else:
            raise ValueError(f"The given plot mode {plot_mode} is invalid.")

        zorder = 2
        color = None
        marker = None
        marker_size = 8
        alpha_others = 1
        alpha = None
        linewidth = 1.5
        linestyle = None
        sched_lable = None
        if sched == "pipesketch":
            zorder = 2
            color = pipesketch_color
            marker = pipesketch_marker
            sched_lable = "PipeSketch"
        elif sched == "sppifo":
            zorder = 1
            alpha = alpha_others
            linewidth = None
            linestyle = None
            color = sppifo_color
            marker = sppifo_marker
            sched_lable = "SP-PIFO"
        elif sched == "dancingq":
            zorder = 1
            alpha = alpha_others
            linewidth = None
            linestyle = None
            color = dancingq_color
            marker = dancingq_marker
            sched_lable = "Dancing-Q"

        # plt.plot(X_data, Y_data, color=color, alpha=alpha, zorder=zorder, linestyle=linestyle, linewidth=linewidth, label=sched_lable)
        if marker in uniflled_markers:
            plt.scatter(
                X_data,
                Y_data,
                alpha=alpha,
                zorder=zorder,
                marker=marker,
                s=marker_size,
                facecolors=color,
                label=sched_lable,
            )
        else:
            plt.scatter(
                X_data,
                Y_data,
                alpha=alpha,
                zorder=zorder,
                marker=marker,
                s=marker_size,
                facecolors=color,
                edgecolors=color,
                label=sched_lable,
            )
        sched_index += 1

    plt.legend(markerscale=4, loc=legend_loc)
    ax = plt.gca()
    y_lim_max = ax.get_ylim()[1]
    scale = max(0, math.floor(math.log10(y_lim_max))) if y_lim_max > 0 else 0
    base = 10**scale
    # Choose integer ticks in the displayed units, then convert to data units.
    locator = MaxNLocator(nbins=4, steps=[1, 2, 3, 5, 10], integer=True)
    # Add legend space before choosing ticks so the upper limit has a label.
    y_tick_positions = locator.tick_values(0, max(y_lim_max * 1.2 / base, 1)) * base
    ax.set_yticks(y_tick_positions)
    ax.set_ylim(y_tick_positions[0], y_tick_positions[-1])
    ax.yaxis.set_major_formatter(FuncFormatter(lambda value, _: f"{value / base:g}"))
    plt.xlabel("Rank")
    multiplier = rf" ($\times 10^{{{scale}}}$)" if scale else ""
    plt.ylabel(f"{y_lable_prefix}{multiplier}")
    ax.set_xticks(np.linspace(0, max_priority, 5))
    ax.set_xlim(0, max_priority)

    plt.tight_layout()
    os.makedirs(FIG_MICROBENCHMARK_INVERSIONS_PATH_BASE, exist_ok=True)
    fig_save_path = os.path.join(FIG_MICROBENCHMARK_INVERSIONS_PATH_BASE, fig_name)
    plt.savefig(fig_save_path, dpi=300)
    plt.close()
    print(f"Plot completes: {fig_save_path}")


def plot_func_inversion_cumsum(data_dict, plot_mode, fig_name):
    """
    Plot the inversions in cumsum caused by different scheduling algorithms under a
    sepecific distribution.

    data_dict: A dictionary storing the plotting data for each scheduling
        algoirithm.
    plot_mode: ["num", "absolute"].
        "num": Plot the number of inversions.
        "absolute": Plot the absolute values of inversions (i.e., inversion
        magnitude in Dancing-Q paper).
    fig_name: figure name
    """
    for sched, data in data_dict.items():
        X_data = data["CreationPriority"]
        Y_data = None
        y_lable_prefix = ""
        if plot_mode == "num":
            Y_data = data["DeqNInversion"].cumsum()
            y_lable_prefix = "Inversions"
        elif plot_mode == "absolute":
            Y_data = data["DeqInversions"].cumsum()
            y_lable_prefix = "Weighted \n Inversions"
        else:
            raise ValueError(f"The given plot mode {plot_mode} is invalid.")

        zorder = 2
        color = None
        alpha_others = 1
        alpha = None
        linewidth = None
        linestyle = None
        sched_lable = None
        if sched == "pipesketch":
            sched_lable = "PipeSketch"
            zorder = 2
        elif sched == "sppifo":
            zorder = 1
            alpha = alpha_others
            linewidth = None
            linestyle = None
            sched_lable = "SP-PIFO"
        elif sched == "dancingq":
            zorder = 1
            # color = ""
            alpha = alpha_others
            linewidth = None
            linestyle = None
            sched_lable = "Dancing-Q"
        elif sched == "optimal":
            zorder = 1
            color = "gray"
            alpha = alpha_others
            linewidth = None
            linestyle = None
            sched_lable = "Optimal"

        plt.plot(
            Y_data,
            color=color,
            alpha=alpha,
            zorder=zorder,
            linestyle=linestyle,
            linewidth=linewidth,
            label=sched_lable,
        )

    plt.legend()
    ax = plt.gca()
    y_lim_max = ax.get_ylim()[1]
    scale = max(0, math.floor(math.log10(y_lim_max))) if y_lim_max > 0 else 0
    base = 10**scale
    # Choose integer ticks in the displayed units, then convert to data units.
    locator = MaxNLocator(nbins=4, steps=[1, 2, 3, 5, 10], integer=True)
    # Add legend space before choosing ticks so the upper limit has a label.
    y_tick_positions = locator.tick_values(0, max(y_lim_max * 1.2 / base, 1)) * base
    ax.set_yticks(y_tick_positions)
    ax.set_ylim(y_tick_positions[0], y_tick_positions[-1])
    ax.yaxis.set_major_formatter(FuncFormatter(lambda value, _: f"{value / base:g}"))
    plt.xlabel("Scheduling Rank")
    ax.set_xticks(np.linspace(0, max_priority, 5))
    ax.set_xlim(0, max_priority)
    multiplier = rf" ($\times 10^{{{scale}}}$)" if scale else ""
    plt.ylabel(f"{y_lable_prefix}{multiplier}")
    plt.tight_layout()
    os.makedirs(FIG_MICROBENCHMARK_INVERSIONS_PATH_BASE, exist_ok=True)
    fig_save_path = os.path.join(FIG_MICROBENCHMARK_INVERSIONS_PATH_BASE, fig_name)
    plt.savefig(fig_save_path, dpi=300)
    plt.close()
    print(f"Plot completes: {fig_save_path}")


################################### Handlers ###################################
def handle_plot_inversion(
    num_q, prio_dist, plot_mode, pipesketch_wnd_size, pipesketch_num_wnds, cum_sum=False
):
    """
    Handler for plotting the inversions.
    """
    df_dict = dict()
    for sched in ["pipesketch", "dancingq", "sppifo"]:
        file_path = result_file_path(
            sched,
            num_q,
            prio_dist,
            suffix="_inversions",
            tx_util=tx_util,
            pipesketch_wnd_size=pipesketch_wnd_size,
            pipesketch_num_wnds=pipesketch_num_wnds,
        )
        try:
            df_dict[sched] = pd.read_csv(file_path)
        except FileNotFoundError:
            print(f"Failed: loading dataset {file_path}")

    if cum_sum:
        fig_name = f"microbenchmark_inversions_datarate_{data_rate}_txutil_{tx_util}_numq_{num_q}_{prio_dist}_wndsize_{pipesketch_wnd_size}_numwnds_{pipesketch_num_wnds}_factora_{pipesketch_factor_a}_{plot_mode}_cumsum.png"
        plot_func_inversion_cumsum(df_dict, plot_mode, fig_name)
    else:
        fig_legend_loc = None
        if prio_dist == NORMAL_DIST_STR:
            fig_legend_loc = "upper left"
        fig_name = f"microbenchmark_inversions_datarate_{data_rate}_txutil_{tx_util}_numq_{num_q}_{prio_dist}_wndsize_{pipesketch_wnd_size}_numwnds_{pipesketch_num_wnds}_factora_{pipesketch_factor_a}_{plot_mode}.png"
        plot_func_inversion(df_dict, plot_mode, fig_name, fig_legend_loc)


################################### Runs ###################################
def run_plot_inversion():
    plot_mode_list = ["num", "absolute"]
    # plot_mode_list = ["num"]
    for plot_mode in plot_mode_list:
        for num_q in num_queues_list:
            for prio_dist in priority_dist_name_list:
                for pipesketch_wnd_size in pipesketch_wnd_size_list:
                    for pipesketch_num_wnds in pipesketch_num_wnds_list:
                        handle_plot_inversion(
                            num_q,
                            prio_dist,
                            plot_mode,
                            pipesketch_wnd_size,
                            pipesketch_num_wnds,
                        )


def run_plot_inversion_cumsum():
    plot_mode_list = ["num", "absolute"]
    for plot_mode in plot_mode_list:
        for num_q in num_queues_list:
            for prio_dist in priority_dist_name_list:
                for pipesketch_wnd_size in pipesketch_wnd_size_list:
                    for pipesketch_num_wnds in pipesketch_num_wnds_list:
                        handle_plot_inversion(
                            num_q,
                            prio_dist,
                            plot_mode,
                            pipesketch_wnd_size,
                            pipesketch_num_wnds,
                            True,
                        )


if __name__ == "__main__":
    run_plot_inversion()
    # run_plot_inversion_cumsum()
