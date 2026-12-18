##########################################################################
# Microbenchmark experiment: plots the average queue depth of each of the
# 8 queues of PipeSketch, with one curve per rank distribution (uniform,
# normal, exponential and mixture with switch probability 0.0001).
#
# Input:   schemes/pipesketch/results_microbenchmark/<run>.csv
# Output:  figs/microbenchmark_figs/avg_queue_depths/microbenchmark_avg_queue_depths_*.png
# Config:  common/config_microbenchmark.py
#
# Usage:
#   python3 microbenchmark_pipesketch_avg_queue_depth_plot.py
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

# this plot uses only 8 queues
num_queues_list = [8]

# distributions shown in the plot; only one switch probability is plotted
random_prio_dist_switch_prob = 0.0001
priority_dist_tuples = [
    ("Uniform", UNIFORM_DIST_STR),
    ("Normal", NORMAL_DIST_STR),
    ("Exponential", EXPON_DIST_STR),
    ("Mixture", f"{RANDOM_DIST_STR}_{random_prio_dist_switch_prob}"),
]

# only these columns of the simulation result are needed
USE_COLS = ["EnqQueueId", "EnqQueueDepth"]


################################### Plot Funcs ###################################
plt.rcParams.update(
    {
        "legend.fontsize": 18,
    }
)


def plot_queue_pkt_counts(data_dict, num_q, fig_name):
    X_data = [i + 1 for i in range(num_q)]
    for i, (label, Y_data) in enumerate(data_dict.items()):
        plt.plot(
            X_data,
            Y_data,
            color=colors[i],
            marker=markers[i],
            markersize=marker_size,
            label=label,
            clip_on=False,
        )

    plt.legend()
    plt.xlabel("Queue ID")
    plt.ylabel("Average \nQueue Depth")
    plt.ylim(1, 3)
    plt.xticks(range(1, num_q + 1))

    plt.tight_layout()
    os.makedirs(FIG_MICROBENCHMARK_AVG_QUEUE_DEPTHS_PATH_BASE, exist_ok=True)
    fig_save_path = os.path.join(
        FIG_MICROBENCHMARK_AVG_QUEUE_DEPTHS_PATH_BASE, fig_name
    )
    plt.savefig(fig_save_path, dpi=300)
    plt.close()
    print(f"Plot completes: {fig_save_path}")


################################### Process Funcs ###################################
# PipeSketch
def process_avg_queue_depth_pipesketch(num_q, pipesketch_wnd_size, pipesketch_num_wnds):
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
        df["EnqQueueDepth"] += 1
        data_dict[dist_name] = df.groupby("EnqQueueId")["EnqQueueDepth"].mean().tolist()

    fig_name = f"microbenchmark_avg_queue_depths_pipesketch_valuebitwidth_{pipesketch_value_bit_width}_factora_{pipesketch_factor_a}_wndsize_{pipesketch_wnd_size}_numwnds_{pipesketch_num_wnds}_datarate_{data_rate}_txutil_{tx_util}_numq_{num_q}.png"
    plot_queue_pkt_counts(data_dict, num_q, fig_name)


################################### Handlers ###################################
def handle_queue_pkt_counts():
    for num_q in num_queues_list:
        for pipesketch_wnd_size in pipesketch_wnd_size_list:
            for pipesketch_num_wnds in pipesketch_num_wnds_list:
                process_avg_queue_depth_pipesketch(
                    num_q, pipesketch_wnd_size, pipesketch_num_wnds
                )


if __name__ == "__main__":
    handle_queue_pkt_counts()
