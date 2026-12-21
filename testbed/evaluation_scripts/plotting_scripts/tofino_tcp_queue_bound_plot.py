##########################################################################
# TCP flow scheduling (testbed): plots the queue bounds of PipeSketch over
# time, one figure per number of windows. Each line is the mean bound of a
# queue over non-overlapping intervals of time_interval_s seconds, and the
# shaded band its standard deviation.
#
# Input:   results/tofino_pipesketch_queue_bounds_<link_speed>_<tcp_cc>_<num_flows>_flows_size_<flow_size>_numwnd_<num_wnd>_run_<run_index>.csv
#          (written by the controller, columns timestamp_ns and bound_0..7; rows
#          without queue bounds and the idle period before the traffic are removed)
# Output:  figs/tofino_pipesketch_queue_bounds_<link_speed>_<tcp_cc>_<num_flows>_flows_size_<flow_size>_numwnd_<num_wnd>_run_<run_index>.png
# Config:  common/config_tcp.py
#
# Usage (from testbed/):
#   python3 evaluation_scripts/plotting_scripts/tofino_tcp_queue_bound_plot.py
##########################################################################

import sys
from pathlib import Path

# add evaluation_scripts/ to the module search path, for "common"
sys.path.append(str(Path(__file__).resolve().parent.parent))

from common.paths import *
from common.config_tcp import *
from plt_config import *
from plot_utils import *


import matplotlib.pyplot as plt
import pandas as pd
import numpy as np


######################### Global Parameters #########################
# The shared parameters are in common/config_tcp.py

plot_qids = list(range(num_q))
# plot_qids = [1, 5, 7]
time_interval_s = 5  # duration of each non-overlapping averaging interval
# the idle period before the traffic starts must begin within this many rows of the CSV
max_rows_before_idle = 10

######################### Plot #########################


plt.rcParams.update(
    {
        "legend.fontsize": 17,
    }
)


def plot_func(df, fig_name):
    elapsed_ns = df["elapsed_ns"]
    interval_ns = int(time_interval_s * 10**9)
    bin_ids = (elapsed_ns // interval_ns).astype(int)
    bound_cols = [f"bound_{qid}" for qid in plot_qids]
    grouped = df[bound_cols].groupby(bin_ids)

    # Keep empty intervals as gaps; single-sample intervals have no visible band.
    bins = range(bin_ids.min(), bin_ids.max() + 1)
    means = grouped.mean().reindex(bins)
    stds = grouped.std().fillna(0).reindex(bins)
    X_data = means.index.to_numpy() * time_interval_s

    cmap = plt.get_cmap("cubehelix")
    levels = np.linspace(0.2, 0.8, num_q)    
    queue_colors = [cmap(level) for level in levels]


    fig, ax = plt.subplots()
    for qid in plot_qids:
        Y_data = means[f"bound_{qid}"].to_numpy()
        Y_std = stds[f"bound_{qid}"].to_numpy()
        line, = ax.plot(X_data, 
                        Y_data, 
                        color=queue_colors[qid], 
                        linewidth=3,
                        label=f"Q {qid + 1}")
        ax.fill_between(
            X_data, Y_data - Y_std, Y_data + Y_std,
            color=line.get_color(), alpha=0.2, linewidth=0,
        )

    ax.legend(
        loc="lower center",
        bbox_to_anchor=(0.5, 0.95),
        ncol=4,
        frameon=False,
        columnspacing=0.5,
        labelspacing=0.1,
    )    
    ax.set_xlabel("Time (s)")
    ax.set_ylabel("Queue Bound")
    ax.set_xlim(0, 150)
    ax.set_ylim(-50, 1000)
    fig.tight_layout()

    fig_save_path = Path(FIG_TOFINO_PATH_BASE) / fig_name
    fig.savefig(fig_save_path, dpi=500)
    plt.close(fig)
    print(f"Plot completes: {fig_save_path}")




######################### Process #########################
def process_func(csv_path):
    """Read the queue bounds of the controller CSV.

    Rows without queue bounds (updates skipped because the interval had no
    queue-depth samples) are removed.
    """
    df = pd.read_csv(csv_path)
    bound_cols = [f"bound_{i}" for i in range(num_q)]
    has_bounds = df[bound_cols].notna().any(axis=1)
    num_rows = len(df)

    # the idle period: skipped updates that begin within the first rows
    start = 0
    no_bounds_pos = np.flatnonzero(~has_bounds.to_numpy())
    if len(no_bounds_pos) and no_bounds_pos[0] < max_rows_before_idle:
        after_idle = np.flatnonzero(has_bounds.to_numpy()[no_bounds_pos[0]:])
        if len(after_idle) == 0:
            raise ValueError(f"No queue bounds after the idle period in {csv_path}")
        start = no_bounds_pos[0] + after_idle[0]

    df = df.iloc[start:]
    df = df[has_bounds.iloc[start:]]
    df["elapsed_ns"] = df["timestamp_ns"] - df["timestamp_ns"].iloc[0]
    print(f"{csv_path.name}: removed {num_rows - len(df)} of {num_rows} rows "
          f"({start} before the traffic started), traffic lasts {df['elapsed_ns'].iloc[-1] / 1e9:.1f} s")
    return df[["elapsed_ns"] + bound_cols].reset_index(drop=True)

######################### Handle #########################
def handle():
    results_dir = RESULTS_PATH
    for num_wnd in num_wnd_list:
        file_name_base = f"tofino_pipesketch_queue_bounds_{link_speed}_{tcp_cc}_{num_flows}_flows_size_{flow_size}_numwnd_{num_wnd}_run_{run_index}"
        csv_file_name = f"{file_name_base}.csv"
        csv_path = results_dir / csv_file_name
        df = process_func(csv_path)
        fig_name = f"{file_name_base}.png"
        plot_func(df, fig_name)


if __name__ == "__main__":
    handle()

    
