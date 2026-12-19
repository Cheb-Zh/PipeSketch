# PipeSketch Artifact

This artifact consists of two parts: the [simulations](#simulations) (`simulation/`) and the [testbed](#testbed) experiments (`testbed/`). Each part has its own README with the detailed instructions. The section numbers in parentheses, e.g. (Section 7.1), refer to the sections of the paper whose results an experiment reproduces.

## Simulations

The simulations evaluate PipeSketch and the compared schemes (Dancing-Q, SP-PIFO, PIFO, FIFO and DCTCP) in ns-3. They consist of four experiments, each with scripts to run the simulations, process the results and plot the figures:

- [increasing_uniform](simulation/README.md#increasing_uniform): a small microbenchmark for the introduction (Section 1).
- [microbenchmark](simulation/README.md#microbenchmark): microbenchmarks of PipeSketch under different rank distributions (Section 6).
- [pfabric](simulation/README.md#pfabric): flow completion times in a data center network with the web search and data mining workloads (Section 7.3).
- [deadline](simulation/README.md#deadline): application throughput of deadline-constrained flows in a data center network (Section 7.4).

See [simulation/README.md](simulation/README.md) for how to build and run them.

### Requirements

- [ns-3](https://www.nsnam.org/) (version 3.45) with our modules. It is included in `simulation/ns-3/` and built inside the Docker image, so it does not need to be installed separately.
- [Docker](https://www.docker.com/), to build the image and run the simulations. No special hardware is needed.
- About 100 GB of free disk space for the results of all simulations.
- Enough memory for the simulations that run in parallel: up to about 6.5 GB per simulation (see [Experiments](simulation/README.md#experiments) for how to set the number of parallel simulations).

## Testbed

The testbed experiments evaluate PipeSketch on an Intel Tofino switch. Two network topologies are used in the experiments, which differ in the speed of the links between the server and the switch:

- 10 Gbps links: pFabric-style scheduling, where packets are prioritized by the size of their flow (Section 7.1).
- 100 Gbps links: TCP and UDP scheduling with static priorities (Section 7.1).

See [testbed/README.md](testbed/README.md) for the current state of the testbed part.

### Requirements

- An Intel Tofino switch, to run the P4 program of PipeSketch.
- A server that generates the traffic load with the [TRex](https://trex-tgn.cisco.com/) traffic generator. Its network interface cards (NICs) must support [DPDK](https://www.dpdk.org/), which TRex requires. The NICs supported by TRex are listed in the [TRex manual](https://trex-tgn.cisco.com/trex/doc/trex_manual.html#_hardware_recommendations) ("Supported NICs" table).
- Links of both speeds between the server and the switch: 10 Gbps and 100 Gbps.
