##########################################################################
# SRPT scheduling with pFabric (testbed): plots the number of active
# (unfinished) flows over time under FIFO and PipeSketch, one figure per
# number of windows of PipeSketch. All flows are assumed to start at time 0.
#
# Input:   results/tofino_fifo_fct_<link_speed>_<tcp_cc>_<num_flows>_flows_pfabric_seed_<seed>_run_<run_index>.pcap
#          results/tofino_pipesketch_fct_<link_speed>_<tcp_cc>_<num_flows>_flows_pfabric_numwnd_<num_wnd>_seed_<seed>_run_<run_index>.pcap
# Output:  figs/tofino_num_flows_actived_<link_speed>_<tcp_cc>_<num_flows>_flows_pfabric_numwnd_<num_wnd>_seed_<seed>_run_<run_index>.png
# Config:  common/config_pfabric.py
#
# Usage (from testbed/):
#   python3 evaluation_scripts/plotting_scripts/tofino_pfabric_num_flows_over_time.py
##########################################################################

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

num_flows_unit = 1000
num_flows_unit_str = r"$\times 10^3$"

######################### Plot #########################

def plot_func(fifo_fcts, pipesketch_fcts, fig_name):
    """Plot unfinished flows assuming all ``num_flows`` start at time zero.

    Inputs contain completed-flow durations in seconds. Flows without a
    valid completion record remain unfinished throughout the plotted range.
    """
    series = []
    for label, fcts, color, linestyle in (
        ("PipeSketch", pipesketch_fcts, pipesketch_color, "-"),
        ("FIFO", fifo_fcts, fifo_color, "--"),
    ):
        completion_times = np.asarray(fcts, dtype=float)
        if (completion_times.ndim != 1
                or not np.isfinite(completion_times).all()
                or np.any(completion_times < 0)):
            raise ValueError(f"{label} FCTs must be finite, nonnegative durations")
        if len(completion_times) > num_flows:
            raise ValueError(f"{label} has more completed flows than num_flows")
        series.append((label, np.sort(completion_times), color, linestyle))

    # Use a common timeline so both curves extend to the last completion.
    times = np.unique(np.concatenate(([0.0], *(fcts for _, fcts, _, _ in series))))
    if times[-1] == 0:
        times = np.append(times, 1.0)

    fig, ax = plt.subplots()
    for label, completion_times, color, linestyle in series:
        unfinished = num_flows - np.searchsorted(completion_times, times, side="right")
        unfinished = unfinished / num_flows_unit
        ax.step(times, unfinished, where="post", label=label, color=color, linestyle=linestyle, linewidth=3)
    ax.set_xlabel("Time (s)")
    ax.set_ylabel(f"# of Active \nFlows ({num_flows_unit_str})")
    ax.set_xlim(0, 40)
    ax.set_ylim(0, int(num_flows / num_flows_unit))
    ax.legend()
    fig.tight_layout()
    fig_save_path = Path(FIG_TOFINO_PATH_BASE) / fig_name
    fig.savefig(fig_save_path, dpi=300)
    plt.close(fig)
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
            results.append(fct)
    return results



######################### Handle #########################
def handle():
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

        fig_name = f"tofino_num_flows_actived_{link_speed}_{tcp_cc}_{num_flows}_flows_pfabric_numwnd_{num_wnd}_seed_{seed}_run_{run_index}.png"
        plot_func(fifo_fcts, pipesketch_fcts, fig_name)


if __name__ == "__main__":
    handle()
