##########################################################################
# SRPT scheduling with pFabric (testbed): plots the mean flow completion
# time (FCT) per flow size range under FIFO and PipeSketch, one figure per
# number of windows of PipeSketch. The FCT of each flow is the time between
# its SYN and FIN packets; its size (in KB) is the TCP destination port.
#
# Input:   results/tofino_fifo_fct_<link_speed>_<tcp_cc>_<num_flows>_flows_pfabric_seed_<seed>_run_<run_index>.pcap
#          results/tofino_pipesketch_fct_<link_speed>_<tcp_cc>_<num_flows>_flows_pfabric_numwnd_<num_wnd>_seed_<seed>_run_<run_index>.pcap
# Output:  figs/tofino_fct_<link_speed>_<tcp_cc>_<num_flows>_flows_pfabric_numwnd_<num_wnd>_seed_<seed>_run_<run_index>_histogram.png
# Config:  common/config_pfabric.py
#
# Usage (from testbed/):
#   python3 evaluation_scripts/plotting_scripts/tofino_pfabric_fct_plot.py
##########################################################################

import os
import sys
from pathlib import Path

# add evaluation_scripts/ to the module search path, for "common"
sys.path.append(str(Path(__file__).resolve().parent.parent))

from common.paths import *
from common.config_pfabric import *
from plt_config import *
from plot_utils import *


from scapy.all import rdpcap, IP, TCP
import matplotlib.pyplot as plt
import numpy as np


######################### Global Parameters #########################
# The shared parameters are in common/config_pfabric.py

######################### Plot #########################

def plot_func_single(fcts, scheme, fig_name):
    incomplete_count = sum(flow["fct"] is None for flow in fcts)
    print(f"Number of flows without a valid SYN/FIN pair: {incomplete_count}")
    flows = sorted(
        (flow for flow in fcts if flow["fct"] is not None),
        key=lambda flow: (flow["flow_size"], flow["flow_id"]),
    )
    if not flows:
        raise ValueError("No TCP flows with a valid SYN/FIN pair were found")

    zero_fct_count = sum(flow["fct"] == 0 for flow in fcts)
    print(f"Number of flows with FCT = 0: {zero_fct_count}")

    scatter_size = 5
    # Give every flow its own position so equal sizes remain ordered by flow ID.
    positions = np.arange(len(flows))
    # positions = [flow["flow_size"] for flow in flows]
    plt.scatter(positions, [flow["fct"] for flow in flows], s=scatter_size, zorder=2, label=scheme)
    plt.legend()
    plt.xlabel("Flow size (KB)")
    plt.ylabel("FCT (s)")
    # plt.xscale("log")
    # plt.yscale("log")
    # plt.xlim(0, 100)
    plt.ylim(-1, 40)
    tick_positions = np.linspace(0, len(flows) - 1, min(8, len(flows)), dtype=int)
    # plt.xticks(tick_positions, [flows[i]["flow_size"] for i in tick_positions], rotation=45, ha="right")
    # plt.xlim(-0.5, len(flows) - 0.5)
    plt.tight_layout()

    fig_save_path = os.path.join(
        FIG_TOFINO_PATH_BASE, fig_name
    )
    plt.savefig(fig_save_path, dpi=500)
    plt.close()
    print(f"Plot completes: {fig_save_path}")


# def plot_func_allinone(fifo_fcts, pipesketch_fcts, fig_name):
#     fifo_by_id = {flow["flow_id"]: flow for flow in fifo_fcts if flow["fct"] is not None}
#     pipesketch_by_id = {flow["flow_id"]: flow for flow in pipesketch_fcts if flow["fct"] is not None}
#     common_ids = fifo_by_id.keys() & pipesketch_by_id.keys()
#     print(f"Number of flows completed in both datasets: {len(common_ids)}")
#     if not common_ids:
#         raise ValueError("No flows completed in both FIFO and PipeSketch datasets")
#     for flow_id in common_ids:
#         if fifo_by_id[flow_id]["flow_size"] != pipesketch_by_id[flow_id]["flow_size"]:
#             raise ValueError(f"Flow {flow_id} has different sizes in FIFO and PipeSketch")
#     flow_ids = sorted(
#         common_ids,
#         key=lambda flow_id: (fifo_by_id[flow_id]["flow_size"], flow_id),
#     )

