# PipeSketch Artifact

This artifact consists of two parts:

- [Simulations](simulation/README.md) (`simulation/`): the ns-3 simulations of PipeSketch and the compared schemes (Dancing-Q, SP-PIFO, PIFO, FIFO and DCTCP). They run in a Docker container and need no special hardware. They consist of four experiments, each with scripts to run the simulations, process the results and plot the figures:
  - [increasing_uniform](simulation/README.md#increasing_uniform): a small microbenchmark for the introduction (Section 1).
  - [microbenchmark](simulation/README.md#microbenchmark): microbenchmarks of PipeSketch under different rank distributions (Section 6).
  - [pfabric](simulation/README.md#pfabric): flow completion times in a data center network with the web search and data mining workloads (Section 7.3).
  - [deadline](simulation/README.md#deadline): application throughput of deadline-constrained flows in a data center network (Section 7.4).
- [Testbed](testbed/README.md) (`testbed/`): the testbed experiments of PipeSketch. They require an Intel Tofino switch and a server that generates the traffic load. Two network topologies are used in the experiments, which differ in the speed of the links between the server and the switch:
  - 10 Gbps links: pFabric-style scheduling, where packets are prioritized by the size of their flow (Section 7.1).
  - 100 Gbps links: TCP and UDP scheduling with static priorities (Section 7.1).
