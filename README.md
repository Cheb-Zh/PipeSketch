# PipeSketch Artifact

This artifact consists of two parts:

- [Simulations](#simulations) (`simulation/`): the ns-3 simulations of PipeSketch and the compared schemes (Dancing-Q, SP-PIFO, PIFO, FIFO and DCTCP). They run in a Docker container and need no special hardware. They consist of four experiments, each with scripts to run the simulations, process the results and plot the figures:
  - [increasing_uniform](#increasing_uniform): a small microbenchmark for the introduction (Section 1).
  - [microbenchmark](#microbenchmark): microbenchmarks of PipeSketch under different rank distributions (Section 6).
  - [pfabric](#pfabric): flow completion times in a data center network with the web search and data mining workloads (Section 7.3).
  - [deadline](#deadline): application throughput of deadline-constrained flows in a data center network (Section 7.4).
- [Testbed](#testbed) (`testbed/`): the testbed experiments of PipeSketch. They require an Intel Tofino switch and a server that generates the traffic load. Two network topologies are used in the experiments, which differ in the speed of the links between the server and the switch:
  - 10 Gbps links: pFabric-style scheduling, where packets are prioritized by the size of their flow (Section 7.1).
  - 100 Gbps links: TCP and UDP scheduling with static priorities (Section 7.1).

## Simulations

All simulations run in ns-3 (version 3.45) inside a Docker container. All commands below are run from the `simulation/` directory.
The results of all simulations take up to __100 GB__ of disk space. Make sure that this space is free before running the simulations.

Although we provide `run_all.sh` to run all simulations and `evaluate_all.sh` to process all results and plot all figures, we recommend running and evaluating each experiment separately (see the [experiment sections](#experiments)). Running all simulations takes a long time, and if an error occurs, you have to find where it occurred and rerun the affected experiment.


### Directory structure

```
simulation/
├── Dockerfile
├── run_all.sh              # runs the simulations of all experiments
├── evaluate_all.sh         # processes the results and plots the figures of all experiments
├── experiments/            # one directory per experiment
│   ├── common.sh           # global paths shared by all experiment scripts
│   └── experiment_<name>/
│       ├── run_simulation.sh   # 1. run the simulations
│       ├── process_data.sh     # 2. process the simulation results
│       ├── plot_figs.sh        # 3. plot the figures
│       └── logs/               # logs of the three steps
├── schemes/
│   ├── common.sh           # settings shared by all scheme run scripts
│   ├── config_*.sh         # simulation parameters shared by all schemes of an experiment/workload
│   └── <scheme>/           # run scripts of each scheme; results are written here
├── ns-3/                   # ns-3 with our modules (src/) and scenarios (scratch/)
├── evaluation_scripts/
│   ├── common/             # paths, constants and config_*.py (parameters of each experiment)
│   ├── processing_scripts/ # processing scripts (Python)
│   └── plotting_scripts/   # plotting scripts (Python)
└── figs/                   # generated figures
```

### Build the Docker image

```bash
cd simulation
docker build -t pipesketch-artifact .
```

ns-3 is compiled while the image is built.

### How it works

Each experiment is evaluated in three steps. Each step is a script in `experiments/experiment_<name>/`:

| Step                   | Script              | Output                                       | Run for All Experiments With |
| ---------------------- | ------------------- | -------------------------------------------- | ---------------------------- |
| 1. Run the simulations | `run_simulation.sh` | raw results in `schemes/<scheme>/results_*/` | `./run_all.sh`               |
| 2. Process the data    | `process_data.sh`   | processed data, next to the raw results      | `./evaluate_all.sh process`  |
| 3. Plot the figures    | `plot_figs.sh`      | figures in `figs/`                           | `./evaluate_all.sh plot`     |

The experiments:

| Experiment                                | ns-3 Scenario (`ns-3/scratch/`)  | Schemes                                               |
| ----------------------------------------- | -------------------------------- | ----------------------------------------------------- |
| [increasing_uniform](#increasing_uniform) | `approx-prio-increasing-uniform` | PipeSketch, Dancing-Q, SP-PIFO                        |
| [microbenchmark](#microbenchmark)         | `approx-prio`                    | PipeSketch, Dancing-Q, SP-PIFO, Priority, FIFO        |
| [pfabric](#pfabric)                       | `dcn-pfabric`                    | PipeSketch, Dancing-Q, SP-PIFO, Priority, FIFO, DCTCP |
| [deadline](#deadline)                     | `dcn-deadline`                   | PipeSketch, Dancing-Q, SP-PIFO, Priority, FIFO, DCTCP |

#### Docker command

The container writes the results to `schemes/`, the figures to `figs/` and the logs to `experiments/experiment_<name>/logs/`. These directories must be mounted so that the outputs are kept on the host after the container exits. To keep the commands short, define this shell function once:

```bash
pipesketch() {
    docker run --rm \
        -v "$PWD/schemes:/opt/simulation/schemes" \
        -v "$PWD/experiments:/opt/simulation/experiments" \
        -v "$PWD/figs:/opt/simulation/figs" \
        pipesketch-artifact "$@"
}
```

`pipesketch <command>` then runs `<command>` in a new container. All commands below use it.

#### Test run

Before you start the long simulations, check that the image is built correctly and that the container can write its outputs to the host. To do so, run all three steps of `increasing_uniform`, the shortest experiment (21 simulations):

```bash
pipesketch ./run_all.sh increasing_uniform           # 1. run the simulations
pipesketch ./evaluate_all.sh all increasing_uniform  # 2. + 3. process the data, then plot the figures
```

The test run succeeded if:

- `run_all.sh` ends with `All experiments completed successfully.` and `evaluate_all.sh` ends with `All evaluations completed successfully.`
- The raw results are on the host in `schemes/<scheme>/results_microbenchmark_increasing_uniform/` for `pipesketch`, `dancingq` and `sppifo`.
- The figures are on the host in `figs/microbenchmark_figs/increasing_uniform/`.

If a step fails, check its logs in `experiments/experiment_increasing_uniform/logs/` (see [Logs and failures](#logs-and-failures)). The results of the test run are complete results of the `increasing_uniform` experiment. If you then run all experiments, `increasing_uniform` runs again and overwrites them. To skip it, name the other experiments, e.g. `pipesketch ./run_all.sh microbenchmark pfabric deadline`.

#### Run all experiments

```bash
pipesketch ./run_all.sh          # 1. run the simulations of all experiments
pipesketch ./evaluate_all.sh     # 2. + 3. process the data, then plot the figures
```

Both scripts take experiment names as arguments, to run only some of the experiments. `evaluate_all.sh` also takes the step as its first argument:

- `all` (default): process the data, then plot the figures
- `process`: only process the data
- `plot`: only plot the figures

For example, to run only the simulations of `increasing_uniform` and `pfabric`:

```bash
pipesketch ./run_all.sh increasing_uniform pfabric
```

To only process the results of all experiments:

```bash
pipesketch ./evaluate_all.sh process
```

To only plot the figures of `increasing_uniform` (its results must be processed first):

```bash
pipesketch ./evaluate_all.sh plot increasing_uniform
```

To run the steps of a single experiment, or only some of its schemes, see the [experiment sections](#experiments) below.

#### Long runs

The simulations of some experiments take a long time. Start the container in the background so that it keeps running after the terminal is closed:

```bash
docker run -d --name <container> \
    -v "$PWD/schemes:/opt/simulation/schemes" \
    -v "$PWD/experiments:/opt/simulation/experiments" \
    -v "$PWD/figs:/opt/simulation/figs" \
    pipesketch-artifact <command>
docker logs -f <container>    # follow the progress (Ctrl+C stops following, not the container)
docker stop <container>       # stop the container
docker rm <container>         # remove the container when it has finished
```

`<container>` is any name for the container, and `<command>` is any command that `pipesketch` takes. For example, to run all simulations, then process the data and plot the figures:

```bash
docker run -d --name pipesketch-all \
    -v "$PWD/schemes:/opt/simulation/schemes" \
    -v "$PWD/experiments:/opt/simulation/experiments" \
    -v "$PWD/figs:/opt/simulation/figs" \
    pipesketch-artifact bash -c "./run_all.sh && ./evaluate_all.sh"
```

A command made of several commands, as above, must be wrapped in `bash -c "..."`.

#### Logs and failures

- Each run script prints the number of simulations before it starts. Each step prints a summary at the end.
- The logs of each step are in `experiments/experiment_<name>/logs/`.
- A step exits with a non-zero code if any of its simulations, processing or plotting scripts failed. `run_all.sh` and `evaluate_all.sh` then continue with the next experiment and list the failed ones at the end.
- If a simulation result file is missing, `process_data.sh` lists it and fails. Run the simulations of that experiment first. If the processing of an experiment fails, `evaluate_all.sh` skips its plots.

#### File ownership

The container runs as root, so the result files, figures and logs on the host are owned by root. To take ownership of them:

```bash
sudo chown -R "$USER" schemes figs experiments
```

### Experiments

Each experiment below lists where its parameters are set, where its outputs are written, and the commands to run it: all three steps at once with `run_all.sh` and `evaluate_all.sh`, or each step separately (see [the command for each step](#how-it-works)). The commands use the [`pipesketch` function](#docker-command). A table in each experiment maps the figures it generates to the figures in the paper that they reproduce, and names the script that plots each of them. 


The time tables give the wall-clock time of the simulations (step 1), measured on a virtual machine with 16 cores. Each scheme runs at most `MAX_JOBS=5` simulations in parallel (set in `schemes/common.sh`); the schemes of an experiment run one after the other. `run_simulation.sh` prints the time of each scheme and the total time at the end.

Adjust `MAX_JOBS` to the memory of your machine. A simulation needs up to about 6.5 GB of memory at 80% network load (the `pfabric` and `deadline` experiments), and less at lower loads. With `MAX_JOBS=10` on our machine with 32 GB of memory, some simulations were killed because the machine ran out of memory. In the logs, a killed simulation shows `died with <Signals.SIGKILL: 9>`, followed by `Simulation <N> failed`. To avoid this, choose `MAX_JOBS` so that `MAX_JOBS` × 6.5 GB fits in your memory, and rerun the schemes whose simulations failed.


The processing (step 2) of all experiments also runs in parallel, by default on up to 8 CPUs (fewer if the machine has fewer). To change this, pass `-e NUM_WORKERS=<n>` to `docker run`, e.g. in the `pipesketch` function or in the background `docker run` commands below.

#### increasing_uniform

This experiment reproduces the results presented in __Section 1 (Introduction)__ of the paper.

Overview:

- Schemes: `pipesketch`, `dancingq`, `sppifo`
- Simulation parameters: `schemes/config_increasing_uniform.sh`
- Run script of each scheme: `schemes/<scheme>/increasing_uniform_microbenchmark_run.sh`
- Raw results: `schemes/<scheme>/results_microbenchmark_increasing_uniform/`
- Processing: `evaluation_scripts/processing_scripts/increasing_uniform_inversion_process.py` writes `*_inversions.csv` next to the raw results. Its parameters are in `evaluation_scripts/common/config_increasing_uniform.py`.

Figures (plotting scripts in `evaluation_scripts/plotting_scripts/`):

| Figure                                                                                                          | Plotting Script                                       | Paper Figure |
| --------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------- | ------------ |
| `figs/microbenchmark_figs/increasing_uniform/microbenchmark_increasing_uniform_inversions_*.png`                | `increasing_uniform_inversions_plot.py`               | Figure 1(a)  |
| `figs/microbenchmark_figs/increasing_uniform/microbenchmark_increasing_uniform_queue_pkt_counts_allinone_*.png` | `increasing_uniform_queue_pkt_count_allinone_plot.py` | Figure 1(b)  |

Simulation runs and time:

| Scheme     |   Runs |           Time |
| ---------- | -----: | -------------: |
| PipeSketch |      7 |              - |
| Dancing-Q  |      7 |              - |
| SP-PIFO    |      7 |              - |
| **Total**  | **21** | **~2 minutes** |

__Recommandation__: Run all three steps of the experiment:

```bash
pipesketch ./run_all.sh increasing_uniform           # 1. run the simulations
pipesketch ./evaluate_all.sh all increasing_uniform  # 2. + 3. process the data, then plot the figures
```

Or run each step separately:

```bash
# 1. run the simulations (all schemes, or only the given ones)
pipesketch ./experiments/experiment_increasing_uniform/run_simulation.sh
pipesketch ./experiments/experiment_increasing_uniform/run_simulation.sh dancingq sppifo

# 2. process the data (all schemes, or only the given ones)
pipesketch ./experiments/experiment_increasing_uniform/process_data.sh
pipesketch ./experiments/experiment_increasing_uniform/process_data.sh dancingq sppifo

# 3. plot the figures
pipesketch ./experiments/experiment_increasing_uniform/plot_figs.sh
```

#### microbenchmark

This experiment reproduces the results presented in __Section 6 (PipeSketch Microbenchmarks)__ of the paper.

Overview:

- Schemes: `pipesketch`, `dancingq`, `sppifo`, `priority`, `fifo`
- Simulation parameters: `schemes/config_microbenchmark_fixed_dist.sh` (fixed distribution) and `schemes/config_microbenchmark_random_dist.sh` (random distribution)
- Run scripts of each scheme: `schemes/<scheme>/microbenchmark_run.sh` and `schemes/<scheme>/random_microbenchmark_run.sh`
- Raw results: `schemes/<scheme>/results_microbenchmark/`
- Processing (parameters in `evaluation_scripts/common/config_microbenchmark.py`):
  - `evaluation_scripts/processing_scripts/microbenchmark_inversion_process.py` writes `*_inversions.csv` next to the raw results (all schemes except Priority, which has no inversions), including the PipeSketch parameter sweep.
  - `evaluation_scripts/processing_scripts/microbenchmark_queuing_delay_process.py` writes `*_queuing_delays.csv` next to the raw results.

Figures (plotting scripts in `evaluation_scripts/plotting_scripts/`):

| Figure                                                                                                 | Plotting Script                                        | Paper Figure       |
| ------------------------------------------------------------------------------------------------------ | ------------------------------------------------------ | ------------------ |
| `figs/microbenchmark_figs/inversions/microbenchmark_inversions_*.png`                                  | `microbenchmark_inversion_plot.py`                     | Figure 3, 16       |
| `figs/microbenchmark_figs/inversions/microbenchmark_fifo_inversions_*.png`                             | `microbenchmark_fifo_inversions_plot.py`               | Figure 17          |
| `figs/microbenchmark_figs/queue_pkt_counts/microbenchmark_queue_pkt_counts_*.png`                      | `microbenchmark_queue_pkt_count_plot.py`               | Figure 6(c), 20    |
| `figs/microbenchmark_figs/queuing_delays/microbenchmark_queuing_delays_*.png`                          | `microbenchmark_queuing_delay_plot.py`                 | Figure 5, 18       |
| `figs/microbenchmark_figs/cdf_portions/microbenchmark_cdf_portions_*.png`                              | `microbenchmark_pipesketch_cdf_portion_plot.py`        | Figure 6(a, b), 19 |
| `figs/microbenchmark_figs/avg_queue_depths/microbenchmark_avg_queue_depths_*.png`                      | `microbenchmark_pipesketch_avg_queue_depth_plot.py`    | Figure 6(d)        |
| `figs/microbenchmark_figs/pipesketch_parameters/microbenchmark_pipesketch_parameters_inversions_*.png` | `microbenchmark_pipesketch_inversions_heatmap_plot.py` | Figure 7           |

__Note__: The generated Figure 20 differs from the one in the paper. The plotting script used for the paper had a bug: it sorted the points of each line by their values on the Y axis instead of by the queue IDs on the X axis. Only the plots of Dancing-Q and SP-PIFO under the normal distribution are affected. The script in this artifact is fixed and plots the points in queue order. The fix does not change any conclusion made in the paper, and we will correct Figure 20 in the camera-ready version. 

Simulation runs and time:

| Scheme     | Runs (Fixed) | Runs (Random) |            Time |
| ---------- | -----------: | ------------: | --------------: |
| PipeSketch |            6 |           162 |               - |
| Dancing-Q  |            6 |             4 |               - |
| SP-PIFO    |            6 |             4 |               - |
| Priority   |            3 |             2 |               - |
| FIFO       |            3 |             2 |               - |
| **Total**  |       **24** |       **174** | **~20 minutes** |

__Recommandation__: Run all three steps of the experiment:

```bash
pipesketch ./run_all.sh microbenchmark           # 1. run the simulations
pipesketch ./evaluate_all.sh all microbenchmark  # 2. + 3. process the data, then plot the figures
```

Or run each step separately:

```bash
# 1. run the simulations (all schemes, or only the given ones)
pipesketch ./experiments/experiment_microbenchmark/run_simulation.sh
pipesketch ./experiments/experiment_microbenchmark/run_simulation.sh pipesketch fifo

# 2. process the data (all schemes, or only the given ones)
pipesketch ./experiments/experiment_microbenchmark/process_data.sh
pipesketch ./experiments/experiment_microbenchmark/process_data.sh pipesketch fifo

# 3. plot the figures
pipesketch ./experiments/experiment_microbenchmark/plot_figs.sh
```

#### pfabric

This experiment reproduces the results presented in __Section 7.3 (Minimizing Flow Completion Time)__ of the paper.

The network load is set by the flow arrival rate and the average flow size of the workload. Flows arrive following a Poisson process, i.e., with exponentially distributed inter-arrival times. The loads of 20% to 80% were measured with TCP and a single FIFO queue. The table below lists the mean flow inter-arrival time of each load for both workloads (set in `schemes/config_pfabric_{websearch,datamining}.sh` and `evaluation_scripts/common/config_pfabric.py`):

| Network Load | Web Search (ns) | Data Mining (ns) |
| -----------: | --------------: | ---------------: |
|          20% |            7000 |            13000 |
|          30% |            4500 |             7400 |
|          40% |            3200 |             5500 |
|          50% |            2500 |             4000 |
|          60% |            2000 |             2800 |
|          70% |            1500 |             1700 |
|          80% |            1200 |             1000 |

Overview:

- Schemes: `pipesketch`, `dancingq`, `sppifo`, `priority`, `fifo`, `dctcp`
- Simulation parameters: `schemes/config_pfabric.sh` (both workloads), `schemes/config_pfabric_websearch.sh` and `schemes/config_pfabric_datamining.sh`
- Run scripts of each scheme: `schemes/<scheme>/dcn_pfabric_websearch_run.sh` and `schemes/<scheme>/dcn_pfabric_datamining_run.sh`
- Raw results: `schemes/<scheme>/results_dcn_pfabric/<run>/{fct,link_util}/`
- Processing (parameters in `evaluation_scripts/common/config_pfabric.py`), run in this order, all outputs in `schemes/<scheme>/results_dcn_pfabric/`:
  1. `evaluation_scripts/processing_scripts/dcn_pfabric_fct_process.py` merges the per-server FCT files of each run into `<run>_fct.csv`.
  2. `evaluation_scripts/processing_scripts/dcn_pfabric_link_util_process.py` merges the per-link utilization files of each run into `<run>_link_util.csv`.
  3. `evaluation_scripts/processing_scripts/dcn_pfabric_avg_fct_process.py` summarises all runs of a scheme (average and tail FCT, finished flows, link utilization) into `<dist>_<scheme>_fct_*results.csv`.

Figures (plotting scripts in `evaluation_scripts/plotting_scripts/`):

| Figure                                                                    | Plotting Script                     | Paper Figure  |
| ------------------------------------------------------------------------- | ----------------------------------- | ------------- |
| `figs/dcn_fct_figs/dcn_fct_pfabric_perpkt_<dist>_*.png`                   | `dcn_fct_plot.py`                   | Figure 12     |
| `figs/dcn_fct_figs/dcn_pipesketch_heatmap_pfabric_perpkt_websearch_*.png` | `dcn_pipesketch_fct_cmp_heatmap.py` | Figure 13, 23 |

Simulation runs and time:

| Scheme     | Runs (Web Search) | Runs (Data Mining) |         Time |
| ---------- | ----------------: | -----------------: | -----------: |
| PipeSketch |               210 |                  7 |            - |
| Dancing-Q  |                14 |                  7 |            - |
| SP-PIFO    |                 7 |                  7 |            - |
| Priority   |                 7 |                  7 |            - |
| FIFO       |                 7 |                  7 |            - |
| DCTCP      |                 7 |                  7 |            - |
| **Total**  |           **252** |             **42** | **20 hours** |

__Recommandation__: The simulations of this experiment take a long time. We recommend running it in a background container (see [Long runs](#long-runs)), so that it keeps running after the terminal is closed:

```bash
docker run -d --name pipesketch-pfabric \
    -v "$PWD/schemes:/opt/simulation/schemes" \
    -v "$PWD/experiments:/opt/simulation/experiments" \
    -v "$PWD/figs:/opt/simulation/figs" \
    pipesketch-artifact bash -c "./run_all.sh pfabric"  # 1. run the simulations
pipesketch ./evaluate_all.sh all pfabric  # 2. + 3. process the data, then plot the figures
```

Alternatively, run all three steps in the foreground:

```bash
pipesketch ./run_all.sh pfabric           # 1. run the simulations
pipesketch ./evaluate_all.sh all pfabric  # 2. + 3. process the data, then plot the figures
```

Or run each step separately:

```bash
# 1. run the simulations (all schemes, or only the given ones)
pipesketch ./experiments/experiment_pfabric/run_simulation.sh
pipesketch ./experiments/experiment_pfabric/run_simulation.sh pipesketch dctcp

# 2. process the data (all distributions and schemes, or only the given ones)
pipesketch ./experiments/experiment_pfabric/process_data.sh
pipesketch ./experiments/experiment_pfabric/process_data.sh websearch pipesketch dctcp

# 3. plot the figures (both distributions, or only the given one)
pipesketch ./experiments/experiment_pfabric/plot_figs.sh
pipesketch ./experiments/experiment_pfabric/plot_figs.sh websearch
```

#### deadline

This experiment reproduces the results presented in __Section 7.4 (Maximizing Application Throughput)__ of the paper.

This experiment uses the web search workload. The mean flow inter-arrival time of each network load is the same as in the [pfabric experiment](#pfabric) and is listed in its table.

Overview:

- Schemes: `pipesketch`, `dancingq`, `sppifo`, `priority`, `fifo`, `dctcp`
- Simulation parameters: `schemes/config_deadline_websearch.sh`
- Run script of each scheme: `schemes/<scheme>/dcn_deadline_websearch_run.sh`
- Raw results: `schemes/<scheme>/results_dcn_deadline/<run>/{fct,link_util}/`
- Processing (parameters in `evaluation_scripts/common/config_deadline.py`), run in this order, all outputs in `schemes/<scheme>/results_dcn_deadline/`:
  1. `evaluation_scripts/processing_scripts/dcn_deadline_process.py` merges the per-server FCT files of each run into `<run>_fct.csv` and computes for each flow how much it met or missed its deadline.
  2. `evaluation_scripts/processing_scripts/dcn_deadline_link_util_process.py` merges the per-link utilization files of each run into `<run>_link_util.csv`.
  3. `evaluation_scripts/processing_scripts/dcn_deadline_application_throughput_process.py` summarises all runs of a scheme (application throughput, i.e. the share of deadline flows that meet their deadline, FCT of deadline flows, finished flows, link utilization) into `websearch_<scheme>_fct_*results.csv`.
  4. `evaluation_scripts/processing_scripts/dcn_deadline_application_throughput_diff_process.py` prints the minimum and maximum difference of the application throughput between PipeSketch and each other scheme at the highest network load (80%) and the tightest average deadline (10 µs), over all simulated PipeSketch configurations (`pipesketch_wnd_size_list` × `pipesketch_num_wnds_list`), in percentage points and relative. The output is only printed, and saved in `experiments/experiment_deadline/logs/process_data.log`.

Figures (plotting scripts in `evaluation_scripts/plotting_scripts/`):

| Figure                                                                                               | Plotting Script                                                  | Paper Figure |
| ---------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------- | ------------ |
| `figs/dcn_deadline_figs/dcn_deadline_perpkt_websearch_application_throughput_avg_deadline_10000.png` | `dcn_deadline_application_throughtput_over_link_util_plot.py`    | Figure 14(a) |
| `figs/dcn_deadline_figs/dcn_deadline_perpkt_websearch_application_throughput_flow_gen_mean_1200.png` | `dcn_deadline_application_throughtput_over_avg_deadline_plot.py` | Figure 14(b) |
| `figs/dcn_deadline_figs/dcn_deadline_fct_heatmap_<scheme>.png`                                       | `dcn_deadline_fct_heatmap.py`                                    | Figure 15    |

Application throughput difference shown in __Table 1__ of the paper: the last processing script, `dcn_deadline_application_throughput_diff_process.py`, compares PipeSketch with each other scheme at 80% load and an average deadline of 10 µs. It prints the minimum and maximum difference over all PipeSketch configurations, in percentage points (`diff_pp`) and relative to the other scheme (`diff_rel`). For example (illustrative values):

```
--- PipeSketch vs. sppifo (sppifo: 70.00%) ---
    min diff_pp: +10.00 pp at wnd_size 100, num_wnds 1 (PipeSketch 80.00%)
    min diff_rel: +14.29 % at wnd_size 100, num_wnds 1 (PipeSketch 80.00%)
```

Here, SP-PIFO meets 70.00% of the deadlines and PipeSketch (window size 100, 1 window) 80.00%: 10.00 pp more, or 14.29% more relative to SP-PIFO. The output is saved in `experiments/experiment_deadline/logs/process_data.log`.

__Note__: The run scripts of `pipesketch`, `dancingq`, `sppifo` and `priority` (`schemes/<scheme>/dcn_deadline_websearch_run.sh`) set `l4_proto=pfabric` only to use the TCP settings of pFabric in `dcn-deadline.cc`, which avoid spurious retransmissions (a fixed retransmission timeout, no fast retransmission). pFabric does not set the packet priority in this experiment; the priority is set by the flow deadline instead.

Simulation runs and time:

| Scheme     |    Runs |    Time |
| ---------- | ------: | ------: |
| PipeSketch |     113 |       - |
| Dancing-Q  |      42 |       - |
| SP-PIFO    |      42 |       - |
| Priority   |      42 |       - |
| FIFO       |      42 |       - |
| DCTCP      |      42 |       - |
| **Total**  | **323** | **TBD** |

__Recommandation__: The simulations of this experiment take a long time. We recommend running it in a background container (see [Long runs](#long-runs)), so that it keeps running after the terminal is closed:

```bash
docker run -d --name pipesketch-deadline \
    -v "$PWD/schemes:/opt/simulation/schemes" \
    -v "$PWD/experiments:/opt/simulation/experiments" \
    -v "$PWD/figs:/opt/simulation/figs" \
    pipesketch-artifact bash -c "./run_all.sh deadline" # 1. run the simulations
pipesketch ./evaluate_all.sh all deadline  # 2. + 3. process the data, then plot the figures
```

Alternatively, run all three steps in the foreground:

```bash
pipesketch ./run_all.sh deadline           # 1. run the simulations
pipesketch ./evaluate_all.sh all deadline  # 2. + 3. process the data, then plot the figures
```

Or run each step separately:

```bash
# 1. run the simulations (all schemes, or only the given ones)
pipesketch ./experiments/experiment_deadline/run_simulation.sh
pipesketch ./experiments/experiment_deadline/run_simulation.sh pipesketch dctcp

# 2. process the data (all schemes, or only the given ones)
pipesketch ./experiments/experiment_deadline/process_data.sh
pipesketch ./experiments/experiment_deadline/process_data.sh pipesketch dctcp

# 3. plot the figures
pipesketch ./experiments/experiment_deadline/plot_figs.sh
```

## Testbed

The testbed part currently contains the P4 source code of PipeSketch (`testbed/pipesketch_p4/`). We are working on adding the remaining resources and will push them as soon as possible.

We therefore suggest that the AEC evaluates the [simulation part](#simulations) first. If you have any questions about the testbed part, please contact us.
