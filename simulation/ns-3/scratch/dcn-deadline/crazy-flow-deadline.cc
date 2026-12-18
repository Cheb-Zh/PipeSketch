/**
 * Author: Chengbo Zhou
 * Data: 2026.07.18
 */

#include "crazy-flow-deadline.h"

#include "ns3/applications-module.h"

CrazyFlowDeadline::CrazyFlowDeadline(const std::vector<NodeContainer>& serverNodes,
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
                                     Time sinkStopTimeSecond)
    : m_serverNodes(serverNodes),
      m_serverIps(serverIps),
      m_l4PortNum(l4PortNum),
      m_enablePerFlowTag(enablePerFlowTag),
      m_thrFlowSizeDeadline(thrFlowSizeDeadline),
      m_thrFlowSizeInit(thrFlowSizeInit),
      m_processDelay(processDelay),
      m_serverLeafLinkRate(serverLeafLinkRate),
      m_leafSpineLinkRate(leafSpineLinkRate),
      m_sourceStopTimeSecond(sourceStopTimeSecond),
      m_sinkStopTimeSecond(sinkStopTimeSecond)
{
    NS_ABORT_MSG_IF(sourceStopTimeSecond >= sinkStopTimeSecond,
                    "Source applications cannot stop after sink applications");

    m_nLeaf = serverNodes.size();
    m_nServerPerLeaf = serverNodes.at(0).GetN();
    m_nSever = m_nServerPerLeaf * m_nLeaf;

    m_rngFlowInterval = CreateObject<ExponentialRandomVariable>();
    m_rngFlowInterval->SetAttribute("Mean", DoubleValue(flowIntervalMean));
    m_rngFlowDeadline = CreateObject<ExponentialRandomVariable>();
    m_rngFlowDeadline->SetAttribute("Mean", DoubleValue(flowDeadlineMean));

    m_flowSizeTotal = 0;
    m_flowNum = 0;
}

void
CrazyFlowDeadline::Run(fs::path cdfCsvPath,
                       fs::path sinkOutputDir,
                       Time retransmissionWriteInterval)
{
    if (!fs::exists(sinkOutputDir))
    {
        fs::create_directories(sinkOutputDir);
    }
    CreateEmpiricalRandomVariable(cdfCsvPath);

    m_retransmissionOutputPath =
        sinkOutputDir.parent_path() / (sinkOutputDir.filename().string() + "_retransmission.csv");

    StartSinks(sinkOutputDir);
    ScheduleNextFlow();
    TraceRetransmissionCreateOutputFile();
    TraceRetransmissionScheduleNextWrite(retransmissionWriteInterval);
}

void
CrazyFlowDeadline::CreateEmpiricalRandomVariable(const fs::path& cdfCsvPath)
{
    std::ifstream file(cdfCsvPath);
    NS_ABORT_MSG_IF(!file.is_open(), "Error: Could not open file.");

    Ptr<EmpiricalRandomVariable> rngFlowSizeTmp = CreateObject<EmpiricalRandomVariable>();
    rngFlowSizeTmp->SetInterpolate(true);

    // Set CDF
    std::string line;
    std::getline(file, line); // remove the csv header
    while (std::getline(file, line))
    {
        std::stringstream ss(line);

        std::string flowSizeStr;
        std::string cdfStr;
        if (std::getline(ss, flowSizeStr, ',') && std::getline(ss, cdfStr, ','))
        {
            double flowSize = std::stod(flowSizeStr);
            double cdf = std::stod(cdfStr);
            rngFlowSizeTmp->CDF(flowSize, cdf);
        }
    }
    // assign the created EmpiricalRandomVariable to the class variable
    m_rngFlowSize = rngFlowSizeTmp;
}

void
CrazyFlowDeadline::StartSinks(fs::path sinkOutputDir)
{
    for (std::size_t i = 0; i < m_nLeaf; ++i)
    {
        const NodeContainer& nodesServer = m_serverNodes.at(i);
        for (std::size_t j = 0; j < m_nServerPerLeaf; ++j)
        {
            std::ostringstream ossOutputFileName;
            // both the leaf switch and server index start at 1
            ossOutputFileName << "leaf_" << i + 1 << "_server_" << j + 1 << ".csv";
            Ptr<Node> server = nodesServer.Get(j);
            Address sinkAddr(InetSocketAddress(Ipv4Address::GetAny(), m_l4PortNum));
            DeadlineSinkHelper sinkHelper("ns3::TcpSocketFactory",
                                          sinkAddr,
                                          sinkOutputDir.string(),
                                          ossOutputFileName.str());
            ApplicationContainer sinkApp = sinkHelper.Install(server);
            sinkApp.Start(Seconds(0));
            sinkApp.Stop(m_sinkStopTimeSecond);
        }
    }
}

