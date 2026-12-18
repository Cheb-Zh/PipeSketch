##########################################################################
# Increasing-uniform experiment: computes the inversions per packet rank.
#
# For each scheme and simulated duration, it sums the number of inversions
# (DeqNInversion) and the inversion size (DeqInversions) of all packets of
# the same rank, and prints the inversions per packet and the share of
# packets enqueued into each queue.
#
# Input:   schemes/<scheme>/results_microbenchmark_increasing_uniform/<run>.csv
# Output:  schemes/<scheme>/results_microbenchmark_increasing_uniform/<run>_inversions.csv
# Config:  common/config_increasing_uniform.py
#
# Usage:
#   python3 increasing_uniform_inversion_process.py                    # all schemes
#   python3 increasing_uniform_inversion_process.py pipesketch sppifo  # only the given schemes
#
# The runs are processed in parallel on NUM_WORKERS processes
# (environment variable, default: min(8, number of CPUs)).
##########################################################################


import os
import sys
from pathlib import Path

# add evaluation_scripts/ to the module search path, for "common"
sys.path.append(str(Path(__file__).resolve().parent.parent))

from common.paths import *
from common.constants import *
from common.config_increasing_uniform import *

from multiprocessing import Pool

import pandas as pd

##################### simulation parameters #####################
# The shared simulation parameters are in common/config_increasing_uniform.py

# Schemes to process: all schemes of the experiment by default, or the
# schemes given as arguments, e.g.
#   python3 increasing_uniform_inversion_process.py pipesketch sppifo
scheme_list = sys.argv[1:] if len(sys.argv) > 1 else SCHEME_LIST
for scheme in scheme_list:
    if scheme not in SCHEME_LIST:
        raise RuntimeError(
            f"The given scheduling scheme {scheme} is not found. "
            f"Valid schemes: {SCHEME_LIST}"
        )

# only these columns of the simulation result are needed
USE_COLS = ["CreationPriority", "DeqNInversion", "DeqInversions", "EnqQueueId"]


##################### process #####################
def process_inversions(df, min_prio, max_prio, num_q, save_path):
    """
    Save the inversions per packet rank and return the statistics of the
    run as text. The text is printed at once by the caller, so that the
    output of runs processed in parallel is not interleaved.
    """
    df_grouped = df.groupby("CreationPriority").agg(
        {"DeqNInversion": "sum", "DeqInversions": "sum"}
    )

    full_prio = range(min_prio, max_prio + 1)
    df_grouped = df_grouped.reindex(full_prio, fill_value=0)
    df_grouped.to_csv(save_path)

    num_inversions = df_grouped["DeqNInversion"].sum()
    num_pkt = len(df)
    lines = [
        "-------------------------------------------",
        f"num_inversions: {num_inversions}",
        f"num_pkt: {num_pkt}",
        f"inversion_per_pkt: {num_inversions / num_pkt}",
    ]

    queue_stats = (
        df.groupby("EnqQueueId")
        .size()
        .reindex(range(num_q), fill_value=0)
        .reset_index(name="PacketCount")
    )

    queue_stats["Percentage"] = (
        queue_stats["PacketCount"] / len(df) * 100 if len(df) else 0.0
    )

    lines.append(queue_stats.to_string(index=False))
    return "\n".join(lines)


##################### handlers #####################
def all():
    """
    Process all dataset based on the given simulation parameters config.
    """
    # one entry per simulation run
    runs = [
        (scheme, num_q, sim_dur)
        for num_q in num_queues_list
        for sim_dur in sim_duration_list
        for scheme in scheme_list
    ]
    # the simulation runs are independent, so process them in parallel
    with Pool(NUM_WORKERS) as pool:
        pool.starmap(run_process, runs, chunksize=1)


def run_process(scheme, num_q, sim_dur, min_prio=min_priority_first, max_prio=max_priority_second):
    file_path = result_file_path(scheme, num_q, sim_dur)
    save_path = result_file_path(scheme, num_q, sim_dur, suffix="_inversions")
    if os.path.exists(file_path):
        df = pd.read_csv(file_path, usecols=USE_COLS)
        stats = process_inversions(df, min_prio, max_prio, num_q, save_path)
        print(f"{stats}\nProcess completes: {save_path}", flush=True)
    else:
        print(f"No such file: {file_path}", flush=True)


if __name__ == "__main__":
    all()
