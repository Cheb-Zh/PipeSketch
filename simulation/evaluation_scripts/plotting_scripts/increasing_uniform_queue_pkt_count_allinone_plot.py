##########################################################################
# Increasing-uniform experiment: plots the share of packets enqueued into
# each queue for PipeSketch and Dancing-Q, for three simulated durations
# (0.005, 0.01 and 0.05 s), all in one figure.
#
# Input:   schemes/<scheme>/results_microbenchmark_increasing_uniform/<run>.csv
# Output:  figs/microbenchmark_figs/increasing_uniform/microbenchmark_increasing_uniform_queue_pkt_counts_allinone_*.png
# Config:  common/config_increasing_uniform.py
#
# Usage:
#   python3 increasing_uniform_queue_pkt_count_allinone_plot.py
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
from matplotlib.patches import Ellipse

import pandas as pd
import numpy as np

################################### Experiment Config ###################################
# The shared simulation parameters are in common/config_increasing_uniform.py
# Parameters specific to this plot:

# only a subset of the simulated durations is plotted
sim_duration_list = [0.005, 0.01, 0.05]


################################### Plot Funcs ###################################
plt.rcParams.update(
    {
        "legend.fontsize": 17,
        # "axes.labelsize": 26,
        # "xtick.labelsize": 26,
        # "ytick.labelsize": 26,
    }
)


def plot_queue_pkt_counts(data_dict_pipesketch, data_dict_dancingq, num_q, fig_name):
    X_data = [i + 1 for i in range(num_q)]
    # plot pipesketch
    for i, (label, Y_data) in enumerate(data_dict_pipesketch.items()):
        marker_edge_width = None
        marker = markers[i]
        if marker == "x":
            marker_edge_width = 2
        plt.plot(
            X_data,
            Y_data,
            zorder=2,
            color="black",
            linestyle=linestyles[i],
            marker=marker,
            markersize=marker_size,
            markeredgewidth=marker_edge_width,
            label=label,
            clip_on=False,
        )
    # plot dancingq
    for i, (label, Y_data) in enumerate(data_dict_dancingq.items()):
        marker_edge_width = None
        marker = markers[i]
        if marker == "x":
            marker_edge_width = 2
        plt.plot(
            X_data,
            Y_data,
            zorder=1,
            color="gray",
            linestyle=linestyles[i],
            marker=marker,
            markersize=marker_size,
            markeredgewidth=marker_edge_width,
            label="_nolegend_",
            clip_on=False,
        )

    plt.legend(ncols=1, loc="upper left")
    plt.xlabel("Queue ID")
    plt.ylabel("Enqueued \nPackets (%)")
    plt.ylim(0, 0.4)
    plt.xticks(range(1, num_q + 1))

    # Callout appearance: font size and line width are in points.
    callout_font_size = 20
    ellipse_line_width = 2
    # Text offsets from the ellipse top in points: (right, up).
    callout_text_offsets = {
        "Global opt.": (70, 0),
        "Local opt.": (0, 12),
    }
    # Ellipse widths use Queue ID units; heights/padding use y-axis units.
    # Set height to a number for a fixed height, or None to fit the curves.
    ellipse_settings = {
        "Global opt.": dict(width=0.4, height=None, min_height=0.085, padding=0.045),
        "Local opt.": dict(width=0.55, height=None, min_height=0.085, padding=0.045),
    }

    # Circle each scheme's curves; the shared legend only describes T.
    # Change x_fraction to move a callout horizontally along the curves.
    ax = plt.gca()
    for text, data, x_fraction, color, text_alignment in [
        ("Global opt.", data_dict_pipesketch, 0.2, "black", "center"),
        ("Local opt.", data_dict_dancingq, 0.80, "gray", "right"),
    ]:
        x = 1 + x_fraction * (num_q - 1)
        y_values = [np.interp(x, X_data, values) for values in data.values()]
        y_low, y_high = min(y_values), max(y_values)
        style = ellipse_settings[text]
        height = style["height"]
        if height is None:
            height = max(y_high - y_low + style["padding"], style["min_height"])
        y_center = (y_low + y_high) / 2
        ax.add_patch(
            Ellipse(
                (x, y_center),
                width=style["width"],
                height=height,
                fill=False,
                edgecolor=color,
                linewidth=ellipse_line_width,
                zorder=3,
            )
        )
        ax.annotate(
            text,
            xy=(x, y_center + height / 2),
            xytext=callout_text_offsets[text],
            textcoords="offset points",
            ha=text_alignment,
            va="bottom",
            fontsize=callout_font_size,
            color=color,
            arrowprops=dict(arrowstyle="-", color=color, linewidth=ellipse_line_width),
        )

    plt.tight_layout()
    os.makedirs(FIG_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE, exist_ok=True)
    fig_save_path = os.path.join(
        FIG_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE, fig_name
    )
    plt.savefig(fig_save_path, dpi=300)
    plt.close()
    print(f"Plot completes: {fig_save_path}")


################################### Process Funcs ###################################
def queue_pkt_shares(scheme, num_q):
    """
    Share of packets enqueued into each queue of the given scheme,
    for each simulation duration, keyed by the legend label.
    """
    data_dict = dict()
    for sim_dur in sim_duration_list:
        # only the queue id column is needed
        df = pd.read_csv(result_file_path(scheme, num_q, sim_dur), usecols=["EnqQueueId"])
        t_val = int(1 / sim_dur)
        data_dict[rf"$T={t_val}$"] = (
            df["EnqQueueId"]
            .value_counts(normalize=True)
            .reindex(range(num_q), fill_value=0)
            .tolist()
        )
    return data_dict


def process_func(num_q):
    data_dict_pipesketch = queue_pkt_shares("pipesketch", num_q)
    data_dict_dancingq = queue_pkt_shares("dancingq", num_q)
    fig_name = f"microbenchmark_increasing_uniform_queue_pkt_counts_allinone_datarate_{data_rate}_txutil_{tx_util}_numq_{num_q}.png"
    plot_queue_pkt_counts(data_dict_pipesketch, data_dict_dancingq, num_q, fig_name)


################################### Handlers ###################################
def handle_queue_pkt_counts():
    for num_q in num_queues_list:
        process_func(num_q)


if __name__ == "__main__":
    handle_queue_pkt_counts()
