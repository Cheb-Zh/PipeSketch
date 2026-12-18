##########################################################################
# Shared parameters for processing and plotting the microbenchmark
# experiment.
#
# The values MUST match the simulation settings in
#   - schemes/config_microbenchmark_fixed_dist.sh
#   - schemes/config_microbenchmark_random_dist.sh
#   - schemes/<scheme>/microbenchmark_run.sh
#   - schemes/<scheme>/random_microbenchmark_run.sh
#
# Parameters that differ between the processing/plotting scripts are
# set in the individual scripts instead.
##########################################################################

import os

from common.paths import (
    NS3_PIPESKETCH_RESULT_MICROBENCHMARK_PATH_BASE,
    NS3_DANCINGQ_RESULT_MICROBENCHMARK_PATH_BASE,
    NS3_SPPIFO_RESULT_MICROBENCHMARK_PATH_BASE,
    NS3_PIFO_RESULT_MICROBENCHMARK_PATH_BASE,
    NS3_FIFO_RESULT_MICROBENCHMARK_PATH_BASE,
)
from common.constants import (
    NORMAL_DIST_STR,
    UNIFORM_DIST_STR,
    EXPON_DIST_STR,
    RANDOM_DIST_STR,
)

##################### simulation parameters #####################
# schemes/config_microbenchmark_{fixed,random}_dist.sh
sim_seed = 1
data_rate = "100Gbps"
tx_util_list = [0.9]
pkt_size = 1000
num_queues_list = [4, 8]

min_priority = 1
max_priority = 1000

# priority distributions
# fixed distributions: schemes/config_microbenchmark_fixed_dist.sh
fixed_priority_dist_name_list = [NORMAL_DIST_STR, UNIFORM_DIST_STR, EXPON_DIST_STR]
# random distributions: schemes/config_microbenchmark_random_dist.sh
random_prio_dist_switch_prob_list = [0.001, 0.0001]
random_priority_dist_name_list = [
    f"{RANDOM_DIST_STR}_{p}" for p in random_prio_dist_switch_prob_list
]

# the distributions to process: all distributions
# (the plotting scripts select the distributions they show)
priority_dist_name_list = fixed_priority_dist_name_list + random_priority_dist_name_list

# pipesketch configs: schemes/pipesketch/*microbenchmark_run.sh
pipesketch_value_bit_width = 32
pipesketch_factor_a = 32
pipesketch_wnd_size_list = [100]
pipesketch_num_wnds_list = [5]

# PipeSketch parameter sweep, simulated only with the random distributions
# and 8 queues: schemes/pipesketch/random_microbenchmark_run.sh
pipesketch_sweep_num_queues = 8
pipesketch_sweep_wnd_size_list = [50, 100, 200, 500]
pipesketch_sweep_num_wnds_list = list(range(1, 21))

# dancingq configs: schemes/dancingq/*microbenchmark_run.sh
# (the simulation also runs window size 10, which is not evaluated)
dancingq_wnd_size_list = [100]

# schemes simulated in this experiment
SCHEME_LIST = ["pipesketch", "dancingq", "sppifo", "priority", "fifo"]

# number of simulation results processed in parallel
NUM_WORKERS = int(os.environ.get("NUM_WORKERS", min(8, os.cpu_count() or 1)))

##################### result files #####################
RESULT_DIRS = {
    "pipesketch": NS3_PIPESKETCH_RESULT_MICROBENCHMARK_PATH_BASE,
    "dancingq": NS3_DANCINGQ_RESULT_MICROBENCHMARK_PATH_BASE,
    "sppifo": NS3_SPPIFO_RESULT_MICROBENCHMARK_PATH_BASE,
    "priority": NS3_PIFO_RESULT_MICROBENCHMARK_PATH_BASE,
    "fifo": NS3_FIFO_RESULT_MICROBENCHMARK_PATH_BASE,
}


def result_file_path(
    scheme,
    num_q,
    dist,
    suffix="",
    tx_util=tx_util_list[0],
    pipesketch_wnd_size=pipesketch_wnd_size_list[0],
    pipesketch_num_wnds=pipesketch_num_wnds_list[0],
    dancingq_wnd_size=dancingq_wnd_size_list[0],
):
    """
    Path of one simulation result file of the given scheme, e.g.
    schemes/sppifo/results_microbenchmark/sppifo_datarate_..._seed_1.csv

    suffix is appended to the file name before '.csv', e.g. "_inversions".
    num_q is ignored for priority and fifo, which have a single queue.
    """
    if scheme == "pipesketch":
        scheme_name = (
            f"pipesketch_valuebitwidth_{pipesketch_value_bit_width}_"
            f"factora_{pipesketch_factor_a}_wndsize_{pipesketch_wnd_size}_"
            f"numwnds_{pipesketch_num_wnds}"
        )
    elif scheme == "dancingq":
        scheme_name = f"dancingq_wndsize_{dancingq_wnd_size}"
    elif scheme in RESULT_DIRS:
        scheme_name = scheme
    else:
        raise RuntimeError(f"Unknown scheme: {scheme}")

    if scheme in ("priority", "fifo"):
        num_q = 1

    file_name = (
        f"{scheme_name}_datarate_{data_rate}_pktsize_{pkt_size}_"
        f"txutil_{tx_util}_numq_{num_q}_{dist}_"
        f"{min_priority}_{max_priority}_seed_{sim_seed}"
    )
    return os.path.join(RESULT_DIRS[scheme], f"{file_name}{suffix}.csv")


def result_file_paths(scheme, suffix=""):
    """
    Paths of all simulation result files of the given scheme, for all
    parameter combinations above.
    """
    # priority and fifo have a single queue
    num_q_list = [1] if scheme in ("priority", "fifo") else num_queues_list

    paths = []
    for tx_util in tx_util_list:
        for num_q in num_q_list:
            for dist in priority_dist_name_list:
                for ps_wnd_size in pipesketch_wnd_size_list:
                    for ps_num_wnds in pipesketch_num_wnds_list:
                        for dq_wnd_size in dancingq_wnd_size_list:
                            paths.append(
                                result_file_path(
                                    scheme, num_q, dist, suffix, tx_util,
                                    ps_wnd_size, ps_num_wnds, dq_wnd_size,
                                )
                            )
    # remove duplicates (e.g. sppifo does not depend on the window sizes)
    return list(dict.fromkeys(paths))


def pipesketch_sweep_file_paths(suffix=""):
    """
    Paths of the simulation result files of the PipeSketch parameter sweep
    (all window sizes and numbers of windows, random distributions and
    8 queues only).
    """
    return [
        result_file_path(
            "pipesketch", pipesketch_sweep_num_queues, dist, suffix, tx_util,
            pipesketch_wnd_size=wnd_size, pipesketch_num_wnds=num_wnds,
        )
        for tx_util in tx_util_list
        for dist in random_priority_dist_name_list
        for wnd_size in pipesketch_sweep_wnd_size_list
        for num_wnds in pipesketch_sweep_num_wnds_list
    ]
