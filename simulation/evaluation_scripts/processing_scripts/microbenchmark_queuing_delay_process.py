##########################################################################
# Microbenchmark experiment: computes the queuing delay per packet rank.
#
# For each run, it computes the queuing delay of each packet (dequeue
# minus enqueue timestamp), and for each packet rank the sum of the
# queuing delays and the number of packets, from which the plot computes
# the average. Processed schemes: PipeSketch, Dancing-Q, SP-PIFO, PIFO
# and FIFO.
#
# Input:   schemes/<scheme>/results_microbenchmark/<run>.csv
# Output:  schemes/<scheme>/results_microbenchmark/<run>_queuing_delays.csv
# Config:  common/config_microbenchmark.py
#
# Usage:
#   python3 microbenchmark_queuing_delay_process.py                    # all schemes
#   python3 microbenchmark_queuing_delay_process.py pipesketch sppifo  # only the given schemes
##########################################################################


import os
import sys
from pathlib import Path

# add evaluation_scripts/ to the module search path, for "common"
sys.path.append(str(Path(__file__).resolve().parent.parent))

from common.paths import *
from common.constants import *
from common.config_microbenchmark import *

import pandas as pd

##################### simulation parameters #####################
# The shared simulation parameters are in common/config_microbenchmark.py

# Schemes processed by this script
PROCESS_SCHEMES = ["pipesketch", "dancingq", "sppifo", "priority", "fifo"]

# Schemes to process: all schemes of this script by default, or the
# schemes given as arguments, e.g.
#   python3 microbenchmark_queuing_delay_process.py pipesketch sppifo
scheme_list = sys.argv[1:] if len(sys.argv) > 1 else PROCESS_SCHEMES
for scheme in scheme_list:
    if scheme not in SCHEME_LIST:
        raise RuntimeError(
            f"The given scheduling scheme {scheme} is not found. "
            f"Valid schemes: {SCHEME_LIST}"
        )

# only these columns of the simulation result are needed
USE_COLS = ["CreationPriority", "EnqTimestamp", "DeqTimestamp"]


##################### process #####################
def process_queuing_delays(df, min_prio, max_prio, save_path):
    df["QueueingDelay"] = df["DeqTimestamp"] - df["EnqTimestamp"]
    df_grouped = df.groupby("CreationPriority").agg(
        {"QueueingDelay": "sum", "EnqTimestamp": "count"}
    )
    df_grouped.rename(columns={"EnqTimestamp": "PktNum"}, inplace=True)

    full_prio = range(min_prio, max_prio + 1)
    df_grouped = df_grouped.reindex(full_prio, fill_value=0)
    df_grouped.to_csv(save_path)


##################### handlers #####################
def all():
    """
    Process all dataset based on the given simulation parameters config.
    """
    for scheme in scheme_list:
        if scheme not in PROCESS_SCHEMES:
            print(f"Skip {scheme}: not processed by this script")
            continue
        for file_path in result_file_paths(scheme):
            run_process(file_path, min_priority, max_priority)


def run_process(file_path, min_prio, max_prio):
    save_path = file_path.removesuffix(".csv") + "_queuing_delays.csv"
    if os.path.exists(file_path):
        df = pd.read_csv(file_path, usecols=USE_COLS)
        process_queuing_delays(df, min_prio, max_prio, save_path)
        print(f"Process completes: {save_path}")
    else:
        print(f"No such file: {file_path}")


if __name__ == "__main__":
    all()