#     # Give every flow its own position so equal sizes remain ordered by flow ID.
#     scatter_size = 5
#     positions = np.arange(len(flow_ids))
#     positions = [fifo_by_id[i]["flow_size"] for i in flow_ids]

#     def compute_fct_ratio(fct_fifo, fct_pipesketch):
#         return (fct_fifo - fct_pipesketch) / fct_pipesketch

#     Y_data = [compute_fct_ratio(fifo_by_id[i]["fct"], pipesketch_by_id[i]["fct"]) for i in flow_ids]
#     plt.scatter(positions, Y_data, s=scatter_size)

#     # plt.scatter(positions, [fifo_by_id[i]["fct"] for i in flow_ids], s=scatter_size, zorder=2, label="FIFO")
#     # plt.scatter(positions, [pipesketch_by_id[i]["fct"] for i in flow_ids], s=scatter_size, zorder=3, label="PipeSketch")

#     plt.legend()
#     plt.xlabel("Flow size (KB)")
#     plt.ylabel("FCT (s)")
#     plt.xscale("log")
#     # plt.yscale("log")
#     plt.yscale("symlog", linthresh=0.01)
#     plt.xlim(0)
#     # plt.ylim(-1, 40)
#     # tick_positions = np.linspace(0, len(flows) - 1, min(8, len(flows)), dtype=int)
#     # plt.xticks(tick_positions, [flows[i]["flow_size"] for i in tick_positions], rotation=45, ha="right")
#     # plt.xlim(-0.5, len(flows) - 0.5)
#     plt.tight_layout()

#     fig_save_path = os.path.join(
#         FIG_TOFINO_PATH_BASE, fig_name
#     )
#     plt.savefig(fig_save_path, dpi=500)
#     plt.close()
#     print(f"Plot completes: {fig_save_path}")




