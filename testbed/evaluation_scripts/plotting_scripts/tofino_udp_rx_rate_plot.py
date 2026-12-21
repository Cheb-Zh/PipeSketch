##########################################################################
# UDP flow scheduling (testbed): plots the receive rate of each UDP flow
# over time as a heatmap (one row per flow ID), under FIFO and PipeSketch,
# one figure per scheme and number of windows of PipeSketch. The color
# scale goes up to the sending rate of a flow (flow_gen_rate).
#
# Input:   results/tofino_fifo_rx_rate_<link_speed>_udp_<num_flows>_flows_run_<run_index>.csv
#          results/tofino_pipesketch_rx_rate_<link_speed>_udp_<num_flows>_flows_numwnd_<num_wnd>_run_<run_index>.csv
#          (recorded by TRex, columns timestamp_ns and flow_<id>_rx_bps_l1)
# Output:  figs/tofino_fifo_rx_rate_<link_speed>_udp_<num_flows>_flows_run_<run_index>.png
#          figs/tofino_pipesketch_rx_rate_<link_speed>_udp_<num_flows>_flows_numwnd_<num_wnd>_run_<run_index>.png
# Config:  common/config_udp.py
#
# Usage (from testbed/):
#   python3 evaluation_scripts/plotting_scripts/tofino_udp_rx_rate_plot.py
##########################################################################

import sys
from pathlib import Path

# add evaluation_scripts/ to the module search path, for "common"
sys.path.append(str(Path(__file__).resolve().parent.parent))

from common.paths import *
from common.config_udp import *
from plt_config import *
from plot_utils import *


import matplotlib.pyplot as plt
import numpy as np
import pandas as pd
from matplotlib.colors import Normalize

######################### Global Parameters #########################
# The shared parameters are in common/config_udp.py

rate_unit = "Gbps"  # CSV values are already Gbps despite the rx_bps_l1 headers.


######################### Plot #########################

plt.rcParams.update(
    {
        "axes.labelsize": 28,
        "xtick.labelsize": 28,
        "ytick.labelsize": 28,
    }
)


def plot_func(data_df, fig_name, plot_cbar=True):
    """Plot one heatmap row per flow, with elapsed time along the columns."""
    flow_cols = [f"flow_{i}_rx_bps_l1" for i in range(1, num_flows + 1)]
    # Convert nanoseconds to elapsed seconds and round to the nearest second.
    time_s = (
        ((data_df["timestamp_ns"] - data_df["timestamp_ns"].iloc[0]) / 1e9)
        .round()
        .astype(np.int64)
        .to_numpy()
    )
    rates = data_df[flow_cols].to_numpy(dtype=float).T
    # # Place cell boundaries halfway between the rounded sample times.
    # if len(time_s) > 1:
    #     time_edges = np.concatenate((
    #         [0],
    #         (time_s[:-1] + time_s[1:]) / 2,
    #         [time_s[-1] + (time_s[-1] - time_s[-2]) / 2],
    #     ))
    # else:
    #     time_edges = np.array([0, 1])  # Display a lone sample over one second.
    flow_edges = np.arange(0.5, num_flows + 1.5)
    norm = Normalize(vmin=0, vmax=flow_gen_rate)

    fig = plt.figure()

    # Reserve the same space for the colorbar in every figure.
    gs = fig.add_gridspec(
        nrows=1,
        ncols=2,
        width_ratios=[1, 0.06],
        wspace=0.08,
    )

    ax = fig.add_subplot(gs[0, 0])
    cax = fig.add_subplot(gs[0, 1])

    heatmap = ax.pcolormesh(
        time_s,
        np.arange(1, num_flows + 1),
        np.ma.masked_invalid(rates),
        shading="nearest",
        cmap="Blues",
        norm=norm,
    )

    ax.plot(
        [time_s[0], time_s[-1]],
        [flow_edges[0], flow_edges[-1]],
        linewidth=3,
        linestyle="--",
        color="red",
    )

    ax.set_xlabel("Time (s)")
    ax.set_ylabel("Flow ID")
    ax.set_xlim(time_s[0], time_s[-1])
    ax.set_ylim(flow_edges[0], flow_edges[-1])
    ax.set_yticks(np.unique(np.linspace(1, num_flows, min(num_flows, 6), dtype=int)))

    ax.grid(True)

    if plot_cbar:
        cbar = fig.colorbar(
            heatmap,
            cax=cax,
            ticks=[0, 0.5, 1],
            format="%g",
        )
        cbar.set_label(f"Arrival Rate ({rate_unit})")
    else:
        # Keep the reserved space but do not draw anything in it.
        cax.set_visible(False)
    
    fig_save_path = Path(FIG_TOFINO_PATH_BASE) / fig_name
    fig.savefig(
        fig_save_path,
        bbox_inches="tight",
        dpi=300,
    )
    plt.close(fig)

    print(f"Plot completes: {fig_save_path}")


######################### Process #########################
def process_func(csv_path):
    """Read timestamps and per-flow rates in numeric flow-ID order."""
    df = pd.read_csv(csv_path, skipinitialspace=True)
    df.columns = df.columns.str.strip()
    cols = ["timestamp_ns"] + [f"flow_{i}_rx_bps_l1" for i in range(1, num_flows + 1)]
    missing_cols = [col for col in cols if col not in df.columns]
    if missing_cols:
        raise ValueError(f"Missing columns in {csv_path}: {', '.join(missing_cols)}")
    df = df[cols].apply(pd.to_numeric, errors="raise")
    if df.empty:
        raise ValueError(f"No rate samples in {csv_path}")
    if not np.isfinite(df["timestamp_ns"]).all():
        raise ValueError(f"Invalid timestamps in {csv_path}")
    if df["timestamp_ns"].duplicated().any():
        raise ValueError(f"Duplicate timestamps in {csv_path}")
    if not np.isfinite(df[cols[1:]].to_numpy()).any():
        raise ValueError(f"No finite flow rates in {csv_path}")
    return df.sort_values("timestamp_ns").reset_index(drop=True)


######################### Handle #########################
def handle_pipesketch():
    results_dir = RESULTS_PATH
    for num_wnd in num_wnd_list:
        file_name_base = f"tofino_pipesketch_rx_rate_{link_speed}_udp_{num_flows}_flows_numwnd_{num_wnd}_run_{run_index}"
        csv_file_name = f"{file_name_base}.csv"
        csv_path = results_dir / csv_file_name
        df = process_func(csv_path)
        fig_name = f"{file_name_base}.png"
        plot_func(df, fig_name)


def handle_fifo():
    results_dir = RESULTS_PATH
    file_name_base = (
        f"tofino_fifo_rx_rate_{link_speed}_udp_{num_flows}_flows_run_{run_index}"
    )
    csv_file_name = f"{file_name_base}.csv"
    csv_path = results_dir / csv_file_name
    df = process_func(csv_path)
    fig_name = f"{file_name_base}.png"
    plot_func(df, fig_name)


if __name__ == "__main__":
    handle_fifo()
    handle_pipesketch()
