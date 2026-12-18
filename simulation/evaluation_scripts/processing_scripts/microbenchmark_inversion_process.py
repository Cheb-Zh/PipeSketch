##########################################################################
# Microbenchmark experiment: computes the inversions per packet rank.
#
# For each run, it sums the number of inversions (DeqNInversion) and the
# inversion size (DeqInversions) of all packets of the same rank. For
# PipeSketch, it also processes the parameter sweep (all window sizes and
# numbers of windows, random distributions).
# Processed schemes: PipeSketch, Dancing-Q, SP-PIFO and FIFO (a PIFO has
# no inversions).
#
# Input:   schemes/<scheme>/results_microbenchmark/<run>.csv
# Output:  schemes/<scheme>/results_microbenchmark/<run>_inversions.csv
# Config:  common/config_microbenchmark.py
#
# Usage:
#   python3 microbenchmark_inversion_process.py                    # all schemes
#   python3 microbenchmark_inversion_process.py pipesketch sppifo  # only the given schemes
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
from common.config_microbenchmark import *

import pandas as pd
from multiprocessing import Pool

##################### simulation parameters #####################
# The shared simulation parameters are in common/config_microbenchmark.py

# Schemes processed by this script. Priority is not processed: it has no
# inversions.
PROCESS_SCHEMES = ["pipesketch", "dancingq", "sppifo", "fifo"]

# Schemes to process: all schemes of this script by default, or the
# schemes given as arguments, e.g.
#   python3 microbenchmark_inversion_process.py pipesketch sppifo
scheme_list = sys.argv[1:] if len(sys.argv) > 1 else PROCESS_SCHEMES
for scheme in scheme_list:
    if scheme not in SCHEME_LIST:
        raise RuntimeError(
            f"The given scheduling scheme {scheme} is not found. "
            f"Valid schemes: {SCHEME_LIST}"
        )

# only these columns of the simulation result are needed
USE_COLS = ["CreationPriority", "DeqNInversion", "DeqInversions"]


##################### process #####################
def process_inversions(df, min_prio, max_prio, save_path):
    df_grouped = df.groupby("CreationPriority").agg(
        {"DeqNInversion": "sum", "DeqInversions": "sum"}
    )

    full_prio = range(min_prio, max_prio + 1)
    df_grouped = df_grouped.reindex(full_prio, fill_value=0)
    df_grouped.to_csv(save_path)


##################### handlers #####################
def all():
    """
    Process all dataset based on the given simulation parameters config.
    """
    file_paths = []
    for scheme in scheme_list:
        if scheme not in PROCESS_SCHEMES:
            print(f"Skip {scheme}: not processed by this script")
            continue
        file_paths += result_file_paths(scheme)
        if scheme == "pipesketch":
            # the parameter sweep, used by the PipeSketch parameter heatmap
            file_paths += pipesketch_sweep_file_paths()
    # remove duplicates (the sweep includes the default PipeSketch configuration)
    file_paths = list(dict.fromkeys(file_paths))
    # the simulation results are independent, so process them in parallel
    with Pool(NUM_WORKERS) as pool:
        pool.map(run_process, file_paths, chunksize=1)


def run_process(file_path, min_prio=min_priority, max_prio=max_priority):
    save_path = file_path.removesuffix(".csv") + "_inversions.csv"
    if os.path.exists(file_path):
        df = pd.read_csv(file_path, usecols=USE_COLS)
        process_inversions(df, min_prio, max_prio, save_path)
        print(f"Process completes: {save_path}", flush=True)
    else:
        print(f"No such file: {file_path}", flush=True)


if __name__ == "__main__":
    all()
