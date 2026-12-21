##########################################################################
# SRPT scheduling with pFabric (testbed): plots the share of the packets
# enqueued into each queue over the whole experiment, for all numbers of
# windows of PipeSketch in one figure.
#
# Input:   results/tofino_pipesketch_queue_bounds_<link_speed>_<tcp_cc>_<num_flows>_flows_pfabric_numwnd_<num_wnd>_seed_<seed>_run_<run_index>.csv
#          (written by the controller, columns packet_count_0..7)
# Output:  figs/tofino_pipesketch_queue_pkt_counts_<link_speed>_<tcp_cc>_<num_flows>_flows_pfabric_seed_<seed>_run_<run_index>.png
# Config:  common/config_pfabric.py
#
# Usage (from testbed/):
#   python3 evaluation_scripts/plotting_scripts/tofino_pfabric_queue_pkt_count_plot.py
##########################################################################


import sys
from pathlib import Path

# add evaluation_scripts/ to the module search path, for "common"
sys.path.append(str(Path(__file__).resolve().parent.parent))

from common.paths import *
from common.config_pfabric import *
from plt_config import *
from plot_utils import *


import matplotlib.pyplot as plt
import pandas as pd
import numpy as np


######################### Global Parameters #########################
# The shared parameters are in common/config_pfabric.py

plot_qids = list(range(num_q))

######################### Plot #########################


plt.rcParams.update(
    {
        "legend.fontsize": 21,
        "axes.labelsize": 25,
        "xtick.labelsize": 26,
        "ytick.labelsize": 26,
    }
)
def plot_func(data_dict, fig_name):
    print(data_dict)
    X_data = [i + 1 for i in range(num_q)]
    bar_width = 0.8 / len(data_dict)
    for i, (label, Y_data) in enumerate(data_dict.items()):
        offset = (i - (len(data_dict) - 1) / 2) * bar_width
        plt.bar(
            [x + offset for x in X_data],
            np.asarray(Y_data) * 100,
            width=bar_width,
            color=colors[i],
            alpha=color_alpha_bar_plot,
            hatch=hatches[i],
            label=label,
            zorder=3,
        )

    plt.legend()
    plt.xlabel("Queue ID")
    plt.ylabel("Enqueued \nPackets (%)")
    plt.ylim(0, 30)
    plt.xlim(0.5, num_q + 0.5)
    plt.xticks(range(1, num_q + 1))

    plt.tight_layout()
    fig_save_path = Path(FIG_TOFINO_PATH_BASE) / fig_name
    plt.savefig(fig_save_path, dpi=300)
    plt.close()
    print(f"Plot completes: {fig_save_path}")





######################### Process #########################
def process_func(df):
    cols = [f"packet_count_{i}" for i in range(num_q)]
    result = df[cols].sum().to_frame(name="packet_count")
    total = result["packet_count"].sum()
    percs = (result["packet_count"] / total if total != 0 else 0.0).to_numpy()
    return percs

######################### Handle #########################
def handle():
    results_dir = RESULTS_PATH
    data_dict = dict()
    for num_wnd in num_wnd_list: 
        file_name = f"tofino_pipesketch_queue_bounds_{link_speed}_{tcp_cc}_{num_flows}_flows_pfabric_numwnd_{num_wnd}_seed_{seed}_run_{run_index}.csv"
        csv_path = results_dir / file_name
        df = pd.read_csv(csv_path)
        # print(df["cycle_ms"].mean())
        # print(df["cycle_ms"].std())
        data_dict[fr"$W_n =${num_wnd}"] = process_func(df)
    fig_name = f"tofino_pipesketch_queue_pkt_counts_{link_speed}_{tcp_cc}_{num_flows}_flows_pfabric_seed_{seed}_run_{run_index}.png"
    plot_func(data_dict, fig_name)


if __name__ == "__main__":
    handle()

    
