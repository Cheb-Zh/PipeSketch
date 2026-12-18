##########################################################################
# Shared parameters for processing and plotting the pFabric experiment.
#
# The values MUST match the simulation settings in
#   - schemes/config_pfabric.sh
#   - schemes/config_pfabric_{websearch,datamining}.sh
#   - schemes/<scheme>/dcn_pfabric_{websearch,datamining}_run.sh
#   - ns-3/scratch/dcn-pfabric/dcn-pfabric.cc (network setup, end time)
#
# Parameters that differ between the processing/plotting scripts are
# set in the individual scripts instead.
##########################################################################

import os

from common.paths import (
    NS3_PIPESKETCH_RESULT_DCN_PFABRIC_PATH_BASE,
    NS3_DANCINGQ_RESULT_DCN_PFABRIC_PATH_BASE,
    NS3_SPPIFO_RESULT_DCN_PFABRIC_PATH_BASE,
    NS3_PIFO_RESULT_DCN_PFABRIC_PATH_BASE,
    NS3_FIFO_RESULT_DCN_PFABRIC_PATH_BASE,
    NS3_DCTCP_RESULT_DCN_PFABRIC_PATH_BASE,
)
from common.constants import DcnSimConfig

##################### simulation parameters #####################
# schemes/config_pfabric.sh
sim_seed = 1

# simulated time: ns-3/scratch/dcn-pfabric/dcn-pfabric.cc (stopTimeSecond)
sim_start_ts_s = 0
sim_end_ts_s = 0.05
sim_start_ts_ns = sim_start_ts_s * 10**9
sim_end_ts_ns = sim_end_ts_s * 10**9

# data center network setup: ns-3/scratch/dcn-pfabric/dcn-pfabric.cc
link_rate_spine_leaf = 400 * 10**9  # bps
link_rate_leaf_server = 100 * 10**9  # bps
n_spine = 4
n_leaf = 8
n_servers_per_leaf = 16

# flow size distributions and their mean flow inter-arrival times (ns),
# mapped to the resulting link utilization
# schemes/config_pfabric_{websearch,datamining}.sh
FLOW_EXPON_MEAN_LINK_UTIL_MAP = {
    "websearch": {
        7000: 0.2,
        4500: 0.3,
        3200: 0.4,
        2500: 0.5,
        2000: 0.6,
        1500: 0.7,
        1200: 0.8,
    },
    "datamining": {
        13000: 0.2,
        7400: 0.3,
        5500: 0.4,
        4000: 0.5,
        2800: 0.6,
        1700: 0.7,
        1000: 0.8,
    },
}
DIST_FLOW_SIZE_LIST = list(FLOW_EXPON_MEAN_LINK_UTIL_MAP.keys())

# scheduling related parameters: schemes/config_pfabric.sh
num_q = 8  # default of dcn-pfabric.cc
shared_buffer_ratio = 0
enable_pfabric_perflow_tagging = False
pfabric_str = "pfabric_perflow" if enable_pfabric_perflow_tagging else "pfabric_perpkt"

# pipesketch configs: schemes/pipesketch/dcn_pfabric_{websearch,datamining}_run.sh
pipesketch_value_bit_width = 32
pipesketch_factor_a = 32
# window sizes and numbers of windows simulated for each flow size distribution
PIPESKETCH_WND_SIZE_LIST = {
    "websearch": [10, 20, 30, 40, 50],
    "datamining": [10],
}
PIPESKETCH_NUM_WNDS_LIST = {
    "websearch": [1, 2, 3, 4, 5, 6],
    "datamining": [1],
}

# dancingq configs: schemes/dancingq/dcn_pfabric_{websearch,datamining}_run.sh
# window sizes simulated for each flow size distribution
DANCINGQ_WND_SIZE_LIST = {
    "websearch": [10, 100],
    "datamining": [10],
}

# schemes simulated in this experiment
SCHEME_LIST = ["pipesketch", "dancingq", "sppifo", "priority", "fifo", "dctcp"]

# number of simulation results processed in parallel
NUM_WORKERS = int(os.environ.get("NUM_WORKERS", min(8, os.cpu_count() or 1)))

##################### result files #####################
RESULT_DIRS = {
    "pipesketch": NS3_PIPESKETCH_RESULT_DCN_PFABRIC_PATH_BASE,
    "dancingq": NS3_DANCINGQ_RESULT_DCN_PFABRIC_PATH_BASE,
    "sppifo": NS3_SPPIFO_RESULT_DCN_PFABRIC_PATH_BASE,
    "priority": NS3_PIFO_RESULT_DCN_PFABRIC_PATH_BASE,
    "fifo": NS3_FIFO_RESULT_DCN_PFABRIC_PATH_BASE,
    "dctcp": NS3_DCTCP_RESULT_DCN_PFABRIC_PATH_BASE,
}


