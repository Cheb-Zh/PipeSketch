import os

################## Global Pathes ##################
ROOT_PATH = os.path.normpath(os.path.join(os.path.abspath(__file__), "../../../"))

SCHEMES_BASE_PATH = os.path.normpath(
    os.path.join(ROOT_PATH, "schemes")
)

################## Result Paths ##################

# pipesketch
NS3_PIPESKETCH_PATH_BASE = os.path.join(SCHEMES_BASE_PATH, "pipesketch")
NS3_PIPESKETCH_RESULT_MICROBENCHMARK_PATH_BASE = os.path.join(
    NS3_PIPESKETCH_PATH_BASE, "results_microbenchmark"
)
NS3_PIPESKETCH_RESULT_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE = os.path.join(
    NS3_PIPESKETCH_PATH_BASE, "results_microbenchmark_increasing_uniform"
)
NS3_PIPESKETCH_RESULT_DCN_PFABRIC_PATH_BASE = os.path.join(
    NS3_PIPESKETCH_PATH_BASE, "results_dcn_pfabric"
)
NS3_PIPESKETCH_RESULT_DCN_DEADLINE_PATH_BASE = os.path.join(
    NS3_PIPESKETCH_PATH_BASE, "results_dcn_deadline"
)
# dancingq
NS3_DANCINGQ_PATH_BASE = os.path.join(SCHEMES_BASE_PATH, "dancingq")
NS3_DANCINGQ_RESULT_MICROBENCHMARK_PATH_BASE = os.path.join(
    NS3_DANCINGQ_PATH_BASE, "results_microbenchmark"
)
NS3_DANCINGQ_RESULT_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE = os.path.join(
    NS3_DANCINGQ_PATH_BASE, "results_microbenchmark_increasing_uniform"
)
NS3_DANCINGQ_RESULT_DCN_PFABRIC_PATH_BASE = os.path.join(
    NS3_DANCINGQ_PATH_BASE, "results_dcn_pfabric"
)
NS3_DANCINGQ_RESULT_DCN_DEADLINE_PATH_BASE = os.path.join(
    NS3_DANCINGQ_PATH_BASE, "results_dcn_deadline"
)
# sppifo
NS3_SPPIFO_PATH_BASE = os.path.join(SCHEMES_BASE_PATH, "sppifo")
NS3_SPPIFO_RESULT_MICROBENCHMARK_PATH_BASE = os.path.join(
    NS3_SPPIFO_PATH_BASE, "results_microbenchmark"
)
NS3_SPPIFO_RESULT_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE = os.path.join(
    NS3_SPPIFO_PATH_BASE, "results_microbenchmark_increasing_uniform"
)
NS3_SPPIFO_RESULT_DCN_PFABRIC_PATH_BASE = os.path.join(
    NS3_SPPIFO_PATH_BASE, "results_dcn_pfabric"
)
NS3_SPPIFO_RESULT_DCN_DEADLINE_PATH_BASE = os.path.join(
    NS3_SPPIFO_PATH_BASE, "results_dcn_deadline"
)
# optimal
NS3_OPTIMAL_PATH_BASE = os.path.join(SCHEMES_BASE_PATH, "optimal")
NS3_OPTIMAL_RESULT_MICROBENCHMARK_PATH_BASE = os.path.join(
    NS3_OPTIMAL_PATH_BASE, "results_microbenchmark"
)
NS3_OPTIMAL_RESULT_DCN_PFABRIC_PATH_BASE = os.path.join(
    NS3_OPTIMAL_PATH_BASE, "results_dcn_pfabric"
)
NS3_OPTIMAL_RESULT_DCN_DEADLINE_PATH_BASE = os.path.join(
    NS3_OPTIMAL_PATH_BASE, "results_dcn_deadline"
)
# pifo
NS3_PIFO_PATH_BASE = os.path.join(SCHEMES_BASE_PATH, "priority")
NS3_PIFO_RESULT_MICROBENCHMARK_PATH_BASE = os.path.join(
    NS3_PIFO_PATH_BASE, "results_microbenchmark"
)
NS3_PIFO_RESULT_DCN_PFABRIC_PATH_BASE = os.path.join(
    NS3_PIFO_PATH_BASE, "results_dcn_pfabric"
)
NS3_PIFO_RESULT_DCN_DEADLINE_PATH_BASE = os.path.join(
    NS3_PIFO_PATH_BASE, "results_dcn_deadline"
)
# fifo
NS3_FIFO_PATH_BASE = os.path.join(SCHEMES_BASE_PATH, "fifo")
NS3_FIFO_RESULT_MICROBENCHMARK_PATH_BASE = os.path.join(
    NS3_FIFO_PATH_BASE, "results_microbenchmark"
)
NS3_FIFO_RESULT_DCN_PFABRIC_PATH_BASE = os.path.join(
    NS3_FIFO_PATH_BASE, "results_dcn_pfabric"
)
NS3_FIFO_RESULT_DCN_DEADLINE_PATH_BASE = os.path.join(
    NS3_FIFO_PATH_BASE, "results_dcn_deadline"
)
# dctcp
NS3_DCTCP_PATH_BASE = os.path.join(SCHEMES_BASE_PATH, "dctcp")
NS3_DCTCP_RESULT_DCN_PFABRIC_PATH_BASE = os.path.join(
    NS3_DCTCP_PATH_BASE, "results_dcn_pfabric"
)
NS3_DCTCP_RESULT_DCN_DEADLINE_PATH_BASE = os.path.join(
    NS3_DCTCP_PATH_BASE, "results_dcn_deadline"
)

################## Figure Paths ##################
FIG_PATH_BASE = os.path.join(ROOT_PATH, "figs")
FIG_TOFINO_PATH_BASE = os.path.join(FIG_PATH_BASE, "tofino_figs")
FIG_DCN_FCT_PATH_BASE = os.path.join(FIG_PATH_BASE, "dcn_fct_figs")
FIG_DCN_DEADLINE_PATH_BASE = os.path.join(FIG_PATH_BASE, "dcn_deadline_figs")
FIG_MICROBENCHMARK_PATH_BASE = os.path.join(FIG_PATH_BASE, "microbenchmark_figs")

FIG_MICROBENCHMARK_INVERSIONS_PATH_BASE = os.path.join(
    FIG_MICROBENCHMARK_PATH_BASE, "inversions"
)
FIG_MICROBENCHMARK_QUEUING_DELAYS_PATH_BASE = os.path.join(
    FIG_MICROBENCHMARK_PATH_BASE, "queuing_delays"
)
FIG_MICROBENCHMARK_CDF_PORTIONS_PATH_BASE = os.path.join(
    FIG_MICROBENCHMARK_PATH_BASE, "cdf_portions"
)
FIG_MICROBENCHMARK_QUEUE_PKT_COUNTS_PATH_BASE = os.path.join(
    FIG_MICROBENCHMARK_PATH_BASE, "queue_pkt_counts"
)
FIG_MICROBENCHMARK_AVG_QUEUE_DEPTHS_PATH_BASE = os.path.join(
    FIG_MICROBENCHMARK_PATH_BASE, "avg_queue_depths"
)
FIG_MICROBENCHMARK_PIPESKETCH_PARAMETERS_PATH_BASE = os.path.join(
    FIG_MICROBENCHMARK_PATH_BASE, "pipesketch_parameters"
)
FIG_MICROBENCHMARK_INCREASING_UNIFORM_PATH_BASE = os.path.join(
    FIG_MICROBENCHMARK_PATH_BASE, "increasing_uniform"
)

