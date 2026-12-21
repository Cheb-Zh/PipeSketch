##########################################################################
# SRPT scheduling with pFabric (testbed): plots the share of the ranks
# assigned to each queue (cumulative, stacked) over the first 300 queue
# bound updates of PipeSketch, one figure per number of windows.
#
# Input:   results/tofino_pipesketch_queue_bounds_<link_speed>_<tcp_cc>_<num_flows>_flows_pfabric_numwnd_<num_wnd>_seed_<seed>_run_<run_index>.csv
#          (written by the controller, columns share_0..7)
# Output:  figs/tofino_pipesketch_cdf_partition_<link_speed>_<tcp_cc>_<num_flows>_flows_pfabric_numwnd_<num_wnd>_seed_<seed>_run_<run_index>.png
# Config:  common/config_pfabric.py
#
# Usage (from testbed/):
#   python3 evaluation_scripts/plotting_scripts/tofino_pfabric_cdf_portion_plot.py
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
        "legend.fontsize": 17,
    }
)


def plot_func(df, fig_name):
    cdf_portion_cols = [f"share_{i}" for i in range(num_q)]
    cdf_portion_cumsum = df[cdf_portion_cols].cumsum(axis=1)

    # plot_wnd_size_half = 1
    # start_index = plot_wnd_size_half
    # index_range = 300
    # end_index = start_index + index_range
    # extend plot_wnd_size_half before the start index and after the end index due to the rolling window
    # df_tmp = (
    #     cdf_portion_cumsum.iloc[
    #         start_index - plot_wnd_size_half : end_index + plot_wnd_size_half
    #     ]
    #     .rolling(window=plot_wnd_size_half * 2, center=True)
    #     .mean()
    # )
    
    start_index = 0
    index_range = 300
    end_index = start_index + index_range


    df_tmp = cdf_portion_cumsum
    df_plot = df_tmp.loc[start_index:end_index]
    X_data = list(range(len(df_plot)))
    Y_data_lower = [0] * len(df_plot)

    cmap = plt.get_cmap("Blues")
    levels = np.linspace(0.3, 1, num_q)
    queue_colors = [cmap(level) for level in levels]

    # Patterns provide an additional cue when colors are printed in grayscale.
    queue_hatches = ["//", "\\\\", "||", "--", "xx", "++", "oo", ".."]
    for qid in range(num_q):
        Y_data_upper = df_plot[f"share_{qid}"]
        plt.fill_between(
            X_data,
            Y_data_lower,
            Y_data_upper,
            facecolor=queue_colors[qid % len(queue_colors)],
            # hatch=queue_hatches[qid % len(queue_hatches)],
            edgecolor="black",
            linewidth=0.5,
            alpha=1,
            label=f"Q{qid + 1}",
        )
        Y_data_lower = Y_data_upper

    plt.ylim(0, 1)
    plt.xlim(0, index_range)
    plt.xlabel("Update Round")
    plt.ylabel("Cumulative \nProbability Mass")
    plt.tight_layout(rect=[0, 0, 1, 0.9])
    plt.legend(
        loc="lower center",
        bbox_to_anchor=(0.5, 0.95),
        ncol=4,
        frameon=False,
        columnspacing=0.5,
        labelspacing=0.1,
    )
    fig_save_path = Path(FIG_TOFINO_PATH_BASE) / fig_name
    plt.savefig(fig_save_path, dpi=300)
    plt.close()
    print(f"Plot completes: {fig_save_path}")




######################### Process #########################
def compute_queue_counts(df):
    cols = [f"packet_count_{i}" for i in range(num_q)]
    result = df[cols].sum().to_frame(name="packet_count")
    total = result["packet_count"].sum()
    result["fraction"] = result["packet_count"] / total if total != 0 else 0.0
    print(total)
    print(result)

def process_func(csv_path):
    df = pd.read_csv(csv_path)
    cols = ["cycle"] + [f"share_{i}" for i in range(num_q)]
    compute_queue_counts(df)
    df = df[cols]
    return df

######################### Handle #########################
def handle():
    results_dir = RESULTS_PATH
    for num_wnd in num_wnd_list: 
        file_name_base = f"tofino_pipesketch_queue_bounds_{link_speed}_{tcp_cc}_{num_flows}_flows_pfabric_numwnd_{num_wnd}_seed_{seed}_run_{run_index}"
        csv_file_name = f"{file_name_base}.csv"
        csv_path = results_dir / csv_file_name
        df = process_func(csv_path)
        fig_name = f"tofino_pipesketch_cdf_partition_{link_speed}_{tcp_cc}_{num_flows}_flows_pfabric_numwnd_{num_wnd}_seed_{seed}_run_{run_index}.png"
        plot_func(df, fig_name)


if __name__ == "__main__":
    handle()

    
