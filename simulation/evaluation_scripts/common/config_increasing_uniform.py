##########################################################################
# Shared parameters for processing and plotting the increasing uniform
# experiment.
#
# The values MUST match the simulation settings in
#   - schemes/config_increasing_uniform.sh
#   - schemes/<scheme>/increasing_uniform_microbenchmark_run.sh
#
# Parameters that differ between the processing/plotting scripts are
# set in the individual scripts instead.
##########################################################################

import os

from common.paths import (
    NS3_PIPESKETCH_RESULT_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE,
    NS3_DANCINGQ_RESULT_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE,
    NS3_SPPIFO_RESULT_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE,
)
from common.constants import INCREASING_UNIFORM_STR

##################### simulation parameters #####################
# schemes/config_increasing_uniform.sh
sim_seed = 1
data_rate = "100Gbps"
tx_util = 0.9
pkt_size = 1000
sim_duration_list = [0.001, 0.005, 0.01, 0.05, 0.1, 0.2, 0.3]

num_queues_list = [8]

min_priority_first = 1
max_priority_first = 1000
min_priority_second = 9000
max_priority_second = 10000

# pipesketch configs: schemes/pipesketch/increasing_uniform_microbenchmark_run.sh
pipesketch_value_bit_width = 32
pipesketch_factor_a = 32
pipesketch_wnd_size = 100
pipesketch_num_wnds = 1

# dancingq configs: schemes/dancingq/increasing_uniform_microbenchmark_run.sh
dancingq_wnd_size = 100

# schemes simulated in this experiment
SCHEME_LIST = ["pipesketch", "dancingq", "sppifo"]

# number of simulation results processed in parallel
NUM_WORKERS = int(os.environ.get("NUM_WORKERS", min(8, os.cpu_count() or 1)))

##################### result files #####################
RESULT_DIRS = {
    "pipesketch": NS3_PIPESKETCH_RESULT_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE,
    "dancingq": NS3_DANCINGQ_RESULT_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE,
    "sppifo": NS3_SPPIFO_RESULT_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE,
}


def result_file_path(scheme, num_q, sim_dur, suffix=""):
    """
    Path of the simulation result file of the given scheme, e.g.
    schemes/sppifo/results_microbenchmark_increasing_uniform/sppifo_datarate_..._seconds.csv

    suffix is appended to the file name before '.csv', e.g. "_inversions".
    """
    common_part = (
        f"datarate_{data_rate}_pktsize_{pkt_size}_txutil_{tx_util}_numq_{num_q}_"
        f"{INCREASING_UNIFORM_STR}_{min_priority_first}_{max_priority_first}_"
        f"{min_priority_second}_{max_priority_second}_"
        f"seed_{sim_seed}_simduration_{sim_dur}_seconds"
    )
    if scheme == "pipesketch":
        file_name = (
            f"pipesketch_valuebitwidth_{pipesketch_value_bit_width}_"
            f"factora_{pipesketch_factor_a}_wndsize_{pipesketch_wnd_size}_"
            f"numwnds_{pipesketch_num_wnds}_{common_part}"
        )
    elif scheme == "dancingq":
        file_name = f"dancingq_wndsize_{dancingq_wnd_size}_{common_part}"
    elif scheme == "sppifo":
        file_name = f"sppifo_{common_part}"
    else:
        raise RuntimeError(f"Unknown scheme: {scheme}")
    return os.path.join(RESULT_DIRS[scheme], f"{file_name}{suffix}.csv")
