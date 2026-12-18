##########################################################################
# Increasing-uniform experiment: plots the inversions per packet over the
# shift speed T of the rank distribution (1 / simulated duration), for
# PipeSketch, Dancing-Q and SP-PIFO.
#
# Input:   schemes/<scheme>/results_microbenchmark_increasing_uniform/<run>.csv
# Output:  figs/microbenchmark_figs/increasing_uniform/microbenchmark_increasing_uniform_inversions_*.png
# Config:  common/config_increasing_uniform.py
#
# Usage:
#   python3 increasing_uniform_inversions_plot.py
##########################################################################

import sys
from pathlib import Path

# add evaluation_scripts/ to the module search path, for "common"
sys.path.append(str(Path(__file__).resolve().parent.parent))

from common.paths import *
from common.constants import *
from common.config_increasing_uniform import *
from plt_config import *
from plot_utils import *

import matplotlib.pyplot as plt

import pandas as pd
import numpy as np

################################### Experiment Config ###################################
# The shared simulation parameters are in common/config_increasing_uniform.py


################################### Plot Funcs ###################################
plt.rcParams.update(
    {
        "legend.fontsize": 17,
    }
)


def plot_queue_pkt_counts(data_dict, fig_name):
    for i, (scheme, Y_data) in enumerate(data_dict.items()):
        zorder = 1
        color = None
        marker = None
        marker_edge_width = None
        alpha_others = 1
        alpha = None
        linewidth = 1.5
        linestyle = None
        label = None
        if scheme == "PipeSketch":
            zorder = 2
            color = pipesketch_color
            marker = pipesketch_marker
            marker_edge_width = 2
            linestyle = "-"
            label = "Global opt. (ours)"
        elif scheme == "SP-PIFO":
            zorder = 1
            alpha = alpha_others
            linewidth = None
            linestyle = ":"
            color = sppifo_color
            marker = sppifo_marker
            label = "SP-PIFO"
        elif scheme == "Dancing-Q":
            zorder = 1
            alpha = alpha_others
            linewidth = None
            linestyle = "--"
            color = dancingq_color
            marker = dancingq_marker
            label = "Local opt. (Dancing-Q)"
        X_data = 1 / np.array(sim_duration_list)
        plt.plot(
            X_data,
            Y_data,
            linewidth=linewidth,
            linestyle=linestyle,
            alpha=alpha,
            zorder=zorder,
            marker=marker,
            markersize=marker_size,
            markeredgewidth=marker_edge_width,
            color="black",
            label=label,
            clip_on=False,
        )

    plt.legend(loc="upper left")
    plt.xlabel(r"Shift speed $T$ (1/s)")
    plt.ylabel("Inverions \nper Packet")
    plt.ylim(0, 1.5)
    # plt.xlim(1, X_data.max())
    plt.xscale("log")
    # plt.xticks(range(1, num_q + 1))

    plt.tight_layout()
    os.makedirs(FIG_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE, exist_ok=True)
    fig_save_path = os.path.join(
        FIG_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE, fig_name
    )
    plt.savefig(fig_save_path, dpi=300)
    plt.close()
    print(f"Plot completes: {fig_save_path}")


################################### Process Funcs ###################################
def inversions_per_pkt(scheme, num_q):
    """
    Number of inversions per packet of the given scheme, for each simulation duration.
    """
    data_list = []
    for sim_dur in sim_duration_list:
        # only the inversion column is needed
        df = pd.read_csv(result_file_path(scheme, num_q, sim_dur), usecols=["DeqNInversion"])
        total_num_inversion = df["DeqNInversion"].sum()
        total_num_pkt = len(df)
        data_list.append(total_num_inversion / total_num_pkt)
    return data_list


def process_func(num_q):
    data_dict = dict()
    data_dict["PipeSketch"] = inversions_per_pkt("pipesketch", num_q)
    data_dict["Dancing-Q"] = inversions_per_pkt("dancingq", num_q)
    data_dict["SP-PIFO"] = inversions_per_pkt("sppifo", num_q)

    fig_name = f"microbenchmark_increasing_uniform_inversions_datarate_{data_rate}_txutil_{tx_util}_numq_{num_q}.png"
    plot_queue_pkt_counts(data_dict, fig_name)


################################### Handlers ###################################
def handle_queue_pkt_counts():
    for num_q in num_queues_list:
        process_func(num_q)


if __name__ == "__main__":
    handle_queue_pkt_counts()
