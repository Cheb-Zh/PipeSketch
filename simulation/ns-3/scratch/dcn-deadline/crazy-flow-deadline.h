/**
 * Author: Chengbo Zhou
 * Data: 2026.07.18
 */

#ifndef CRAZY_FLOW_DEADLINE_H
#define CRAZY_FLOW_DEADLINE_H

#include "ns3/core-module.h"
#include "ns3/internet-module.h"
#include "ns3/node-container.h"

#include <filesystem>
#include <iostream>
#include <string>

using namespace ns3;
namespace fs = std::filesystem;

class CrazyFlowDeadline
{
    /**
     * @brief Start flows using deadline tagging among the given nodes.
     */

  public:
    /**
     * @brief Constructor
     *
     * @param serverNodes The server node containers.
     * @param serverIps The IPv4 interface containers corresponding to the server nodes.
     * @param l4PortNum The destination port number used by the applications.
     * @param enablePerFlowTag True: enable tagging packet priority using the flow deadline, instead
     * of the remaining slack time to meet the deadline.
     * @param flowIntervalMean The mean interval between consecutive flow creations.
     * @param flowDeadlineMean The mean of the flow deadlines.
     * @param thrFlowSizeDeadline The flow-size threshold for deadline-constrained flows.
     * @param thrFlowSizeInit The flow-size threshold for the amount of data sent after TCP
     * connection establishment in the first round. The maximum value should be 65536 Bytes (i.e.,
     * maximum window size without scaling).
     * @param processDelay Emulated processing delay for kernel netowrk stack.
     * @param serverLeafLinkRate Link rate between server and leaf switch.
     * @param leafSpineLinkRate Link rate between leaf and spine switch.
     * @param sourceStopTimeSecond The time in second at which source applications stop.
     * @param sinkStopTimeSecond The time in second at which sink applications stop.
     */
    CrazyFlowDeadline(const std::vector<NodeContainer>& serverNodes,
                      const std::vector<Ipv4InterfaceContainer>& serverIps,
                      uint16_t l4PortNum,
                      bool enablePerFlowTag,
                      double flowIntervalMean,
                      double flowDeadlineMean,
                      uint32_t thrFlowSizeDeadline,
                      uint32_t thrFlowSizeInit,
                      Time processDelay,
                      DataRate serverLeafLinkRate,
                      DataRate leafSpineLinkRate,
                      Time sourceStopTimeSecond,
                      Time sinkStopTimeSecond);

    /**
     * @brief Main run to start generating TCP flows using deadline tagging randomly.
     *
     * @param cdfCsvPath Path of the .csv file containing data points used for creating the random
     * generator of flow sizes.
     * @param sinkOutputDir Output directory at sinks
     * @param retransmissionWriteInterval Time ineterval for writing the retransmission statistic
     * information into files.
     *
     */
    void Run(fs::path cdfCsvPath, fs::path sinkOutputDir, Time retransmissionWriteInterval);

    /**
     * @brief Start a DeadlineSink application at each server with a fixed port number.
     *
     * @param sinkOutputDir The output directory for storing results.
     */
    void StartSinks(fs::path sinkOutputDir);

    /**
     * @brief Start a single deadline flow bewteen a pair of source and sink node selected uniformly
     * at random.
     *
     * @param sourceNode The source node for the flow.
     * @param sourceIp The IP or the source node.
     * @param sinkIp The IP of the sink node.
     * @param flowSize The flow size in Bytes.
     * @param flowDeadline The flow deadline in nanoseconds.
     */
    void StartOneFlow(Ptr<Node> sourceNode,
                      Ipv4Address sourceIp,
                      Ipv4Address sinkIp,
                      uint64_t flowSize,
                      uint32_t flowDeadline);

  private:
    /**
     * @brief Create an empirical random variable based on a given .csv file that contains
     * data points drawn from the CDF of that distribution.
     *
     * @param cdfCsvPath Path of the .csv file containing data points.
     */
    void CreateEmpiricalRandomVariable(const fs::path& cdfCsvPath);

    /**
     * @brief Scdhedule a new deadline flow.
     */
    void ScheduleNextFlow();

    void TraceRetransmissionCreateOutputFile() const;
    void TraceRetransmissionScheduleNextWrite(Time interval);
    void TraceNumFlows(Time traceInterval);

    // Simulation configs
    const std::vector<NodeContainer> m_serverNodes;        //!< all server nodes
    const std::vector<Ipv4InterfaceContainer> m_serverIps; //!< all server IPs
    const uint16_t m_l4PortNum;                            //!< destination port number for L4
    const bool
        m_enablePerFlowTag; //!< True: enable tagging packet priority using the flow deadline,
                            //!< instead of the remaining slack time to meet the deadline.
    uint32_t m_thrFlowSizeDeadline; //!< Only flows with sizes lower than this threshold are tagged
                                    //!< with deadline
    uint32_t
        m_thrFlowSizeInit; //!< The flow-size threshold for the amount of data sent after TCP
                           //!< connection establishment in the first round. Flow size larger than
    Time m_processDelay;   //!<  Emulated processing delay for kernel network stack
    DataRate m_serverLeafLinkRate;     //!< Link rate between server and leaf switch.
    DataRate m_leafSpineLinkRate;      //!< Link rate between leaf and spine switch.
                                       //!< deadline-constrained
    const Time m_sourceStopTimeSecond; //!< the time in second at which source applications stop.
    const Time m_sinkStopTimeSecond;   //!< the time in second at which sink applications stop.

    uint32_t m_nLeaf;          //!< number of leaf switches
    uint32_t m_nServerPerLeaf; //!< number of servers connected to a leaf switch
    uint32_t m_nSever;         //!< the total number of servers in the network topology

    Ptr<ExponentialRandomVariable> m_rngFlowInterval; //!< RNG for starting flows
    Ptr<RandomVariableStream> m_rngFlowSize;          //!< RNG for creating flow sizes
    Ptr<ExponentialRandomVariable> m_rngFlowDeadline; //!< RNG for creating flow deadlines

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