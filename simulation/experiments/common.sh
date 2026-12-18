#############################################################
# Global paths shared by all experiment scripts
# (run_simulation.sh, process_data.sh, plot_figs.sh).
#
# Usage in an experiment script:
#   source "$EXP_DIR/../common.sh"
############################################################

# simulation/ (root of the simulation artifact)
SIM_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

SCHEMES_DIR="$SIM_ROOT/schemes"
NS3_DIR="$SIM_ROOT/ns-3"
EVAL_DIR="$SIM_ROOT/evaluation_scripts"
FIGS_DIR="$SIM_ROOT/figs"
