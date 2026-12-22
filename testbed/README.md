# PipeSketch Artifact: Testbed

PipeSketch is evaluated on a hardware testbed that consists of an Intel Tofino switch and a server. The server generates the traffic load with [TRex](https://trex-tgn.cisco.com/). The traffic leaves the server on one switch port, the source port, and the switch forwards it back to the server on another port, the destination port. PipeSketch runs on the Tofino switch and schedules packets at the destination port. An interactive controller configures the switch and updates the queue bounds of PipeSketch at runtime.

The x86 host CPU of the Tofino switch runs Ubuntu 20.04.6 and uses Intel P4 Studio (SDE) 9.13.1. We tested the server running TRex with both Ubuntu 20.04.6 and Ubuntu 22.04.5.

## Directory Structure

```
testbed/
├── pipesketch_tofino/
│   ├── p4_src/                         # P4 source code
│   │   ├── pipesketch.p4               # main program including ingress pipeline
│   │   ├── egress_pipeline.p4          # egress pipeline
│   │   └── common/                     # headers, parsers, deparsers and constants
│   ├── controller/                     # controller
│   │   ├── pipesketch_controller.py    # controller shell
│   │   ├── pipesketch_manager.py       # manager for the global quantile sketch
│   │   ├── ddsketch.py                 # DDSketch math of the Tofino implementation
│   │   ├── scripts/generate_config.py  # generates the switch configuration
│   │   └── configs/                    # switch configurations
│   └── trex/                           # TRex configuration, traffic profiles and scripts
├── evaluation_scripts/
│   ├── common/                         # shared parameters (config_<experiment>.py) and paths
│   └── plotting_scripts/               # plotting scripts
├── results/                            # experiment results
├── figs/                               # generated figures
└── requirements.txt                    # Python packages for plotting
```

## How It Works

The testbed part contains three experiments. The table lists the link speed at which the server sends the traffic (TX) and the rate at which it receives it (RX). The RX rate is set by shaping the destination port of the switch, which makes it the bottleneck:

| Experiment                                                    | TX Link Speed | RX Rate (Shaped) |
| :------------------------------------------------------------ | ------------: | ---------------: |
| [SRPT scheduling with pFabric](#srpt-scheduling-with-pfabric) |       10 Gbps |           1 Gbps |
| [TCP flow scheduling](#tcp-flow-scheduling)                   |      100 Gbps |          50 Gbps |
| [UDP flow scheduling](#udp-flow-scheduling)                   |      100 Gbps |          10 Gbps |

Each experiment takes the following steps:

1. [Compile the P4 program and run it on the switch](#1-compile-and-run-the-p4-program).
2. [Generate the switch configuration](#2-generate-the-switch-configuration).
3. [Run the controller](#3-run-the-controller).
4. [Generate the traffic load with TRex](#4-generate-the-load-with-trex).
5. [Collect the results and plot the figures](#5-collect-the-results-and-plot-the-figures).

### 1. Compile and Run the P4 Program

The P4 source code is in [`pipesketch_tofino/p4_src/`](pipesketch_tofino/p4_src/), and all its parameters are set in [`pipesketch_tofino/p4_src/common/types.p4`](pipesketch_tofino/p4_src/common/types.p4). The quantile sketch uses $A = 32$ and $N = 32$: $A$ sets the estimation accuracy of the sketch and is derived from the relative accuracy $\alpha$ of [DDSketch](https://www.vldb.org/pvldb/vol12/p2195-masson.pdf), and $N$ is the bit width of the packet ranks.

The only parameter you need to adapt to your testbed is the destination port, `DST_PORT_FOR_SKETCH`, at which PipeSketch is applied. Before compiling, set it to the device port (`dev_port`) of your destination port. We used port 13 for the 10 Gbps experiment and port 20 for the 100 Gbps experiments:

```p4
// const PortId_t DST_PORT_FOR_SKETCH = 20; // Experiment on 100G server
const PortId_t DST_PORT_FOR_SKETCH = 13; // Experiment on 10G server
```

We tested the code on an Edgecore DCS801 (Wedge100BF-32QS) switch with a Tofino 1 ASIC. It has __NOT__ been tested on switches with a Tofino 2 ASIC.

We used Intel P4 Studio (SDE) 9.13.1, installed in `/opt/bf-sde-9.13.1/`. Set the following environment variables to the path of your SDE:

```bash
export SDE=/opt/bf-sde-9.13.1
export SDE_INSTALL=$SDE/install
export PATH=$PATH:$SDE_INSTALL/bin
```

Compile the program with the P4 compiler of the SDE:

```bash
$SDE_INSTALL/bin/bf-p4c -b tofino --verbose 3 -o pipesketch_tofino/p4_src/build pipesketch_tofino/p4_src/pipesketch.p4
```

Then load it on the switch:

```bash
$SDE/run_switchd.sh --arch tf1 -c "$PWD/pipesketch_tofino/p4_src/build/pipesketch.conf"
```

Keep `run_switchd.sh` running in its own terminal during the experiment.

### 2. Generate the Switch Configuration

The controller configures the switch from a JSON file in [`pipesketch_tofino/controller/configs/`](pipesketch_tofino/controller/configs/). The file sets the ports, shapes the destination port to the bottleneck rate, sets the priorities of the eight queues at the destination port (queue 0 has the highest priority) and fills all tables of the P4 program, including the DDSketch lookup tables.

You can use the configurations we used, one per experiment, or generate a new one:

| Configuration                 | Experiment                   | Source Port | Destination Port | Link Speed, FEC | Bottleneck Rate |
| ----------------------------- | ---------------------------- | ----------: | ---------------: | --------------- | --------------: |
| `config_10g_backup.json`      | SRPT scheduling with pFabric |          12 |               13 | 10G, none       |          1 Gbps |
| `config_100g_tcp_backup.json` | TCP flow scheduling          |          28 |               20 | 100G, RS        |         50 Gbps |
| `config_100g_udp_backup.json` | UDP flow scheduling          |          28 |               20 | 100G, RS        |         10 Gbps |

If you use our configurations, replace the port numbers with the device ports (`dev_port`) your server is connected to. You can also generate a new configuration. For example, the configuration of the SRPT experiment (10 Gbps links, destination port shaped to 1 Gbps):

```bash
python3 pipesketch_tofino/controller/scripts/generate_config.py \
    --src-port <src_dev_port> --dst-port <dst_dev_port> \
    --speed BF_SPEED_10G --fec BF_FEC_TYP_NONE \
    --shaping-rate-kbps 1000000
```

The generator writes five files to `pipesketch_tofino/controller/configs/` and overwrites the files it generated before; use `--output-dir` to keep them in another directory. `config.json` holds the complete configuration; the other four hold parts of it (`ports_config.json`, `tables_config.json`, `ddsketch_config.json`, `queues_config.json`). Other useful options:

- `--port-operation mod`: change ports that already exist instead of adding them.
- `--queue-map-from-switch`: read the physical queues of the destination port from the running switch instead of assuming the default allocation of the SDE.
- `--tcp-src`: the source subnet of the traffic that PipeSketch schedules (default `16.0.0.0/8`, which the TRex scripts use).

__Note__: The destination port passed with `--dst-port` must equal `DST_PORT_FOR_SKETCH` in the P4 program (see [step 1](#1-compile-and-run-the-p4-program)).

### 3. Run the Controller

The controller runs on the x86 host CPU of the switch and controls the switch ASIC through the BFRT gRPC server of `bf_switchd`, which `run_switchd.sh` starts. It uses only the Python libraries of the SDE, which it finds through `SDE_INSTALL` (default `/opt/bf-sde-9.13.1/install`), and needs no other packages. Start it in a second terminal on the switch while `run_switchd.sh` is running:

```bash
python3 pipesketch_tofino/controller/pipesketch_controller.py
```

Inside the controller shell, connect to the switch and load the configuration (check it with `--dry-run` first):

```text
controller> init
controller> init_tables pipesketch_tofino/controller/configs/config.json --dry-run
controller> init_tables pipesketch_tofino/controller/configs/config.json
```

`init` connects to the switch. To use one of our configurations, replace `config.json` with its file name, e.g. `config_10g_backup.json`.

Select the pipeline of the source port, which receives the traffic; the controller writes the queue bounds to this pipeline. In our testbed, it is pipeline 0:

```text
controller> pipe 0
```

Set the number of windows of PipeSketch, i.e., the number of most recent sketch intervals from which the queue bounds are computed, for example five:

```text
controller> sketch_init 5
```

Start updating the queue bounds, and write the statistics collected by each update to a CSV file in [`results/`](results/):

```text
controller> feedback_start --csv results/<file_name>.csv
```

The controller now updates the queue bounds in the background. Each update reads the queue depths and the quantile sketch constructed in the switch, computes the share of each queue from the queue depths, sets the queue bounds to the matching quantiles of the ranks, and writes them to the switch.

Check the status of the updates:

```text
controller> feedback_status
```

Stop updating the queue bounds after the experiment:

```text
controller> feedback_stop
```

`help` lists all commands; `exit` or Ctrl+D closes the controller.

__Note__: Restart the P4 program ([step 1](#1-compile-and-run-the-p4-program)) and the controller ([step 3](#3-run-the-controller)) between experiments, so that each experiment starts from an empty sketch.

### 4. Generate the Load with TRex

We used [TRex 3.07](https://trex-tgn.cisco.com/trex/release/) to generate the traffic load. TRex requires NICs that support DPDK (see the [supported NICs](https://trex-tgn.cisco.com/trex/doc/trex_manual.html#_hardware_recommendations)). Set it up on the server as follows.

#### 1. Download TRex

Download TRex and extract it in `/opt/`:

```bash
cd /opt
sudo wget https://trex-tgn.cisco.com/trex/release/v3.07.tar.gz
sudo tar -xzf v3.07.tar.gz
sudo chown -R "$USER": /opt/v3.07
```

#### 2. Create the TRex Configuration File

TRex reads its configuration from `/etc/trex_cfg.yaml`. Copy our configuration [`pipesketch_tofino/trex/trex_cfg.yaml`](pipesketch_tofino/trex/trex_cfg.yaml) there (from the `testbed/` directory) and replace the two interfaces with the PCI addresses of your NIC ports:

```bash
sudo cp pipesketch_tofino/trex/trex_cfg.yaml /etc/trex_cfg.yaml
```

```yaml
- port_limit      : 2
  version         : 2
#List of interfaces. Change to suit your setup. Use ./dpdk_setup_ports.py -s to see available options
  interfaces    : ["09:00.0","09:00.1"]
  port_info       :  # Port IPs. Change to suit your needs. In case of loopback, you can leave as is.
          - ip         : 1.1.1.1
            default_gw : 2.2.2.2
          - ip         : 2.2.2.2
            default_gw : 1.1.1.1
  memory:
    mbuf_2048: 131072
    mbuf_4096: 131072
```

The first interface is connected to the source port of the switch and the second to the destination port. To find the PCI addresses of your NIC ports, run from `/opt/v3.07/`:

```bash
sudo ./dpdk_setup_ports.py -s
```

Bind the two interfaces in `/etc/trex_cfg.yaml` to DPDK, and return them to their Linux driver after the experiments with `-L`. Run from `/opt/v3.07/`:

```bash
sudo ./dpdk_setup_ports.py       # bind the interfaces to DPDK
sudo ./dpdk_setup_ports.py -L    # return them to Linux
```

#### 3. Copy the Traffic Profiles and Scripts

The traffic profiles and scripts of the experiments are in [`pipesketch_tofino/trex/`](pipesketch_tofino/trex/). Copy them into the TRex directory, where TRex expects them:

| File                                                                      | Destination in `/opt/v3.07/`                                   | Used By                                                       |
| ------------------------------------------------------------------------- | -------------------------------------------------------------- | ------------------------------------------------------------- |
| [`pfabric_tcp_profile.py`](pipesketch_tofino/trex/pfabric_tcp_profile.py) | `astf/`                                                        | [SRPT scheduling with pFabric](#srpt-scheduling-with-pfabric) |
| [`cdf_websearch.csv`](pipesketch_tofino/trex/cdf_websearch.csv)           | `datasets/`                                                    | [SRPT scheduling with pFabric](#srpt-scheduling-with-pfabric) |
| [`static_tcp_profile.py`](pipesketch_tofino/trex/static_tcp_profile.py)   | `astf/`                                                        | [TCP flow scheduling](#tcp-flow-scheduling)                   |
| [`static_udp_run.py`](pipesketch_tofino/trex/static_udp_run.py)           | `automation/trex_control_plane/interactive/trex/examples/stl/` | [UDP flow scheduling](#udp-flow-scheduling)                   |

Run the following commands from the `testbed/` directory. They also create the directory `outputs/`, where `static_udp_run.py` writes the receive rates of the UDP experiment:

```bash
TREX_DIR=/opt/v3.07
mkdir -p "$TREX_DIR/datasets" "$TREX_DIR/outputs"
cp pipesketch_tofino/trex/cdf_websearch.csv "$TREX_DIR/datasets/"
cp pipesketch_tofino/trex/pfabric_tcp_profile.py pipesketch_tofino/trex/static_tcp_profile.py "$TREX_DIR/astf/"
cp pipesketch_tofino/trex/static_udp_run.py "$TREX_DIR/automation/trex_control_plane/interactive/trex/examples/stl/"
```

These commands need no `sudo` if you have taken ownership of `/opt/v3.07/` (see [step 1](#1-download-trex)). If you installed TRex in another directory, change `TREX_DIR`, and also `TREX_VERSION` at the top of `static_udp_run.py`, which sets its output path `/opt/<TREX_VERSION>/outputs/`.

#### 4. Generate Traffic

During the experiments, start the TRex server from `/opt/v3.07/` and keep it running in its own terminal:

```bash
sudo ./t-rex-64 -i --astf   # advanced stateful (ASTF) mode, for the TCP experiments
sudo ./t-rex-64 -i          # stateless (STL) mode for the UDP experiment
```

For the TCP experiments, start the TRex console from `/opt/v3.07/` in a second terminal; it connects to the running server:

```bash
./trex-console
```

The UDP experiment does not use the console: its Python script connects to the server itself. The traffic profiles and commands of each experiment are given in [Experiments](#experiments).

### 5. Collect the Results and Plot the Figures

The experiments produce three kinds of results, which are stored in [`results/`](results/):

- Flow completion times (FCTs), as `.pcap` files with the TCP SYN and FIN packets of each flow, captured by TRex. They are used in the [SRPT scheduling with pFabric](#srpt-scheduling-with-pfabric) and [TCP flow scheduling](#tcp-flow-scheduling) experiments.
- Statistics of the queue bound updates, as `.csv` files written by the controller (see [step 3](#3-run-the-controller)). They are used in the [SRPT scheduling with pFabric](#srpt-scheduling-with-pfabric) and [TCP flow scheduling](#tcp-flow-scheduling) experiments.
- Receive rates of each flow, as `.csv` files recorded by TRex. They are used in the [UDP flow scheduling](#udp-flow-scheduling) experiment.

The plotting scripts in [`evaluation_scripts/plotting_scripts/`](evaluation_scripts/plotting_scripts/) read the results from [`results/`](results/) and write the figures to [`figs/`](figs/). The parameters shared by the scripts of an experiment are set in [`evaluation_scripts/common/`](evaluation_scripts/common/) (e.g. `config_pfabric.py`), and the paths in `evaluation_scripts/common/paths.py`. Run a script from the `testbed/` directory, for example:

```bash
python3 evaluation_scripts/plotting_scripts/tofino_pfabric_fct_plot.py
```

The scripts need Python 3 with matplotlib, NumPy, pandas and [Scapy](https://scapy.net/) (for the `.pcap` files). Install them with:

```bash
python3 -m pip install -r requirements.txt
```

## Experiments

Each experiment is run three times with PipeSketch, with 1, 5 and 10 windows (`sketch_init 1`, `sketch_init 5`, `sketch_init 10`). The figures compare PipeSketch with a single FIFO queue. We provide the FIFO results in [`results/`](results/), so you do not need to run FIFO. To run it yourself, you need a simple P4 program that forwards packets between the two ports (L1 forwarding) and a port configuration with the same link speed and bottleneck rate.

__Note__: A few TCP flows may not complete because connection drops. Stop waiting when the number of active flows no longer decreases. The plotting scripts only use the flows with both a SYN and a FIN packet in the capture.


### SRPT Scheduling with pFabric

The server sends 2000 TCP (CUBIC) flows whose sizes are drawn randomly from the [web search workload](pipesketch_tofino/trex/cdf_websearch.csv). The links run at 10 Gbps, and the destination port is shaped to 1 Gbps.

#### Overview

- P4 program: `DST_PORT_FOR_SKETCH` = your destination port (13 in our testbed).
- Configuration: `config_10g_backup.json` with your ports, or generate one:
  ```bash
  python3 pipesketch_tofino/controller/scripts/generate_config.py \
      --src-port <src_dev_port> --dst-port <dst_dev_port> \
      --speed BF_SPEED_10G --fec BF_FEC_TYP_NONE \
      --shaping-rate-kbps 1000000
  ```
- Results:
  - `tofino_pipesketch_queue_bounds_1gbps_cubic_2000_flows_pfabric_numwnd_<num_wnds>_seed_1_run_<run>.csv`
  - `tofino_pipesketch_fct_1gbps_cubic_2000_flows_pfabric_numwnd_<num_wnds>_seed_1_run_<run>.pcap`
- FIFO result (provided): `tofino_fifo_fct_1gbps_cubic_2000_flows_pfabric_seed_1_run_1.pcap`

Figures (plotting scripts in `evaluation_scripts/plotting_scripts/`):

| Figure                                                                                                       | Plotting Script                          | Paper Figure          |
| ------------------------------------------------------------------------------------------------------------ | ---------------------------------------- | --------------------- |
| `figs/tofino_fct_1gbps_cubic_2000_flows_pfabric_numwnd_<num_wnds>_seed_1_run_<run>_histogram.png`            | `tofino_pfabric_fct_plot.py`             | Figure 8(a), 22(a, b) |
| `figs/tofino_num_flows_actived_1gbps_cubic_2000_flows_pfabric_numwnd_<num_wnds>_seed_1_run_<run>.png`        | `tofino_pfabric_num_flows_over_time.py`  | Figure 8(b), 22(c, d) |
| `figs/tofino_pipesketch_cdf_partition_1gbps_cubic_2000_flows_pfabric_numwnd_<num_wnds>_seed_1_run_<run>.png` | `tofino_pfabric_cdf_portion_plot.py`     | Figure 8(c), 22(e, f) |
| `figs/tofino_pipesketch_queue_pkt_counts_1gbps_cubic_2000_flows_pfabric_seed_1_run_<run>.png`                | `tofino_pfabric_queue_pkt_count_plot.py` | Figure 8(d)           |

#### Run the Experiment

Run the experiment once for each number of windows (1, 5 and 10). Each run takes the following steps, where `<num_wnds>` is the number of windows and `<run>` the run index (1 by default, as `run_index` in [`config_pfabric.py`](evaluation_scripts/common/config_pfabric.py)).

1. On the switch, set `DST_PORT_FOR_SKETCH` to your destination port, then compile and load the P4 program as in [Compile and Run the P4 Program](#1-compile-and-run-the-p4-program).

2. On the switch, start the controller as in [Run the Controller](#3-run-the-controller), and run in the controller shell:

   ```text
   controller> init
   controller> init_tables pipesketch_tofino/controller/configs/<switch_config>.json
   controller> pipe <pipe_id>
   controller> sketch_init <num_wnds>
   controller> feedback_start --csv results/tofino_pipesketch_queue_bounds_1gbps_cubic_2000_flows_pfabric_numwnd_<num_wnds>_seed_1_run_<run>.csv
   ```

   `<switch_config>` is `config_10g_backup` with your ports, or the configuration you generated (`config`). `<pipe_id>` is the pipeline of the source port (0 in our testbed). The controller now updates the queue bounds until you stop it in step 6.

3. On the server, start the TRex server in ASTF mode from `/opt/v3.07/` and keep it running (see [Generate Traffic](#4-generate-traffic)):

   ```bash
   sudo ./t-rex-64 -i --astf
   ```

4. In a second terminal on the server, start the TRex console from `/opt/v3.07/`. Start capturing the TCP SYN and FIN packets on both ports, which are used to compute the FCTs, and then start the 2000 TCP flows, whose sizes are drawn from the web search workload:

   ```bash
   ./trex-console
   ```

   ```text
   trex> capture record start --tx 0 1 -l 10000 -f "(tcp[13] & 0x12 == 0x02) or (tcp[13] & 0x01 != 0)"
   trex> start -f astf/pfabric_tcp_profile.py -t --flow_num 2000 --win 1024 --seed 1
   ```

   `capture record start` prints the ID of the capture, which you need in step 6. The capture keeps at most 10000 packets (`-l`).

5. Wait until all flows have completed. You can monitor the flows in the text UI of the console: enter `tui`, then press `t` to show the flow statistics. The experiment has finished when no flows are active.

6. Stop the capture and save it as a `.pcap` file. The path is relative to `/opt/v3.07/`:

   ```text
   trex> capture record stop -i <capture_id> -o outputs/tofino_pipesketch_fct_1gbps_cubic_2000_flows_pfabric_numwnd_<num_wnds>_seed_1_run_<run>.pcap
   ```

   Then stop updating the queue bounds in the controller shell:

   ```text
   controller> feedback_stop
   ```

7. Copy both result files to [`results/`](results/) on the machine where you plot the figures: the `.csv` file from `testbed/results/` on the switch, and the `.pcap` file from `/opt/v3.07/outputs/` on the server.

8. Before the next run, stop the TRex server and console, the controller and `run_switchd.sh`, and start everything again from step 1. This way, each run starts with an empty sketch and clean switch and TRex state.

#### Plot the Figures

Make sure that the result files of all three runs are in [`results/`](results/), together with the FIFO result we provide, and that `run_index` in [`config_pfabric.py`](evaluation_scripts/common/config_pfabric.py) matches `<run>` in their names. Then run the four plotting scripts from the `testbed/` directory:

```bash
python3 evaluation_scripts/plotting_scripts/tofino_pfabric_fct_plot.py
python3 evaluation_scripts/plotting_scripts/tofino_pfabric_num_flows_over_time.py
python3 evaluation_scripts/plotting_scripts/tofino_pfabric_cdf_portion_plot.py
python3 evaluation_scripts/plotting_scripts/tofino_pfabric_queue_pkt_count_plot.py
```

The scripts write ten figures to [`figs/`](figs/), listed in the table above: three figures each from the first three scripts (one per number of windows) and one figure from the last script (all numbers of windows). Each script prints `Plot completes: <figure>` for every figure.

### TCP Flow Scheduling

The server sends 1000 TCP (CUBIC) flows of 1 GB each, with static priorities. The links run at 100 Gbps, and the destination port is shaped to 50 Gbps.

#### Overview

- P4 program: `DST_PORT_FOR_SKETCH` = your destination port (20 in our testbed).
- Configuration: `config_100g_tcp_backup.json` with your ports, or generate one:
  ```bash
  python3 pipesketch_tofino/controller/scripts/generate_config.py \
      --src-port <src_dev_port> --dst-port <dst_dev_port> \
      --speed BF_SPEED_100G --fec BF_FEC_TYP_RS \
      --shaping-rate-kbps 50000000
  ```
- Results:
  - `tofino_pipesketch_queue_bounds_50gbps_cubic_1000_flows_size_1gb_numwnd_<num_wnds>_run_<run>.csv`
  - `tofino_pipesketch_fct_50gbps_cubic_1000_flows_size_1gb_numwnd_<num_wnds>_run_<run>.pcap`
- FIFO result (provided): `tofino_fifo_fct_50gbps_cubic_1000_flows_size_1gb_run_1.pcap`

Figures (plotting scripts in `evaluation_scripts/plotting_scripts/`):

| Figure                                                                                                 | Plotting Script                  | Paper Figure   |
| ------------------------------------------------------------------------------------------------------ | -------------------------------- | -------------- |
| `figs/tofino_fct_50gbps_cubic_1000_flows_size_1gb_numwnd_<num_wnds>_run_<run>.png`                     | `tofino_tcp_fct_plot.py`         | Figure 9(a, b) |
| `figs/tofino_pipesketch_queue_bounds_50gbps_cubic_1000_flows_size_1gb_numwnd_<num_wnds>_run_<run>.png` | `tofino_tcp_queue_bound_plot.py` | Figure 9(c, d) |

#### Run the Experiment

Run the experiment as in the [SRPT scheduling experiment](#run-the-experiment), once for each number of windows (1, 5 and 10), with the following differences (`<run>` is 1 by default, as `run_index` in [`config_tcp.py`](evaluation_scripts/common/config_tcp.py)):

- Step 1: set `DST_PORT_FOR_SKETCH` to your 100 Gbps destination port (20 in our testbed).
- Step 2: load `config_100g_tcp_backup` with your ports, or the configuration you generated, and write the queue bounds to:
  ```text
  controller> feedback_start --csv results/tofino_pipesketch_queue_bounds_50gbps_cubic_1000_flows_size_1gb_numwnd_<num_wnds>_run_<run>.csv
  ```
- Step 4: after starting the capture with the same command, start the 1000 TCP flows. Each flow sends 100 chunks (`--loop`) of 10000 KB (`--size`), i.e., 1 GB, with a maximum window of 1024 KB (`--win`):
  ```text
  trex> start -f astf/static_tcp_profile.py -t --flow_num 1000 --size 10000 --loop 100 --win 1024
  ```
- Step 6: save the capture as:
  ```text
  trex> capture record stop -i <capture_id> -o outputs/tofino_pipesketch_fct_50gbps_cubic_1000_flows_size_1gb_numwnd_<num_wnds>_run_<run>.pcap
  ```

#### Plot the Figures

Make sure that the result files of all three runs are in [`results/`](results/), together with the FIFO result we provide, and that `run_index` in [`config_tcp.py`](evaluation_scripts/common/config_tcp.py) matches `<run>` in their names. Then run the two plotting scripts from the `testbed/` directory:

```bash
python3 evaluation_scripts/plotting_scripts/tofino_tcp_fct_plot.py
python3 evaluation_scripts/plotting_scripts/tofino_tcp_queue_bound_plot.py
```

The scripts write six figures to [`figs/`](figs/), listed in the table above: three from each script, one per number of windows. Each script prints `Plot completes: <figure>` for every figure.

### UDP Flow Scheduling

The server sends 100 UDP flows with static priorities. The links run at 100 Gbps, and the destination port is shaped to 10 Gbps.

#### Overview

- P4 program: `DST_PORT_FOR_SKETCH` = your destination port (20 in our testbed).
- Configuration: `config_100g_udp_backup.json` with your ports, or generate one:
  ```bash
  python3 pipesketch_tofino/controller/scripts/generate_config.py \
      --src-port <src_dev_port> --dst-port <dst_dev_port> \
      --speed BF_SPEED_100G --fec BF_FEC_TYP_RS \
      --shaping-rate-kbps 10000000
  ```
- Results: `tofino_pipesketch_rx_rate_10gbps_udp_100_flows_numwnd_<num_wnds>_run_<run>.csv`
- FIFO result (provided): `tofino_fifo_rx_rate_10gbps_udp_100_flows_run_1.csv`

Figures (plotting scripts in `evaluation_scripts/plotting_scripts/`):

| Figure                                                                                | Plotting Script              | Paper Figure     |
| ------------------------------------------------------------------------------------- | ---------------------------- | ---------------- |
| `figs/tofino_fifo_rx_rate_10gbps_udp_100_flows_run_<run>.png`                         | `tofino_udp_rx_rate_plot.py` | Figure 10(b)     |
| `figs/tofino_pipesketch_rx_rate_10gbps_udp_100_flows_numwnd_<num_wnds>_run_<run>.png` | `tofino_udp_rx_rate_plot.py` | Figure 10(a), 22 |

#### Run the Experiment

Run the experiment once for each number of windows (1, 5 and 10). The switch side is the same as in the [SRPT scheduling experiment](#run-the-experiment), but TRex runs in stateless mode, and the traffic is generated by the Python script `static_udp_run.py` instead of the TRex console. `<run>` is 1 by default, as `run_index` in [`config_udp.py`](evaluation_scripts/common/config_udp.py).

1. On the switch, set `DST_PORT_FOR_SKETCH` to your 100 Gbps destination port (20 in our testbed), then compile and load the P4 program as in [Compile and Run the P4 Program](#1-compile-and-run-the-p4-program).

2. On the switch, start the controller as in [Run the Controller](#3-run-the-controller), and run in the controller shell:

   ```text
   controller> init
   controller> init_tables pipesketch_tofino/controller/configs/<switch_config>.json
   controller> pipe <pipe_id>
   controller> sketch_init <num_wnds>
   controller> feedback_start
   ```

   `<switch_config>` is `config_100g_udp_backup` with your ports, or the configuration you generated (`config`). The figures of this experiment do not use the statistics of the queue bound updates, so `--csv` is optional here.

3. On the server, start the TRex server in stateless mode from `/opt/v3.07/` and keep it running. We recommend the software mode (`--software`):

   ```bash
   sudo ./t-rex-64 -i --software
   ```

   The script measures the receive rate of each flow with the flow statistics of TRex. Depending on the NIC, these statistics are processed by the NIC hardware and may stay empty on the receiving port. The software mode processes them in software instead and avoids this problem.

4. In a second terminal on the server, run the script from `/opt/v3.07/`. It starts 100 UDP flows, each sending 200000 packets per second (about 1 Gbps). The flows are started one after the other, one per second (`--flow_iat`), in increasing order of priority: the first flow has the lowest priority and the last one the highest:

   ```bash
   python3 automation/trex_control_plane/interactive/trex/examples/stl/static_udp_run.py --flow_rate_pps 200000 --num_streams 100 --flow_iat 1
   ```

   The script stops by itself after about 100 seconds and writes the receive rate of each flow over time to `/opt/v3.07/outputs/pipesketch_udp_flow_stats.csv`.

5. Stop updating the queue bounds in the controller shell:

   ```text
   controller> feedback_stop
   ```

6. The script always writes to the same file, so rename it before the next run, and copy it to [`results/`](results/) on the machine where you plot the figures:

   ```bash
   mv /opt/v3.07/outputs/pipesketch_udp_flow_stats.csv \
      /opt/v3.07/outputs/tofino_pipesketch_rx_rate_10gbps_udp_100_flows_numwnd_<num_wnds>_run_<run>.csv
   ```

7. Before the next run, stop the TRex server, the controller and `run_switchd.sh`, and start everything again from step 1.

#### Plot the Figures

Make sure that the result files of all three runs are in [`results/`](results/), together with the FIFO result we provide, and that `run_index` in [`config_udp.py`](evaluation_scripts/common/config_udp.py) matches `<run>` in their names. Then run the plotting script from the `testbed/` directory:

```bash
python3 evaluation_scripts/plotting_scripts/tofino_udp_rx_rate_plot.py
```

The script writes four figures to [`figs/`](figs/), listed in the table above: one for FIFO and one for each number of windows of PipeSketch. It prints `Plot completes: <figure>` for every figure.