def plot_func_histogram(fifo_fcts, pipesketch_fcts, fig_name, size_bins=None):
    """Plot mean FCT per size bin using each dataset independently.

    Sizes and bin edges are in KB. Bins exclude their lower edge and include
    their upper edge. Bins empty in both datasets are omitted; a dataset
    with no completed flows in a bin has no bar for that bin. This is a grouped bar chart
    of mean FCT, rather than a histogram of flow counts.
    """
    if size_bins is None:
        size_bins = [0, 10, 100, 1000, 10000, np.inf]
    edges = np.asarray(size_bins, dtype=float)
    if (edges.ndim != 1 or len(edges) < 2 or np.isnan(edges).any()
            or not np.all(edges[1:] > edges[:-1])):
        raise ValueError("size_bins must contain at least two strictly increasing edges")

    fifo_flows = [flow for flow in fifo_fcts if flow["fct"] is not None]
    pipesketch_flows = [flow for flow in pipesketch_fcts if flow["fct"] is not None]
    if not fifo_flows and not pipesketch_flows:
        raise ValueError("No completed flows in either dataset")

    fifo_sizes = np.array([flow["flow_size"] for flow in fifo_flows])
    pipesketch_sizes = np.array([flow["flow_size"] for flow in pipesketch_flows])
    fifo_values = np.array([flow["fct"] for flow in fifo_flows])
    pipesketch_values = np.array([flow["fct"] for flow in pipesketch_flows])
    for sizes in (fifo_sizes, pipesketch_sizes):
        if np.any(sizes <= edges[0]) or np.any(sizes > edges[-1]):
            raise ValueError("size_bins must cover all completed flow sizes (lower edge is exclusive)")

    def format_size(value):
        if value > 0 and np.isfinite(value):
            exponent = int(round(np.log10(value)))
            if np.isclose(value, 10.0 ** exponent, rtol=1e-10, atol=0):
                return rf"10^{{{exponent}}}"
        return f"{value:g}"

    labels, fifo_means, pipesketch_means = [], [], []
    fifo_stds, pipesketch_stds = [], []
    for lower, upper in zip(edges[:-1], edges[1:]):
        fifo_mask = (fifo_sizes > lower) & (fifo_sizes <= upper)
        pipesketch_mask = (pipesketch_sizes > lower) & (pipesketch_sizes <= upper)
        fifo_count = int(fifo_mask.sum())
        pipesketch_count = int(pipesketch_mask.sum())
        if fifo_count == 0 and pipesketch_count == 0:
            continue
        size_label = (
            rf"$> {format_size(lower)}$" if np.isposinf(upper)
            else rf"$({format_size(lower)}, {format_size(upper)}]$"
        )
        # labels.append(f"{size_label}\n(P={pipesketch_count}, F={fifo_count})")
        labels.append(f"{size_label}")
        print(f"P={pipesketch_count}, F={fifo_count}")
        # Population standard deviation of each dataset's flows in this bin.
        for values, mask, means, stds in (
            (fifo_values, fifo_mask, fifo_means, fifo_stds),
            (pipesketch_values, pipesketch_mask, pipesketch_means, pipesketch_stds),
        ):
            means.append(values[mask].mean() if mask.any() else np.nan)
            stds.append(values[mask].std(ddof=0) if mask.any() else np.nan)

    print(f"FIFO: {fifo_means}")
    print(f"pipesketch: {pipesketch_means}")
    ratios = np.array(fifo_means) / np.array(pipesketch_means)
    print(f"ratios 1: {ratios}")
    ratios = (np.array(fifo_means) - np.array(pipesketch_means)) / np.array(fifo_means)
    print(f"ratios 2: {ratios}")

    positions = np.arange(len(labels))
    width = 0.38
    fig, ax = plt.subplots()
    for means, stds, offset, label, color, hatch in (
        (pipesketch_means, pipesketch_stds, -width / 2, "PipeSketch", pipesketch_color, pipesketch_hatch),
        (fifo_means, fifo_stds, width / 2, "FIFO", fifo_color, fifo_hatch),
    ):
        present = ~np.isnan(means)
        ax.bar(positions[present] + offset, np.asarray(means)[present], width,
               yerr=np.asarray(stds)[present], capsize=4, ecolor="black",
               label=label, color=color, alpha=color_alpha_bar_plot,hatch=hatch,)
    ax.set_xticks(positions, labels, fontsize=18)
    ax.set_xlabel("Flow Size Range (KB)")
    ax.set_ylabel("FCT (s)")
    # ax.set_yscale("log")
    ax.set_ylim(0, 50)
    ax.legend()
    ax.grid(axis="x", visible=False)
    fig.tight_layout()
    fig_save_path = os.path.join(FIG_TOFINO_PATH_BASE, fig_name)
    fig.savefig(fig_save_path, dpi=500)
    plt.close(fig)
    print(f"Plot completes: {fig_save_path} ({len(fifo_flows)} FIFO, {len(pipesketch_flows)} PipeSketch completed flows)")


