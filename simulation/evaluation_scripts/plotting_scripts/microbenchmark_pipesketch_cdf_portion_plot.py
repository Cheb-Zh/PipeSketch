##########################################################################
# Microbenchmark experiment: plots how PipeSketch splits the rank CDF over
# its 8 queues over the update rounds. At each update round, the portion
# of a queue is derived from the inverse of its smoothed (EWMA) queue
# depth; the figure shows the cumulative portions of the queues over
# 2000 update rounds. One figure per rank distribution (uniform, normal,
# exponential and mixture with switch probability 0.0001).
#
# Input:   schemes/pipesketch/results_microbenchmark/<run>.csv
# Output:  figs/microbenchmark_figs/cdf_portions/microbenchmark_cdf_portions_*.png
# Config:  common/config_microbenchmark.py
#
# Usage:
#   python3 microbenchmark_pipesketch_cdf_portion_plot.py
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
from functools import reduce

import pandas as pd
import numpy as np
import math

################################### Experiment Config ###################################
# The shared simulation parameters are in common/config_microbenchmark.py

# this plot uses only 8 queues
num_queues_list = [8]

# distributions shown in the plots; only one switch probability is plotted
random_prio_dist_switch_prob = 0.0001
priority_dist_name_list = [
    UNIFORM_DIST_STR,
    NORMAL_DIST_STR,
    EXPON_DIST_STR,
    f"{RANDOM_DIST_STR}_{random_prio_dist_switch_prob}",
]

# only these columns of the simulation result are needed
USE_COLS = ["CreationPktIndex", "EnqQueueId", "EnqQueueDepth", "UpdateIndexPort"]


################################### Plot Funcs ###################################

plt.rcParams.update(
    {
        "legend.fontsize": 17,
    }
)


def plot_cdf_portions(df, num_q, fig_name):
    plot_wnd_size_half = 10
    start_index = 5000
    index_range = 2000
    end_index = start_index + index_range
    cdf_portion_cols = [f"cdf_portion_q{i}" for i in range(num_q)]

    cdf_portion_cumsum = df[cdf_portion_cols].cumsum(axis=1)
    # extend plot_wnd_size_half before the start index and after the end index due to the rolling window
    df_tmp = (
        cdf_portion_cumsum.iloc[
            start_index - plot_wnd_size_half : end_index + plot_wnd_size_half
        ]
        .rolling(window=plot_wnd_size_half * 2, center=True)
        .mean()
    )
    # df_tmp = cdf_portion_cumsum

    cmap = plt.get_cmap("Blues")
    levels = np.linspace(0.3, 1, num_q)
    queue_colors = [cmap(level) for level in levels]

    df_plot = df_tmp.loc[start_index:end_index]
    X_data = list(range(len(df_plot)))
    Y_data_lower = [0] * len(df_plot)
    for qid in range(num_q):
        Y_data_upper = df_plot[f"cdf_portion_q{qid}"]
        plt.fill_between(
            X_data,
            Y_data_lower,
            Y_data_upper,
            facecolor=queue_colors[qid % len(queue_colors)],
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
    )
    os.makedirs(FIG_MICROBENCHMARK_CDF_PORTIONS_PATH_BASE, exist_ok=True)
    fig_save_path = os.path.join(FIG_MICROBENCHMARK_CDF_PORTIONS_PATH_BASE, fig_name)
    plt.savefig(fig_save_path, dpi=300)
    plt.close()
    print(f"Plot completes: {fig_save_path}")


################################### Process Funcs ###################################
def process_cdf_portions(df, num_q, fig_name):
    """
    Process the given dataset for computing the CDF portion of each queue
    over packet counts.
    """
    # compute the EWMA on queue depth
    df = df.sort_values(by="CreationPktIndex")
    df["EnqQueueDepth"] += 1
    df["EwmaQueueDepth"] = df.groupby("EnqQueueId")["EnqQueueDepth"].transform(
        lambda s: s.ewm(alpha=1 / 8, adjust=False).mean()
    )

    cols = ["UpdateIndexPort", "EwmaQueueDepth"]  # useful columns
    df_q_list = []

    # get the rows for each queue, which first see an update
    for qid in range(num_q):
        df_q = df[df["EnqQueueId"] == qid].copy()
        is_new_update = df_q["UpdateIndexPort"].diff().eq(1)
        df_q = df_q[is_new_update][cols].rename(
            columns={"EwmaQueueDepth": f"ewma_depth_q{qid}"}
        )
        df_q_list.append(df_q)

    # find and rows with the common update indexes
    common_update_indexes = set(df_q_list[0]["UpdateIndexPort"])
    for qid in range(num_q):
        common_update_indexes &= set(df_q_list[qid]["UpdateIndexPort"])
    filtered_df_q_list = [
        df[df["UpdateIndexPort"].isin(common_update_indexes)].copy() for df in df_q_list
    ]

    # compute the CDF portions and merge the per-queue dataframes into one dataframe
    merged_df = reduce(
        lambda left, right: left.merge(right, on="UpdateIndexPort"), filtered_df_q_list
    )
    ewma_depth_cols = [f"ewma_depth_q{i}" for i in range(num_q)]
    inv = 1 / merged_df[ewma_depth_cols]
    den = inv.sum(axis=1)
    cdf_portion_cols = [f"cdf_portion_q{i}" for i in range(num_q)]
    merged_df[cdf_portion_cols] = inv.div(den, axis=0)
    # print(f"Finished dataset processing: {fig_name}")
    plot_cdf_portions(merged_df, num_q, fig_name)


################################### Handlers ###################################
def handle_cdf_portions():
    for tx_util in tx_util_list:
        for dist in priority_dist_name_list:
            for num_q in num_queues_list:
                for pipesketch_wnd_size in pipesketch_wnd_size_list:
                    for pipesketch_num_wnds in pipesketch_num_wnds_list:
                        file_path = result_file_path(
                            "pipesketch",
                            num_q,
                            dist,
                            tx_util=tx_util,
                            pipesketch_wnd_size=pipesketch_wnd_size,
                            pipesketch_num_wnds=pipesketch_num_wnds,
                        )
                        df = pd.read_csv(file_path, usecols=USE_COLS)
                        fig_name = f"microbenchmark_cdf_portions_datarate_{data_rate}_txutil_{tx_util}_numq_{num_q}_{dist}_wndsize_{pipesketch_wnd_size}_numwnds_{pipesketch_num_wnds}_factora_{pipesketch_factor_a}.png"
                        process_cdf_portions(df, num_q, fig_name)


if __name__ == "__main__":
    handle_cdf_portions()
