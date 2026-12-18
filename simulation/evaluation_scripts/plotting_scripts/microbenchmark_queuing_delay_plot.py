##########################################################################
# Microbenchmark experiment: plots the average queuing delay per packet
# rank of all schemes (PipeSketch, Dancing-Q, SP-PIFO, PIFO and FIFO), one
# figure per number of queues and rank distribution (uniform and mixture
# with switch probability 0.0001).
#
# Input:   schemes/<scheme>/results_microbenchmark/<run>_queuing_delays.csv
#          (from microbenchmark_queuing_delay_process.py)
# Output:  figs/microbenchmark_figs/queuing_delays/microbenchmark_queuing_delays_*.png
# Config:  common/config_microbenchmark.py
#
# Usage:
#   python3 microbenchmark_queuing_delay_plot.py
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

################################### Experiment Config ###################################
# The shared simulation parameters are in common/config_microbenchmark.py
# the plots use one tx_util
tx_util = tx_util_list[0]

# distributions shown in the plots; only one switch probability is plotted
random_prio_dist_switch_prob = 0.0001
priority_dist_name_list = [
    UNIFORM_DIST_STR,
    f"{RANDOM_DIST_STR}_{random_prio_dist_switch_prob}",
]

plot_pipesketch = True
plot_sppifo = True
plot_dancingq = True
plot_pifo = True
plot_fifo = True


################################### Plot Funcs ###################################
plt.rcParams.update(
    {
        "legend.fontsize": 19,
    }
)


def plot_queuing_delay(data_dict, plot_mode, fig_name):
    """
    Plot the per-rank queuing delays caused by different scheduling algorithms
    under a specific rank distribution.

    data_dict: A dictionary storing the plotting data for each scheduling
        algoirithm.
    plot_mode: ["sum", "avg"]
    fig_name: figure name
    """

    if plot_mode == "sum":
        time_unit = "ms"
    elif plot_mode == "avg":
        time_unit = r"$\mu$s"
    else:
        raise ValueError(f"Invalid plot mode {plot_mode}")

    marker_size = 8
    sched_index = 0
    for sched, data in data_dict.items():
        X_data = data["CreationPriority"]
        if plot_mode == "sum":
            Y_data = data["QueueingDelay"] / (10**6)
        elif plot_mode == "avg":
            Y_data = data["QueueingDelay"] / data["PktNum"] / (10**3)
        else:
            raise ValueError(f"Invalid plot mode {plot_mode}")

        zorder = 2
        color = None
        marker = None
        alpha_others = 1
        alpha = None
        linewidth = 1.5
        linestyle = None
        sched_lable = None
        if sched == "pipesketch":
            zorder = 2
            color = pipesketch_color
            marker = pipesketch_marker
            sched_lable = "PipeSketch"
        elif sched == "sppifo":
            zorder = 1
            alpha = alpha_others
            linewidth = None
            linestyle = None
            color = sppifo_color
            marker = sppifo_marker
            sched_lable = "SP-PIFO"
        elif sched == "dancingq":
            zorder = 1
            # color = ""
            alpha = alpha_others
            linewidth = None
            linestyle = None
            color = dancingq_color
            marker = dancingq_marker
            sched_lable = "Dancing-Q"
        elif sched == "pifo":
            zorder = 1
            # color = "gray"
            alpha = alpha_others
            linewidth = None
            linestyle = None
            color = pifo_color
            marker = pifo_marker
            sched_lable = "PIFO"
        elif sched == "fifo":
            zorder = 1
            alpha = 1
            linewidth = None
            linestyle = None
            color = fifo_color
            marker = fifo_marker
            sched_lable = "FIFO"

        # plt.plot(Y_data, color=color, alpha=alpha, zorder=zorder, linestyle=linestyle, linewidth=linewidth, label=sched_lable)
        if marker in uniflled_markers:
            plt.scatter(
                X_data,
                Y_data,
                alpha=alpha,
                zorder=zorder,
                marker=marker,
                s=marker_size,
                facecolors=color,
                label=sched_lable,
            )
        else:
            plt.scatter(
                X_data,
                Y_data,
                alpha=alpha,
                zorder=zorder,
                marker=marker,
                s=marker_size,
                facecolors=color,
                edgecolors=color,
                label=sched_lable,
            )
        sched_index += 1

    plt.legend(markerscale=4)
    plt.xlabel("Rank")
    plt.ylabel(f"Queuing Delay ({time_unit})")

    y_lim_max = int(plt.ylim()[1])
    plt.ylim(0, y_lim_max)
    plt.yticks(list(range(y_lim_max + 1)))

    plt.tight_layout()
    os.makedirs(FIG_MICROBENCHMARK_QUEUING_DELAYS_PATH_BASE, exist_ok=True)
    fig_save_path = os.path.join(FIG_MICROBENCHMARK_QUEUING_DELAYS_PATH_BASE, fig_name)
    plt.savefig(fig_save_path, dpi=300)
    plt.close()
    print(f"Plot completes: {fig_save_path}")


################################### Handlers ###################################
def plot_comparison_single_dist(
    num_q, prio_dist, plot_mode, pipesketch_wnd_size, pipesketch_num_wnds
):
    """
    plot_mode: ["sum", "avg"]
    """
    df_dict = dict()
    # (key in df_dict, scheme name of the result files, plot flag)
    schemes_to_plot = [
        ("pipesketch", "pipesketch", plot_pipesketch),
        ("dancingq", "dancingq", plot_dancingq),
        ("sppifo", "sppifo", plot_sppifo),
        ("fifo", "fifo", plot_fifo),
        ("pifo", "priority", plot_pifo),
    ]
    for key, sched, enabled in schemes_to_plot:
        if not enabled:
            continue
        file_path = result_file_path(
            sched,
            num_q,
            prio_dist,
            suffix="_queuing_delays",
            tx_util=tx_util,
            pipesketch_wnd_size=pipesketch_wnd_size,
            pipesketch_num_wnds=pipesketch_num_wnds,
        )
        try:
            df_dict[key] = pd.read_csv(file_path)
        except FileNotFoundError:
            print(f"Failed: loading dataset {file_path}")

    # plot
    fig_name = f"microbenchmark_queuing_delays_datarate_{data_rate}_txutil_{tx_util}_numq_{num_q}_{prio_dist}_wndsize_{pipesketch_wnd_size}_numwnds_{pipesketch_num_wnds}_factora_{pipesketch_factor_a}_{plot_mode}.png"
    plot_queuing_delay(df_dict, plot_mode, fig_name)


############### Runs ###############
def run_plot():
    # plot_mode_list = ["sum", "avg"]
    plot_mode_list = ["avg"]
    for plot_mode in plot_mode_list:
        for num_q in num_queues_list:
            for prio_dist in priority_dist_name_list:
                for pipesketch_wnd_size in pipesketch_wnd_size_list:
                    for pipesketch_num_wnds in pipesketch_num_wnds_list:
                        plot_comparison_single_dist(
                            num_q,
                            prio_dist,
                            plot_mode,
                            pipesketch_wnd_size,
                            pipesketch_num_wnds,
                        )


if __name__ == "__main__":
    run_plot()