######################### Process #########################
def compute_fct(pcap_path):
    """Return per-flow first-FIN minus first-SYN time in seconds.

    Only packets from 16.0.0.0/16 are considered. FCT is None when either
    flag is missing or the first FIN precedes the first SYN.
    """
    pkts = rdpcap(str(pcap_path))
    print(f"number of pkts: {len(pkts)}")
    flows = {}
    for pkt in pkts:
        if IP not in pkt or TCP not in pkt:
            continue
        octets = [int(octet) for octet in pkt[IP].src.split(".")]
        if octets[:2] != [16, 0]:
            continue
        flow_id = octets[2] * 256 + octets[3]
        flow_size = int(pkt[TCP].dport)
        timestamp = float(pkt.time)
        if flow_id not in flows:
            flows[flow_id] = {
                "flow_size": flow_size,
                "first_syn": None,
                "first_fin": None,
            }
        flow = flows[flow_id]
        if flow["flow_size"] != flow_size:
            raise ValueError(f"Flow {flow_id} has inconsistent TCP-dport flow sizes")
        flags = int(pkt[TCP].flags)
        for flag, field in ((0x02, "first_syn"), (0x01, "first_fin")):
            if flags & flag:
                if flow[field] is None or timestamp < flow[field]:
                    flow[field] = timestamp

    results = []
    for flow_id, flow in flows.items():
        first_syn, first_fin = flow["first_syn"], flow["first_fin"]
        fct = None
        if first_syn is not None and first_fin is not None and first_fin >= first_syn:
            fct = first_fin - first_syn
        results.append({"flow_id": flow_id, "flow_size": flow["flow_size"], "fct": fct})
    return results

######################### Handle #########################
# def handle_fifo():
#     results_dir = RESULTS_PATH
#     fifo_pcap_file_name = f"tofino_fifo_fct_{link_speed}_{tcp_cc}_{num_flows}_flows_pfabric.pcap"
#     fifo_pcap_path = results_dir / fifo_pcap_file_name
#     fifo_fcts = compute_fct(fifo_pcap_path)
#     fig_name = f"tofino_fct_{link_speed}_{tcp_cc}_{num_flows}_flows_pfabric_fifo.png"
#     plot_func_single(fifo_fcts, "FIFO", fig_name)
    
# def handle_pipesketch():
#     results_dir = RESULTS_PATH
#     for num_wnd in num_wnd_list:
#         pipesketch_pcap_file_name = f"tofino_pipesketch_fct_{link_speed}_{tcp_cc}_{num_flows}_flows_pfabric_numwnd_{num_wnd}.pcap"
#         pipesketch_pcap_path = results_dir / pipesketch_pcap_file_name
#         pipesketch_fcts = compute_fct(pipesketch_pcap_path)
#         fig_name = f"tofino_fct_{link_speed}_{tcp_cc}_{num_flows}_flows_pfabric_numwnd_{num_wnd}_pipesketch.png"
#         plot_func_single(pipesketch_fcts, "PipeSketch", fig_name)

    
def handle_allinone():
    results_dir = RESULTS_PATH
    # fifo
    fifo_pcap_file_name = f"tofino_fifo_fct_{link_speed}_{tcp_cc}_{num_flows}_flows_pfabric_seed_{seed}_run_{run_index}.pcap"
    fifo_pcap_path = results_dir / fifo_pcap_file_name
    fifo_fcts = compute_fct(fifo_pcap_path)
    # pipesketch
    for num_wnd in num_wnd_list:
        pipesketch_pcap_file_name = f"tofino_pipesketch_fct_{link_speed}_{tcp_cc}_{num_flows}_flows_pfabric_numwnd_{num_wnd}_seed_{seed}_run_{run_index}.pcap"
        pipesketch_pcap_path = results_dir / pipesketch_pcap_file_name
        pipesketch_fcts = compute_fct(pipesketch_pcap_path)

        fig_name = f"tofino_fct_{link_speed}_{tcp_cc}_{num_flows}_flows_pfabric_numwnd_{num_wnd}_seed_{seed}_run_{run_index}.png"
        histogram_fig_name = f"{Path(fig_name).stem}_histogram.png"
        size_bins = [0, 100, 1000, 10000, np.inf]
        plot_func_histogram(fifo_fcts, pipesketch_fcts, histogram_fig_name, size_bins)


if __name__ == "__main__":
    # handle_fifo()
    # handle_pipesketch()
    handle_allinone()
