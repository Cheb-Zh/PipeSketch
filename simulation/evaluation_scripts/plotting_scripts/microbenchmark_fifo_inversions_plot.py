##########################################################################
# Microbenchmark experiment: plots the inversions per packet rank of FIFO
# for all four rank distributions (normal, uniform, exponential and
# mixture with switch probability 0.0001) in one figure. Both the number
# (num) and the size (absolute) of the inversions are plotted.
#
# Input:   schemes/fifo/results_microbenchmark/<run>_inversions.csv
#          (from microbenchmark_inversion_process.py)
# Output:  figs/microbenchmark_figs/inversions/microbenchmark_fifo_inversions_*.png
# Config:  common/config_microbenchmark.py
#
# Usage:
#   python3 microbenchmark_fifo_inversions_plot.py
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


import pandas as pd
import numpy as np
import math

################################### Experiment Config ###################################
# The shared simulation parameters are in common/config_microbenchmark.py
# the plots use one tx_util
tx_util = tx_util_list[0]

# distributions shown in the plot; only one switch probability is plotted
random_prio_dist_switch_prob = 0.0001

priority_dist_tuples = [
    ("Normal", NORMAL_DIST_STR),
    ("Uniform", UNIFORM_DIST_STR),
    ("Exponential", EXPON_DIST_STR),
    ("Mixture", f"{RANDOM_DIST_STR}_{random_prio_dist_switch_prob}"),
]


################################### Plot Funcs ###################################
plt.rcParams.update(
    {
        "legend.fontsize": 21,
    }
)


def plot_fifo(plot_mode, cum_sum=False):
    """
    Plot the per-ranbk inversions using FIFO for all distributions.

    plot_mode: ["num", "absolute"].
        "num": Plot the number of inversions.
        "absolute": Plot the absolute values of inversions (i.e., inversion
        magnitude in Dancing-Q paper).
    cum_sum: True: plot the inversion in the cumsum mode.
    """
    sched_index = 0
    for priority_dist_tuple in priority_dist_tuples:
        dist_name = priority_dist_tuple[0]
        dist_path = priority_dist_tuple[1]
        # read data
        file_path = result_file_path(
            "fifo", 1, dist_path, suffix="_inversions", tx_util=tx_util
        )
        df_data = pd.read_csv(file_path)

        # prepare plotting
        X_data = df_data["CreationPriority"]
        y_lable_prefix = ""
        if plot_mode == "num":
            y_lable_prefix = "Inversions"
            if cum_sum:
                Y_data = df_data["DeqNInversion"].cumsum()
            else:
                Y_data = df_data["DeqNInversion"]
        elif plot_mode == "absolute":
            y_lable_prefix = "Weighted \n Inversions"
            if cum_sum:
                Y_data = df_data["DeqInversions"].cumsum()
            else:
                Y_data = df_data["DeqInversions"]
        else:
            raise ValueError(f"The given plot mode {plot_mode} is invalid.")

        # marker_size = 5
        marker = markers[sched_index]
        color = colors[sched_index]
        if marker in uniflled_markers:
            plt.scatter(
                X_data,
                Y_data,
                marker=marker,
                s=marker_size,
                facecolors=color,
                label=dist_name,
            )
        else:
            plt.scatter(
                X_data,
                Y_data,
                marker=marker,
                s=marker_size,
                facecolors=color,
                edgecolors=color,
                label=dist_name,
            )
        # plt.plot(Y_data, color=colors[sched_index], label=dist_name)
        sched_index += 1

    if cum_sum:
        fig_name = f"microbenchmark_fifo_inversions_datarate_{data_rate}_txutil_{tx_util}_{plot_mode}_cumsum.png"
    else:
        fig_name = f"microbenchmark_fifo_inversions_datarate_{data_rate}_txutil_{tx_util}_{plot_mode}.png"

    plt.legend(markerscale=4)
    y_lim_max = plt.ylim()[1]
    scale = int(math.log10(y_lim_max))
    base = 10**scale
    # largest tick in scaled units
    y_tick_max = math.ceil(y_lim_max / base)
    y_tick_labels = np.arange(0, y_tick_max + 1)
    y_tick_positions = y_tick_labels * base
    plt.yticks(y_tick_positions, y_tick_labels)
    plt.xlabel("Rank")
    plt.ylabel(rf"{y_lable_prefix} ($\times 10^{{{scale}}}$)")

    plt.tight_layout()
    os.makedirs(FIG_MICROBENCHMARK_INVERSIONS_PATH_BASE, exist_ok=True)
    fig_save_path = os.path.join(FIG_MICROBENCHMARK_INVERSIONS_PATH_BASE, fig_name)
    plt.savefig(fig_save_path, dpi=300)
    plt.close()
    print(f"Plot completes: {fig_save_path}")


def run():
    plot_mode_list = ["num", "absolute"]
    for plot_mode in plot_mode_list:
        plot_fifo(plot_mode)


if __name__ == "__main__":
    run()
