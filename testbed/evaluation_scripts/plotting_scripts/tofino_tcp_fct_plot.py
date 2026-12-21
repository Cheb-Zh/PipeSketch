##########################################################################
# TCP flow scheduling (testbed): plots the flow completion time (FCT) of
# each flow under FIFO and PipeSketch, one figure per number of windows of
# PipeSketch, over the flow IDs. All flows have the same size and static
# priorities. The FCT of a flow is the time between its first SYN and its
# first FIN packet; the flow ID follows from its source IP (16.0.x.y).
#
# Input:   results/tofino_fifo_fct_<link_speed>_<tcp_cc>_<num_flows>_flows_size_<flow_size>_run_<run_index>.pcap
#          results/tofino_pipesketch_fct_<link_speed>_<tcp_cc>_<num_flows>_flows_size_<flow_size>_numwnd_<num_wnd>_run_<run_index>.pcap
# Output:  figs/tofino_fct_<link_speed>_<tcp_cc>_<num_flows>_flows_size_<flow_size>_numwnd_<num_wnd>_run_<run_index>.png
# Config:  common/config_tcp.py
#
# Usage (from testbed/):
#   python3 evaluation_scripts/plotting_scripts/tofino_tcp_fct_plot.py
##########################################################################

import os
import sys
from pathlib import Path

# add evaluation_scripts/ to the module search path, for "common"
sys.path.append(str(Path(__file__).resolve().parent.parent))

from common.paths import *
from common.config_tcp import *
from plt_config import *
from plot_utils import *


from scapy.all import rdpcap, IP, TCP
import matplotlib.pyplot as plt
import numpy as np


######################### Global Parameters #########################
# The shared parameters are in common/config_tcp.py

######################### Plot #########################
def plot_func(fcts_pipesketch, fcts_fifo, fig_name):

    marker_size = 25
    plt.scatter(fcts_pipesketch.keys(), 
                fcts_pipesketch.values(), 
                color=pipesketch_color,
                marker=pipesketch_marker,
                s=marker_size, 
                zorder=2, 
                label="PipeSketch")
    plt.scatter(fcts_fifo.keys(), 
                fcts_fifo.values(), 
                color=fifo_color,
                marker=fifo_marker,
                s=marker_size, 
                zorder=1, 
                label="FIFO")
    plt.legend(loc="lower right", markerscale=3)
    plt.xlabel("Flow ID")
    plt.ylabel("FCT (s)")
    plt.ylim(0, 200)
    mid = max(1, num_flows // 2)
    plt.xticks([1, mid, num_flows]) 
    plt.xlim(right=num_flows)
    # xtick_vals = []
    plt.xlim(right=num_flows)
    plt.tight_layout()

    fig_save_path = os.path.join(
        FIG_TOFINO_PATH_BASE, fig_name
    )
    plt.savefig(fig_save_path, dpi=500)
    plt.close()
    print(f"Plot completes: {fig_save_path}")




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
        timestamp = float(pkt.time)
        if flow_id not in flows:
            flows[flow_id] = {
                "first_syn": None,
                "first_fin": None,
            }
        flow = flows[flow_id]
        flags = int(pkt[TCP].flags)
        for flag, field in ((0x02, "first_syn"), (0x01, "first_fin")):
            if flags & flag:
                if flow[field] is None or timestamp < flow[field]:
                    flow[field] = timestamp

    results = {}
    for flow_id, flow in flows.items():
        first_syn, first_fin = flow["first_syn"], flow["first_fin"]
        fct = 0
        if first_syn is not None and first_fin is not None and first_fin >= first_syn:
            fct = first_fin - first_syn
        results[flow_id] = fct
    return results



######################### Handle #########################
def handle():
    results_dir = RESULTS_PATH
    # fifo
    fifo_pcap_file_name = f"tofino_fifo_fct_{link_speed}_{tcp_cc}_{num_flows}_flows_size_{flow_size}_run_{run_index}.pcap"
    fifo_pcap_path = results_dir / fifo_pcap_file_name
    fifo_fcts = compute_fct(fifo_pcap_path)
    # pipesketch
    for num_wnd in num_wnd_list:
        pipesketch_pcap_file_name = f"tofino_pipesketch_fct_{link_speed}_{tcp_cc}_{num_flows}_flows_size_{flow_size}_numwnd_{num_wnd}_run_{run_index}.pcap"
        pipesketch_pcap_path = results_dir / pipesketch_pcap_file_name
        pipesketch_fcts = compute_fct(pipesketch_pcap_path)

        fig_name = f"tofino_fct_{link_speed}_{tcp_cc}_{num_flows}_flows_size_{flow_size}_numwnd_{num_wnd}_run_{run_index}.png"
        plot_func(pipesketch_fcts, fifo_fcts, fig_name)

if __name__ == "__main__":
    handle()
