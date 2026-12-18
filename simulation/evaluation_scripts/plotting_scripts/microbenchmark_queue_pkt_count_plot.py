##########################################################################
# Microbenchmark experiment: plots the share of packets enqueued into each
# of the 8 queues, one figure each for PipeSketch, Dancing-Q and SP-PIFO,
# with one curve per rank distribution (uniform, normal, exponential and
# mixture with switch probability 0.0001).
#
# Input:   schemes/<scheme>/results_microbenchmark/<run>.csv
# Output:  figs/microbenchmark_figs/queue_pkt_counts/microbenchmark_queue_pkt_counts_*.png
# Config:  common/config_microbenchmark.py
#
# Usage:
#   python3 microbenchmark_queue_pkt_count_plot.py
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
from matplotlib.ticker import MaxNLocator
from functools import reduce

import pandas as pd
import numpy as np
import math

################################### Experiment Config ###################################
# The shared simulation parameters are in common/config_microbenchmark.py
# the plots use one tx_util
tx_util = tx_util_list[0]

# this plot uses only 8 queues
num_queues_list = [8]

# distributions shown in the plots; only one switch probability is plotted
random_prio_dist_switch_prob = 0.0001
priority_dist_tuples = [
    ("Uniform", UNIFORM_DIST_STR),
    ("Normal", NORMAL_DIST_STR),
    ("Exponential", EXPON_DIST_STR),
    ("Mixture", f"{RANDOM_DIST_STR}_{random_prio_dist_switch_prob}"),
]

# only this column of the simulation result is needed
USE_COLS = ["EnqQueueId"]

plot_pipesketch = True
plot_dancingq = True
plot_sppifo = True


################################### Plot Funcs ###################################
plt.rcParams.update(
    {
        "legend.fontsize": 18,
    }
)


def plot_queue_pkt_counts(data_dict, num_q, fig_name, ylim_max):
    print(data_dict)
    X_data = [i + 1 for i in range(num_q)]
    for i, (label, Y_data) in enumerate(data_dict.items()):
        marker = markers[i]
        marker_edge_width = None
        if marker in uniflled_markers:
            marker_edge_width = 2

        plt.plot(
            X_data,
            np.asarray(Y_data) * 100,
            color=colors[i],
            marker=marker,
            markersize=marker_size,
            markeredgewidth=marker_edge_width,
            label=label,
            clip_on=False,
        )

    plt.legend()
    plt.xlabel("Queue ID")
    plt.ylabel("Enqueued \nPackets (%)")
    plt.ylim(0, ylim_max * 100)
    plt.gca().yaxis.set_major_locator(MaxNLocator(nbins=4, integer=True))
    plt.xticks(range(1, num_q + 1))

    plt.tight_layout()
    os.makedirs(FIG_MICROBENCHMARK_QUEUE_PKT_COUNTS_PATH_BASE, exist_ok=True)
    fig_save_path = os.path.join(
        FIG_MICROBENCHMARK_QUEUE_PKT_COUNTS_PATH_BASE, fig_name
    )
    plt.savefig(fig_save_path, dpi=300)
    plt.close()
    print(f"Plot completes: {fig_save_path}")


################################### Process Funcs ###################################
def queue_pkt_shares(df, num_q):
    """
    Share of packets enqueued into each queue, ordered by queue ID
    (0 .. num_q - 1). Queues without packets get a share of 0.
    """
    return (
        df["EnqQueueId"]
        .value_counts(normalize=True)
        .reindex(range(num_q), fill_value=0)
        .tolist()
    )


# PipeSketch
def process_queue_pkt_counts_pipesketch(
    num_q, pipesketch_wnd_size, pipesketch_num_wnds
):
    data_dict = dict()
    for priority_dist_tuple in priority_dist_tuples:
        dist_name = priority_dist_tuple[0]
        dist_path = priority_dist_tuple[1]
        file_path = result_file_path(
            "pipesketch",
            num_q,
            dist_path,
            tx_util=tx_util,
            pipesketch_wnd_size=pipesketch_wnd_size,
            pipesketch_num_wnds=pipesketch_num_wnds,
        )
        df = pd.read_csv(file_path, usecols=USE_COLS)
        data_dict[dist_name] = queue_pkt_shares(df, num_q)

    fig_name = f"microbenchmark_queue_pkt_counts_pipesketch_valuebitwidth_{pipesketch_value_bit_width}_factora_{pipesketch_factor_a}_wndsize_{pipesketch_wnd_size}_numwnds_{pipesketch_num_wnds}_datarate_{data_rate}_txutil_{tx_util}_numq_{num_q}.png"
    ylim_max = 0.2
    plot_queue_pkt_counts(data_dict, num_q, fig_name, ylim_max)


# Dancing-Q
def process_queue_pkt_counts_dancingq(num_q, dancingq_wnd_size):
    data_dict = dict()
    for priority_dist_tuple in priority_dist_tuples:
        dist_name = priority_dist_tuple[0]
        dist_path = priority_dist_tuple[1]
        file_path = result_file_path(
            "dancingq",
            num_q,
            dist_path,
            tx_util=tx_util,
            dancingq_wnd_size=dancingq_wnd_size,
        )
        df = pd.read_csv(file_path, usecols=USE_COLS)
        data_dict[dist_name] = queue_pkt_shares(df, num_q)

    fig_name = f"microbenchmark_queue_pkt_counts_dancingq_wndsize_{dancingq_wnd_size}_datarate_{data_rate}_txutil_{tx_util}_numq_{num_q}.png"
    ylim_max = 0.2
    plot_queue_pkt_counts(data_dict, num_q, fig_name, ylim_max)


# SP-PIFO
def process_queue_pkt_counts_sppifo(num_q):
    data_dict = dict()
    for priority_dist_tuple in priority_dist_tuples:
        dist_name = priority_dist_tuple[0]
        dist_path = priority_dist_tuple[1]
        file_path = result_file_path("sppifo", num_q, dist_path, tx_util=tx_util)
        df = pd.read_csv(file_path, usecols=USE_COLS)
        data_dict[dist_name] = queue_pkt_shares(df, num_q)

    fig_name = f"microbenchmark_queue_pkt_counts_sppifo_datarate_{data_rate}_txutil_{tx_util}_numq_{num_q}.png"
    ylim_max = 0.4
    plot_queue_pkt_counts(data_dict, num_q, fig_name, ylim_max)


################################### Handlers ###################################
def handle_queue_pkt_counts():
    for num_q in num_queues_list:
        # pipesketch
        if plot_pipesketch:
            for pipesketch_wnd_size in pipesketch_wnd_size_list:
                for pipesketch_num_wnds in pipesketch_num_wnds_list:
                    process_queue_pkt_counts_pipesketch(
                        num_q, pipesketch_wnd_size, pipesketch_num_wnds
                    )
        # dancingq
        if plot_dancingq:
            for dancingq_wnd_size in dancingq_wnd_size_list:
                process_queue_pkt_counts_dancingq(num_q, dancingq_wnd_size)
        # sppifo
        if plot_sppifo:
            process_queue_pkt_counts_sppifo(num_q)


if __name__ == "__main__":
    handle_queue_pkt_counts()
