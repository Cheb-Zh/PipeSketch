from dataclasses import dataclass

# strings for the priority value distribution
NORMAL_DIST_STR = "normal_mean_500_var_3125"
UNIFORM_DIST_STR = "uniform"
EXPON_DIST_STR = "expon_mean_100"
RANDOM_DIST_STR = "random_priodistswitchprob"
INCREASING_UNIFORM_STR = "increasinguniform"


# configuration struct for DCN analysis
@dataclass
class DcnSimConfig:
    scheduling_scheme: str
    dist_flow_size: str
    flow_expon_mean: int
    sim_seed: int = 1
    l4_proto: str = ""
    num_q: int = 8
    shared_buffer_ratio: float = 0
    flow_deadline_expon_mean: int = 0
    # dancingq related parameters
    dancingq_window_size: int = 10
    # pipesketch related parameters
    pipesketch_value_bit_width: int = 32
    pipesketch_factor_a: int = 32
    pipesketch_wnd_size: int = 100
    pipesketch_num_wnds: int = 5