void
CrazyFlowDeadline::StartOneFlow(Ptr<Node> sourceNode,
                                Ipv4Address sourceIp,
                                Ipv4Address sinkIp,
                                uint64_t flowSize,
                                uint32_t flowDeadline)
{
    DeadlineSourceHelper deadlineHelper("ns3::TcpSocketFactory",
                                        InetSocketAddress(sinkIp, m_l4PortNum));
    deadlineHelper.SetFlowInfo(m_flowNum, Simulator::Now().GetNanoSeconds(), flowDeadline);

    deadlineHelper.SetAttribute("PerFlowTag", BooleanValue(m_enablePerFlowTag));
    deadlineHelper.SetAttribute("MaxBytes", UintegerValue(flowSize));
    deadlineHelper.SetAttribute("SendSize",
                                UintegerValue(1400)); // set the payload size of TCP segment
    ApplicationContainer sourceApp = deadlineHelper.Install(sourceNode);
    sourceApp.Start(NanoSeconds(0)); // The start time is a relative time

    // // add TCP retransmission tracing
    // sourceApp.Get(0)->TraceConnectWithoutContext("TcpRetransmission",
    //                                              MakeBoundCallback(&TcpRetransmission,
    //                                                                std::ref(m_retransmissionPkt),
    //                                                                std::ref(m_retransmissionByte)));
}

void
CrazyFlowDeadline::ScheduleNextFlow()
{
    // get a pair of source and sink node uniformly at random
    Ptr<UniformRandomVariable> rngFlowPair = CreateObject<UniformRandomVariable>();
    rngFlowPair->SetAttribute("Min", DoubleValue(0));
    rngFlowPair->SetAttribute("Max", DoubleValue(m_nSever - 1));
    uint32_t sourceId = rngFlowPair->GetInteger();
    uint32_t sinkId = rngFlowPair->GetInteger();
    while (sourceId == sinkId)
    {
        sinkId = rngFlowPair->GetInteger();
    }
    uint32_t sourceLeafId = sourceId / m_nServerPerLeaf;
    uint32_t sourceServerId = sourceId % m_nServerPerLeaf;
    uint32_t sinkLeafId = sinkId / m_nServerPerLeaf;
    uint32_t sinkServerId = sinkId % m_nServerPerLeaf;

    Ptr<Node> sourceNode = m_serverNodes.at(sourceLeafId).Get(sourceServerId);
    Ipv4Address sourceIp = m_serverIps.at(sourceLeafId).GetAddress(sourceServerId);
    Ipv4Address sinkIp = m_serverIps.at(sinkLeafId).GetAddress(sinkServerId);

    // get flow size from web search or data mining workload
    uint64_t flowSize = m_rngFlowSize->GetInteger();
    m_flowSizeTotal += flowSize;
    m_flowNum += 1;

    // get the flow deadline. If the flow size is larger than the flow-size threshold, set the
    // deadline to 0 which indicates non deadline-constrained flows
    uint32_t flowDeadline = 0;
    if (flowSize <= m_thrFlowSizeDeadline)
    {
        // Set the minimum deadline to avoid assigning an infeasible deadline. The minimum deadline
        // is set as the sum of one processing delay and the flow transmission if the flow size is
        // smaller than m_thrFlowSizeInit; otherwise, add one extra processing delay. This setting
        // is suitable for 100Gbps link with 5 microseconds processing delay which is used in
        // PipeSketch paper.
        double extraRoomForDeadline = 0.2;
        int64_t minDeadline = m_processDelay.GetNanoSeconds() +
                              m_serverLeafLinkRate.CalculateBytesTxTime(flowSize).GetNanoSeconds();
        if (flowSize > m_thrFlowSizeInit)
        {
            minDeadline += m_processDelay.GetNanoSeconds();
        }
        minDeadline *= (1 + extraRoomForDeadline);

        flowDeadline = m_rngFlowDeadline->GetInteger();
        while (flowDeadline < minDeadline)
        {
            flowDeadline = m_rngFlowDeadline->GetInteger();
        }
    }
    // MLOG("Avg flow size: " << m_flowSizeTotal / m_flowNum);

    // schedule next flow with interval drawn from an exponential distribution,
    // in order to have poisson distribution of flow starts
    StartOneFlow(sourceNode, sourceIp, sinkIp, flowSize, flowDeadline);
    uint32_t interval = m_rngFlowInterval->GetInteger();
    if (Simulator::Now() + NanoSeconds(interval) < m_sourceStopTimeSecond)
    {
        Simulator::Schedule(NanoSeconds(interval), &CrazyFlowDeadline::ScheduleNextFlow, this);
    }
}

void
CrazyFlowDeadline::TraceRetransmissionCreateOutputFile() const
{
}

void
CrazyFlowDeadline::TraceRetransmissionScheduleNextWrite(Time interval)
{
}

void
CrazyFlowDeadline::TraceNumFlows(Time traceInterval)
{
}