def l4_proto_of(scheme):
    """Transport protocol string of the given scheme, as used in file names."""
    if scheme == "fifo":
        return "newreno"
    if scheme == "dctcp":
        return ""
    return pfabric_str


def sim_configs(scheme, dist_flow_size):
    """
    All simulation configurations of the given scheme and flow size
    distribution, one per simulation run.
    """
    if scheme not in RESULT_DIRS:
        raise RuntimeError(f"Unknown scheme: {scheme}")
    configs = []
    for flow_expon_mean in FLOW_EXPON_MEAN_LINK_UTIL_MAP[dist_flow_size]:
        common = dict(sim_seed=sim_seed, l4_proto=l4_proto_of(scheme))
        if scheme in ("pipesketch", "dancingq", "sppifo"):
            common.update(num_q=num_q, shared_buffer_ratio=shared_buffer_ratio)

        if scheme == "pipesketch":
            for wnd_size in PIPESKETCH_WND_SIZE_LIST[dist_flow_size]:
                for num_wnds in PIPESKETCH_NUM_WNDS_LIST[dist_flow_size]:
                    configs.append(
                        DcnSimConfig(
                            scheme,
                            dist_flow_size,
                            flow_expon_mean,
                            pipesketch_value_bit_width=pipesketch_value_bit_width,
                            pipesketch_factor_a=pipesketch_factor_a,
                            pipesketch_wnd_size=wnd_size,
                            pipesketch_num_wnds=num_wnds,
                            **common,
                        )
                    )
        elif scheme == "dancingq":
            for wnd_size in DANCINGQ_WND_SIZE_LIST[dist_flow_size]:
                configs.append(
                    DcnSimConfig(
                        scheme,
                        dist_flow_size,
                        flow_expon_mean,
                        dancingq_window_size=wnd_size,
                        **common,
                    )
                )
        else:
            configs.append(DcnSimConfig(scheme, dist_flow_size, flow_expon_mean, **common))
    return configs


def result_base_name(c):
    """
    Name of the result directory of one simulation run, e.g.
    websearch_sppifo_pfabric_perpkt_numq_8_sharedbufferratio_0_flowexponmean_1200_seed_1
    (see the outputDirName in ns-3/scratch/dcn-pfabric/dcn-pfabric.cc).
    The merged files of the run are named <base name>_fct.csv and
    <base name>_link_util.csv.
    """
    s = c.scheduling_scheme
    tail = f"flowexponmean_{c.flow_expon_mean}_seed_{c.sim_seed}"
    buffer = f"numq_{c.num_q}_sharedbufferratio_{c.shared_buffer_ratio}"
    if s == "pipesketch":
        return (
            f"{c.dist_flow_size}_{s}_valuebitwidth_{c.pipesketch_value_bit_width}_"
            f"factora_{c.pipesketch_factor_a}_wndsize_{c.pipesketch_wnd_size}_"
            f"numwnds_{c.pipesketch_num_wnds}_{c.l4_proto}_{buffer}_{tail}"
        )
    if s == "dancingq":
        return (
            f"{c.dist_flow_size}_{s}_wndsize_{c.dancingq_window_size}_"
            f"{c.l4_proto}_{buffer}_{tail}"
        )
    if s == "sppifo":
        return f"{c.dist_flow_size}_{s}_{c.l4_proto}_{buffer}_{tail}"
    if s in ("priority", "fifo"):
        return f"{c.dist_flow_size}_{s}_{c.l4_proto}_{tail}"
    if s == "dctcp":
        return f"{c.dist_flow_size}_{s}_{tail}"
    raise RuntimeError(f"Unknown scheme: {s}")


def summary_file_path(scheme, dist_flow_size):
    """
    Path of the per-scheme summary file (average FCT, percentiles, ...) of
    all runs, written by dcn_pfabric_avg_fct_process.py.
    """
    if scheme in ("fifo", "dctcp"):
        name = f"{dist_flow_size}_{scheme}_fct_results.csv"
    else:
        name = f"{dist_flow_size}_{scheme}_fct_{pfabric_str}_results.csv"
    return os.path.join(RESULT_DIRS[scheme], name)


def parse_args(argv, valid_schemes=SCHEME_LIST):
    """
    Parse the command line arguments of the processing/plotting scripts.
    Each argument is either a flow size distribution or a scheme, e.g.
        websearch pipesketch sppifo
    Returns (dist_list, scheme_list); all of them if none is given.
    """
    dists = [a for a in argv if a in DIST_FLOW_SIZE_LIST]
    schemes = [a for a in argv if a in valid_schemes]
    unknown = [a for a in argv if a not in dists and a not in schemes]
    if unknown:
        raise RuntimeError(
            f"Unknown argument(s) {unknown}. Valid flow size distributions: "
            f"{DIST_FLOW_SIZE_LIST}, valid schemes: {valid_schemes}"
        )
    return (dists or DIST_FLOW_SIZE_LIST, schemes or list(valid_schemes))
