/**
 * Author: Chengbo Zhou
 * Data: 2026.07.05
 */

#ifndef CRAZY_FLOW_PFABRIC_H
#define CRAZY_FLOW_PFABRIC_H

#include "ns3/core-module.h"
#include "ns3/internet-module.h"
#include "ns3/node-container.h"

#include <filesystem>
#include <iostream>
#include <string>

using namespace ns3;
namespace fs = std::filesystem;

class CrazyFlowPfabric
{
    /**
     * @brief Start flows using pFabric tagging among the given nodes.
     */

  public:
    /**
     * @brief Constructor
     *
     * @param serverNodes The server node containers.
     * @param serverIps The IPv4 interface containers corresponding to the server nodes.
     * @param l4PortNum The destination port number used by the applications.
     * @param enablePfabricPerFlowTag True: enable tagging packet priority using the flow size,
     * instead of the reamining flow size.
     * @param flowIntervalMean The mean interval between consecutive flow creations.
     * @param sourceStopTimeSecond The time in second at which source applications stop.
     * @param sinkStopTimeSecond The time in second at which sink applications stop.
     */
    CrazyFlowPfabric(const std::vector<NodeContainer>& serverNodes,
                     const std::vector<Ipv4InterfaceContainer>& serverIps,
                     uint16_t l4PortNum,
                     bool enablePfabricPerFlowTag,
                     double flowIntervalMean,
                     Time sourceStopTimeSecond,
                     Time sinkStopTimeSecond);

    /**
     * @brief Main run to start generating TCP flows using pFabric tagging randomly.
     *
     * @param cdfCsvPath Path of the .csv file containing data points used for creating the random
     * generator of flow sizes.
     * @param sinkOutputDir Output directory at sinks
     * @param retransmissionWriteInterval Time ineterval for writing the retransmission statistic
     * information into files.
     *
     */
    void Run(fs::path cdfCsvPath, fs::path sinkOutputDir, Time retransmissionWriteInterval);

  private:
    /**
     * @brief Start a PfabricSink application at each server with a fixed port number.
     *
     * @param sinkOutputDir The output directory for storing results.
     */
    void StartSinks(fs::path sinkOutputDir);

    /**
     * @brief Start a single pFabric flow bewteen a pair of source and sink node selected uniformly
     * at random.
     *
     * @param sourceNode The source node for the flow.
     * @param sourceIp The IP or the source node.
     * @param sinkIp The IP of the sink node.
     * @param flowSize The flow size in Bytes.
     */
    void StartOneFlow(Ptr<Node> sourceNode,
                      Ipv4Address sourceIp,
                      Ipv4Address sinkIp,
                      uint64_t flowSize);
    /**
     * @brief Create an empirical random variable based on a given .csv file that contains
     * data points drawn from the CDF of that distribution.
     *
     * @param cdfCsvPath Path of the .csv file containing data points.
     */
    void CreateEmpiricalRandomVariable(const fs::path& cdfCsvPath);

    /**
     * @brief Scdhedule a new pFabric flow.
     */
    void ScheduleNextFlow();

    void TraceRetransmissionCreateOutputFile() const;
    void TraceRetransmissionScheduleNextWrite(Time interval);
    void TraceNumFlows(Time traceInterval);

    // Simulation configs
    const std::vector<NodeContainer> m_serverNodes;        //!< all server nodes
    const std::vector<Ipv4InterfaceContainer> m_serverIps; //!< all server IPs
    const uint16_t m_l4PortNum;                            //!< destination port number for L4
    const bool m_enablePfabricPerFlowTag;                  //!< enable pFabric per-flow tagging
    const Time m_sourceStopTimeSecond; //!< the time in second at which source applications stop.
    const Time m_sinkStopTimeSecond;   //!< the time in second at which sink applications stop.

    uint32_t m_nLeaf;          //!< number of leaf switches
    uint32_t m_nServerPerLeaf; //!< number of servers connected to a leaf switch
    uint32_t m_nSever;         //!< the total number of servers in the network topology
    Ptr<ExponentialRandomVariable> m_rngFlowInterval; //!< random vairable for starting flows
    Ptr<RandomVariableStream> m_rngFlowSize;          //!< random variable for creating flow sizes

    uint64_t m_flowSizeTotal; //!< the total number of flow sizes (in Bytes) generated
    uint64_t m_flowNum;       //!< the total number of flows generated
    bool m_tracingTag = true; //!<  enable tracing

    // Trace TCP retransmission
    uint64_t m_retransmissionPkt = 0;
    uint64_t m_retransmissionByte = 0;
    uint64_t m_lastRetransmissionPkt = 0;
    uint64_t m_lastRetransmissionByte = 0;
    fs::path m_retransmissionOutputPath;
};

#endif