##########################################################################
# Paths of the testbed results and figures.
##########################################################################

from pathlib import Path

# testbed/
ROOT_PATH = Path(__file__).resolve().parents[2]

# results of the testbed experiments (pcap and csv files)
RESULTS_PATH = ROOT_PATH / "results"

# generated figures
FIG_TOFINO_PATH_BASE = ROOT_PATH / "figs"
