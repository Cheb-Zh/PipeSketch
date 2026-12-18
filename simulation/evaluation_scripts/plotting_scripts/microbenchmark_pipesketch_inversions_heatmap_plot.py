##########################################################################
# Microbenchmark experiment: plots heatmaps of the total number of
# inversions of PipeSketch for all window sizes W_s (y axis) and numbers
# of windows W_n (x axis), normalized to the smallest value of the heatmap
# (1 = best). The best number of windows for each window size is marked
# with a red box. One heatmap per random rank distribution (switch
# probability 0.001 and 0.0001), with 8 queues.
#
# Input:   schemes/pipesketch/results_microbenchmark/<run>_inversions.csv
#          (from microbenchmark_inversion_process.py, parameter sweep)
# Output:  figs/microbenchmark_figs/pipesketch_parameters/microbenchmark_pipesketch_parameters_inversions_*.png
# Config:  common/config_microbenchmark.py
#
# Usage:
#   python3 microbenchmark_pipesketch_inversions_heatmap_plot.py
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
from matplotlib.colors import Normalize, PowerNorm
from matplotlib.patches import Rectangle

import pandas as pd
import numpy as np
import math

################################### Experiment Config ###################################
# The shared simulation parameters are in common/config_microbenchmark.py
# the plots use one tx_util
tx_util = tx_util_list[0]

# the queues of the PipeSketch parameter sweep
num_queues_list = [pipesketch_sweep_num_queues]

# the random distributions of the PipeSketch parameter sweep
priority_dist_name_list = random_priority_dist_name_list

# the axes of the heatmap: the PipeSketch parameter sweep
pipesketch_wnd_size_list = pipesketch_sweep_wnd_size_list
pipesketch_num_wnds_list = pipesketch_sweep_num_wnds_list

# plot_mode_list = ["num", "absolute"]
plot_mode_list = ["num"]

# the column of the processed file summed up for each plot mode
PLOT_MODE_COLS = {"num": "DeqNInversion", "absolute": "DeqInversions"}


################################### Plot Funcs ###################################
def plot_cmp_inversions(data_array, fig_name):
    """
    Plot heatmap for the total inversions related to the number of windows
    and the window sizes.
    """
    print(data_array)
    data_array = data_array / data_array.min()
    plt.rcParams.update(
        {
            "axes.labelsize": 25,
            "xtick.labelsize": 25,
            "ytick.labelsize": 25,
        }
    )

    cmap = plt.get_cmap("gray")
    im = plt.imshow(
        data_array,
        cmap=cmap,
        origin="lower",
        aspect="auto",
        norm=PowerNorm(gamma=0.4),
    )

    # highlight the box with the lowest value
    for i in range(data_array.shape[0]):
        j = np.argmin(data_array[i])
        plt.gca().add_patch(
            Rectangle(
                (j - 0.5, i - 0.5),
                1,
                1,
                fill=False,
                edgecolor="red",
                linewidth=3,
                linestyle="--",
                clip_on=False,
            )
        )

    tick_values = [1, 5, 10, 15, 20]
    tick_positions = [pipesketch_num_wnds_list.index(v) for v in tick_values]
    plt.xticks(tick_positions, tick_values)
    plt.yticks(np.arange(len(pipesketch_wnd_size_list)), pipesketch_wnd_size_list)

    plt.xlabel(r"$W_n$")
    plt.ylabel(r"$W_s$")

    cbar = plt.colorbar(im)
    cbar.set_label("Normalized \nInversions", fontsize=23)

    plt.tight_layout()
    plt.grid(False)
    os.makedirs(FIG_MICROBENCHMARK_PIPESKETCH_PARAMETERS_PATH_BASE, exist_ok=True)
    fig_save_path = os.path.join(
        FIG_MICROBENCHMARK_PIPESKETCH_PARAMETERS_PATH_BASE, fig_name
    )
    plt.savefig(fig_save_path, dpi=300)
    plt.close()
    print(f"Plot completes: {fig_save_path}")


################################### Process Funcs ###################################
def process_cmp_inversions(num_q, prio_dist, plot_mode):
    """
    Plot the relation between the sum of inversions with the numbers of
    window and window sizes.
    """
    col = PLOT_MODE_COLS[plot_mode]
    data_array = []
    for pipesketch_wnd_size in pipesketch_wnd_size_list:
        tmp_list = []
        for pipesketch_num_wnds in pipesketch_num_wnds_list:
            file_path = result_file_path(
                "pipesketch",
                num_q,
                prio_dist,
                suffix="_inversions",
                tx_util=tx_util,
                pipesketch_wnd_size=pipesketch_wnd_size,
                pipesketch_num_wnds=pipesketch_num_wnds,
            )
            try:
                df = pd.read_csv(file_path, usecols=[col])
            except FileNotFoundError:
                # a heatmap with a missing cell would be misleading: skip it
                print(f"Failed: loading {file_path}", flush=True)
                return
            tmp_list.append(df[col].sum())
        data_array.append(tmp_list)
    fig_name = f"microbenchmark_pipesketch_parameters_inversions_datarate_{data_rate}_txutil_{tx_util}_numq_{num_q}_{prio_dist}_factora_{pipesketch_factor_a}_{plot_mode}.png"
    data_array = np.array(data_array)
    plot_cmp_inversions(data_array, fig_name)


################################### Handlers ###################################
def handle_cmp_inversions():
    for plot_mode in plot_mode_list:
        for dist in priority_dist_name_list:
            for num_q in num_queues_list:
                process_cmp_inversions(num_q, dist, plot_mode)


if __name__ == "__main__":
    handle_cmp_inversions()
