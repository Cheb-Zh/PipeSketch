/**
 * Author: Chengbo Zhou
 * Data: 2026.07.18
 */

/**
 * This script is used to run the deadline DCN evaluations for different scheduling schemes
 * that approximate priority queuing.
 */

#include "crazy-flow-deadline.h"
#include "link-util-tracer.h"

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/flow-monitor-helper.h"
#include "ns3/internet-module.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/traffic-control-module.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <iostream>
#include <string>

#define MLOG(msg) std::cout << msg << std::endl

using namespace ns3;
namespace fs = std::filesystem;

NS_LOG_COMPONENT_DEFINE("DcnDeadline");

/************************************************************/
/*************************** Main ***************************/
/************************************************************/
int
main(int argc, char* argv[])

{
    Time::SetResolution(Time::NS);

    // LogComponentEnable("DeadlineSink", ns3::LOG_LEVEL_INFO);
    LogComponentEnable("DeadlineSink", LOG_PREFIX_NODE);
    LogComponentEnable("DeadlineSink", LOG_PREFIX_TIME);
    LogComponentEnable("DeadlineSink", LOG_PREFIX_FUNC);

    // LogComponentEnable("ApproxPrioQueueDisc", ns3::LOG_LEVEL_INFO);
    LogComponentEnable("ApproxPrioQueueDisc", LOG_PREFIX_NODE);
    LogComponentEnable("ApproxPrioQueueDisc", LOG_PREFIX_TIME);
    LogComponentEnable("ApproxPrioQueueDisc", LOG_PREFIX_FUNC);

    // LogComponentEnable("TcpSocketBase", ns3::LOG_LEVEL_INFO);
    // LogComponentEnable("TcpTxBuffer", ns3::LOG_LEVEL_ALL);

    // LogComponentEnable("Ipv4QueueDiscItem", ns3::LOG_LEVEL_ALL);
    // LogComponentEnable("Ipv4GlobalRouting", ns3::LOG_LEVEL_ERROR);

    // LogComponentEnable("PointToPointNetDevice", ns3::LOG_LEVEL_LOGIC);

    /************************** Sim Config **************************/
    /****************************************************************/

    /********************** Constant Parameters **********************/
    Time stopTimeSecond = Seconds(0.05);

    uint32_t nSpine = 4;
    uint32_t nLeaf = 8;
    uint32_t nServerPerLeaf = 16;

    uint32_t pktSizeBytes = 1400;

    std::string dataRateLeafSpine = "400Gbps";
    std::string dataRateServerLeaf = "100Gbps";

    DataRate leafSpineLinkRate = DataRate(dataRateLeafSpine);
    DataRate severLeafLinkRate = DataRate(dataRateServerLeaf);

    // set the simulated TCP process delay at end host
    Time processDelay = MicroSeconds(5);
    Time rttShort = NanoSeconds(240) +
                    2 * processDelay; // RTT between 2 servers connected to the same leaf switch
    Time rttLong = NanoSeconds(300) +
                   2 * processDelay; // RTT between 2 servers connected to different leaf switch

    // control when sink applications stop
    // set a larger stop time to help filtering uncompleted flows in the output file
    // Time graceTime = 10 * rttLong;
    Time stopTimeSecondWithGrace = stopTimeSecond + NanoSeconds(10);

    // set a larger congestion window to speed up the completion of short flows
    uint32_t bdp = severLeafLinkRate.GetBitRate() * rttLong.GetSeconds();
    uint32_t initialCwnd = bdp / (pktSizeBytes * 8);
    // MLOG("initialCwnd = " << initialCwnd);

    /********************** configurable parameters **********************/
    uint32_t simSeed = 1;
    // supported: ["websearch", "datamining"]
    std::string distNameFlowSize = "websearch";
    double rngExponMeanFlowInterval = 10000; // the same time unit used for the global simulation
    double rngExponMeanFlowDeadline = 10000; // the mean flow deadline in nanoseconds
    uint32_t thrFlowSizeDeadline =
        200000; // only flows with sizes lower than this threshold are deadline-constrained

    // supported: ["newreno", "cubic", "pfabric"]
    std::string l4Proto = "pfabric";
    bool enablePerFlowTag = false;

    // supported: ["pipesketch", "sppifo", "dancingq", "fifo", "priority"]
    std::string schedulingScheme = "pipesketch";
    // Dancing-Q related parameters
    uint32_t dancingqWndSize = 100;
    // PipeSketch related parameters
    uint32_t pipesketchValueBitWidth = 32;
    uint32_t pipesketchFactorA = 32;
    uint32_t pipesketchWndSize = 100;
    uint32_t pipesketchNumWnds = 5;
    double pipesketchEwmaA = 0.125;

    double sharedBufferRatio = 0.0;
    uint32_t numQueues = 8;
    uint32_t portBufferSize = 80; // in packets

    CommandLine cmd(__FILE__);
    // simulation related paramters
    cmd.AddValue("Seed", "Simulation seed", simSeed);
    cmd.AddValue("RngExponMeanFlowInterval", "Mean of the flow size RNG", rngExponMeanFlowInterval);
    cmd.AddValue("RngExponMeanFlowDeadline",
                 "Mean of the flow deadline RNG",
                 rngExponMeanFlowDeadline);
    cmd.AddValue("ThrFlowSizeDeadline",
                 "Flow-size threshold for deadline-constrained flows",
                 thrFlowSizeDeadline);
    cmd.AddValue("DistNameFlowSize", "Distribution name for flow sizes", distNameFlowSize);
    cmd.AddValue("SchedulingScheme", "Scheduling scheme used", schedulingScheme);
    cmd.AddValue("L4Proto", "Transport protocol used", l4Proto);
    cmd.AddValue("EnablePerFlowTag",
                 "Enable tagging packet priority using the flow deadline, instead of the remaining "
                 "slack time to meet the deadline.",
                 enablePerFlowTag);
    cmd.AddValue("PortBufferSize", "The total buffer size for an egress port", portBufferSize);
    cmd.AddValue("SharedBufferRatio",
                 "The ratio of the shared buffer size for ApproxPrioQueueDisc",
                 sharedBufferRatio);
    cmd.AddValue("NumQueues", "Number of queues", numQueues);
    // Dancing-Q related parameters
    cmd.AddValue("DancingQWndSize", "Dancing-Q observation window size.", dancingqWndSize);
    // PipeSketch related parameters
    cmd.AddValue("PipeSketchValueBitWidth", "PipeSketch value bit width", pipesketchValueBitWidth);
    cmd.AddValue("PipeSketchFactorA", "PipeSketch factor A", pipesketchFactorA);
    cmd.AddValue("PipeSketchWndSize", "PipeSketch window size", pipesketchWndSize);
    cmd.AddValue("PipeSketchNumWnds", "PipeSketch number of windows", pipesketchNumWnds);
    cmd.AddValue("PipeSketchEwmaA",
                 "PipeSketch EWMA alpha value for computing the avereage queue depths",
                 pipesketchEwmaA);

    cmd.Parse(argc, argv);

    /********************** Post Process **********************/
    RngSeedManager::SetSeed(simSeed);

    Time maxQueuingDelayLeaf =
        severLeafLinkRate.CalculateBytesTxTime(portBufferSize * pktSizeBytes);
    Time maxQueuingDelaySpine =
        leafSpineLinkRate.CalculateBytesTxTime(portBufferSize * pktSizeBytes);

    // the minimum RTO used for TCP
    Time minRto = rttLong + maxQueuingDelayLeaf;

    // the lower bound of the marking threshold based on DCTCP paper is BDP/7
    double dctcpMarkingThreshold = 0.1;
    double dctcpMinMarkingThreshold = bdp / (pktSizeBytes * 8) / 7;
    if ((dctcpMarkingThreshold * portBufferSize) < dctcpMinMarkingThreshold)
    {
        dctcpMarkingThreshold = dctcpMinMarkingThreshold / portBufferSize;
    }

    /********************** Global Config **********************/
    // Config::SetDefault("ns3::Ipv4GlobalRouting::RandomEcmpRouting",BooleanValue(true)); // ECMP
    // per packet
    Config::SetDefault("ns3::Ipv4GlobalRouting::RandomFlowBasedEcmpRouting",
                       BooleanValue(true)); // ECMP per flow

    Config::SetDefault("ns3::TcpSocket::SegmentSize", UintegerValue(pktSizeBytes));
    // Note that if the initialCwnd is larger than 65536 Bytes, it is truncated to 65536 Bytes.
    // Because in our setup, the data source initiaites the TCP connection. After exchanging the
    // window scaling information in the TCP connection setup phase, the data source still does not
    // know the actual receiving buffer size if it is larger than 65536 Bytes.
    Config::SetDefault("ns3::TcpSocket::InitialCwnd", UintegerValue(initialCwnd));
    // set a sufficient large buffer to cope with large InitialCwnd
    // Config::SetDefault("ns3::TcpSocket::SndBufSize", UintegerValue(10 * 1024 * 1024));
    // Config::SetDefault("ns3::TcpSocket::RcvBufSize", UintegerValue(10 * 1024 * 1024));
    Config::SetDefault("ns3::TcpSocketBase::WindowScaling", BooleanValue(true));

    // set larger values for ConnCount and DataRetries to avoid aggresive TCP drops which occurs
    // much more under scheduling schemes approximating priority queuing. Therefore, we can conduct
    // fair evaluation among all scheduling schemes
    Config::SetDefault("ns3::TcpSocket::ConnCount", UintegerValue(100000));
    Config::SetDefault("ns3::TcpSocket::DataRetries", UintegerValue(100000));

    // set to the minimal time granularity to erase impact of RTO computation
    Config::SetDefault("ns3::TcpSocketBase::ClockGranularity", TimeValue(NanoSeconds(1)));
    // disable Timestamp option in TCP. Otherwise, got weird RTT measurement
    Config::SetDefault("ns3::TcpSocketBase::Timestamp", BooleanValue(false));

    // add the TCP process delay at end host
    Config::SetDefault("ns3::TcpL4Protocol::ProcessDelay", TimeValue(processDelay));

    if (l4Proto == "newreno")
    {
        Config::SetDefault("ns3::TcpL4Protocol::SocketType", StringValue("ns3::TcpNewReno"));
        Config::SetDefault("ns3::TcpSocketBase::Sack", BooleanValue(true));
        // Config::SetDefault("ns3::TcpSocketBase::LimitedTransmit", BooleanValue(false));
        // Config::SetDefault("ns3::TcpSocketBase::ReTxThreshold", UintegerValue(100000));
        Config::SetDefault("ns3::TcpSocketBase::MinRto", TimeValue(minRto));
    }
    else if (l4Proto == "dctcp")
    {
        Config::SetDefault("ns3::TcpL4Protocol::SocketType", StringValue("ns3::TcpDctcp"));
        Config::SetDefault("ns3::TcpSocketBase::Sack", BooleanValue(true));
        Config::SetDefault("ns3::TcpSocketBase::UseEcn", EnumValue(TcpSocketState::On));
    }
    else if (l4Proto == "pfabric")
    {
        Config::SetDefault("ns3::TcpL4Protocol::SocketType", StringValue("ns3::TcpNewReno"));

        Config::SetDefault("ns3::TcpSocketBase::FixedRto", BooleanValue(true));
        Config::SetDefault("ns3::TcpSocketBase::Sack", BooleanValue(true));
        Config::SetDefault("ns3::TcpSocketBase::LimitedTransmit", BooleanValue(false));
        // set a larger number to "disable" fast retransmission
        Config::SetDefault("ns3::TcpSocketBase::ReTxThreshold", UintegerValue(100000));
        Config::SetDefault("ns3::TcpSocketBase::MinRto", TimeValue(minRto));
    }

    /************************** Init **************************/
    /**********************************************************/

    /********************** init nodes **********************/
    NodeContainer nodesSpine;
    nodesSpine.Create(nSpine);
    NodeContainer nodesLeaf;
    nodesLeaf.Create(nLeaf);
    std::vector<NodeContainer> serverNodeContainer(nLeaf);
    for (std::size_t i = 0; i < nLeaf; ++i)
    {
        serverNodeContainer.at(i).Create(nServerPerLeaf);
    }

    /********************** install links **********************/
    std::vector<NetDeviceContainer> devsSpineToLeafContainer(nSpine);
    std::vector<NetDeviceContainer> devsLeafToSpineContainer(nLeaf);
    std::vector<NetDeviceContainer> devsLeafToServerContainer(nLeaf);
    std::vector<NetDeviceContainer> devsServerToLeafContainer(nLeaf);

    // links between spine and leaf switches
    PointToPointHelper p2pLeafSpine;
    p2pLeafSpine.SetDeviceAttribute("DataRate", StringValue(dataRateLeafSpine));
    // p2pLeafSpine.SetChannelAttribute("Delay", StringValue("5ns"));

    // set the size of netdev queue to be 1. So the queuing behavior of the switch ports
    // is fullly controlled by traffic control layer
    p2pLeafSpine.SetQueue("ns3::DropTailQueue", "MaxSize", QueueSizeValue(QueueSize("1p")));

    for (std::size_t i = 0; i < nLeaf; ++i)
    {
        for (std::size_t j = 0; j < nSpine; ++j)
        {
            NodeContainer nodesTmp;
            nodesTmp.Add(nodesLeaf.Get(i));
            nodesTmp.Add(nodesSpine.Get(j));
            NetDeviceContainer link = p2pLeafSpine.Install(nodesTmp);
            devsLeafToSpineContainer.at(i).Add(link.Get(0));
            devsSpineToLeafContainer.at(j).Add(link.Get(1));
        }
    }

    // links between servers and leaf switches
    PointToPointHelper p2pLeafServer;
    p2pLeafServer.SetDeviceAttribute("DataRate", StringValue(dataRateServerLeaf));
    // p2pLeafServer.SetChannelAttribute("Delay", StringValue("100ms"));

    for (std::size_t i = 0; i < nLeaf; ++i)
    {
        for (std::size_t j = 0; j < nServerPerLeaf; ++j)
        {
            NodeContainer nodesTmp;
            nodesTmp.Add(nodesLeaf.Get(i));
            nodesTmp.Add(serverNodeContainer.at(i).Get(j));
            // get index for a node
            // if (serverNodeContainer.at(i).Get(j)->GetId() == 88)
            // {
            //     MLOG("Leaf group: " << i << " server ID: " << j);
            // }
            NetDeviceContainer link = p2pLeafServer.Install(nodesTmp);
            // set the size of netdev queue on the leaf switch to be 1. So the queuing behavior of
            // the switch ports is fullly controlled by traffic control layer. Note that the servers
            // do NOT need the queue size to be 1
            DynamicCast<PointToPointNetDevice>(link.Get(0))
                ->GetQueue()
                ->SetMaxSize(QueueSize("1p"));
            devsLeafToServerContainer.at(i).Add((link.Get(0)));
            devsServerToLeafContainer.at(i).Add(link.Get(1));
        }
    }

    /********************** install protocol stack **********************/
    InternetStackHelper stack;
    stack.Install(nodesSpine);
    stack.Install(nodesLeaf);
    for (std::size_t i = 0; i < nLeaf; ++i)
    {
        stack.Install(serverNodeContainer.at(i));
    }

    /********************** install queuedisc **********************/
    TrafficControlHelper tch;
    // output file and directory name
    fs::path outputBaseDir =
        fs::current_path() / ".." / "schemes" / schedulingScheme / "results_dcn_deadline";
    std::ostringstream outputDirName;
    std::string deadlineStr = enablePerFlowTag ? "deadline_perflow" : "deadline_perpkt";
    // FIFO with TCP NewReno or CUBIC
    if (schedulingScheme == "fifo")
    {
        tch.SetRootQueueDisc("ns3::FifoQueueDisc",
                             "MaxSize",
                             QueueSizeValue(QueueSize(QueueSizeUnit::PACKETS, portBufferSize)));

        outputDirName << distNameFlowSize << "_" << schedulingScheme << "_" << l4Proto
                      << "_deadlineexponmean_" << rngExponMeanFlowDeadline << "_flowexponmean_"
                      << rngExponMeanFlowInterval << "_seed_" << simSeed;
    }
    // FIFO with DCTCP
    else if (schedulingScheme == "dctcp")
    {
        tch.SetRootQueueDisc("ns3::SimpleEcnMarkingQueueDisc",
                             "MaxSize",
                             QueueSizeValue(QueueSize(QueueSizeUnit::PACKETS, portBufferSize)),
                             "Threshold",
                             DoubleValue(dctcpMarkingThreshold));

        outputDirName << distNameFlowSize << "_" << schedulingScheme << "_deadlineexponmean_"
                      << rngExponMeanFlowDeadline << "_flowexponmean_" << rngExponMeanFlowInterval
                      << "_seed_" << simSeed;
    }
    // PipeSketch
    else if (schedulingScheme == "pipesketch")
    {
        tch.SetRootQueueDisc("ns3::ApproxPrioPipesketchQueueDisc",
                             "NumQueues",
                             UintegerValue(numQueues),
                             "BesteffortQueue",
                             BooleanValue(true),
                             "MaxSize",
                             QueueSizeValue(QueueSize(QueueSizeUnit::PACKETS, portBufferSize)),
                             "ValueBitWidth",
                             UintegerValue(pipesketchValueBitWidth),
                             "FactorA",
                             UintegerValue(pipesketchFactorA),
                             "WndSize",
                             UintegerValue(pipesketchWndSize),
                             "NumWnds",
                             UintegerValue(pipesketchNumWnds),
                             "EwmaAlpha",
                             DoubleValue(pipesketchEwmaA),
                             "SharedBufferRatio",
                             DoubleValue(sharedBufferRatio));
        outputDirName << distNameFlowSize << "_" << schedulingScheme << "_valuebitwidth_"
                      << pipesketchValueBitWidth << "_factora_" << pipesketchFactorA << "_wndsize_"
                      << pipesketchWndSize << "_numwnds_" << pipesketchNumWnds << "_" << deadlineStr
                      << "_numq_" << numQueues << "_sharedbufferratio_" << sharedBufferRatio
                      << "_deadlineexponmean_" << rngExponMeanFlowDeadline << "_flowexponmean_"
                      << rngExponMeanFlowInterval << "_seed_" << simSeed;
    }
    // SP-PIFO
    else if (schedulingScheme == "sppifo")
    {
        tch.SetRootQueueDisc("ns3::ApproxPrioSppifoQueueDisc",
                             "NumQueues",
                             UintegerValue(numQueues),
                             "BesteffortQueue",
                             BooleanValue(true),
                             "MaxSize",
                             QueueSizeValue(QueueSize(QueueSizeUnit::PACKETS, portBufferSize)),
                             "SharedBufferRatio",
                             DoubleValue(sharedBufferRatio));

        outputDirName << distNameFlowSize << "_" << schedulingScheme << "_" << deadlineStr
                      << "_numq_" << numQueues << "_sharedbufferratio_" << sharedBufferRatio
                      << "_deadlineexponmean_" << rngExponMeanFlowDeadline << "_flowexponmean_"
                      << rngExponMeanFlowInterval << "_seed_" << simSeed;
    }
    // Dancing-Q
    else if (schedulingScheme == "dancingq")
    {
        tch.SetRootQueueDisc("ns3::ApproxPrioDancingqQueueDisc",
                             "NumQueues",
                             UintegerValue(numQueues),
                             "BesteffortQueue",
                             BooleanValue(true),
                             "MaxSize",
                             QueueSizeValue(QueueSize(QueueSizeUnit::PACKETS, portBufferSize)),
                             "WindowSize",
                             UintegerValue(dancingqWndSize),
                             "SharedBufferRatio",
                             DoubleValue(sharedBufferRatio));

        outputDirName << distNameFlowSize << "_" << schedulingScheme << "_wndsize_"
                      << dancingqWndSize << "_" << deadlineStr << "_numq_" << numQueues
                      << "_sharedbufferratio_" << sharedBufferRatio << "_deadlineexponmean_"
                      << rngExponMeanFlowDeadline << "_flowexponmean_" << rngExponMeanFlowInterval
                      << "_seed_" << simSeed;
    }
    // Queue strcuture: A sorted priority queue
    else if (schedulingScheme == "priority")
    {
        tch.SetRootQueueDisc("ns3::SortedQueueDisc",
                             "MaxSize",
                             QueueSizeValue(QueueSize(QueueSizeUnit::PACKETS, portBufferSize)));

        outputDirName << distNameFlowSize << "_" << schedulingScheme << "_" << deadlineStr
                      << "_deadlineexponmean_" << rngExponMeanFlowDeadline << "_flowexponmean_"
                      << rngExponMeanFlowInterval << "_seed_" << simSeed;
    }
    else
    {
        NS_ABORT_MSG("The given schedulingScheme is invalid.");
    }

    std::vector<QueueDiscContainer> queueDiscsSpineContainer(nSpine);
    std::vector<QueueDiscContainer> queueDiscsLeafToSpineContainer(nLeaf);
    std::vector<QueueDiscContainer> queueDiscsLeafToServerContainer(nLeaf);

    for (std::size_t i = 0; i < nSpine; ++i)
    {
        queueDiscsSpineContainer.at(i) = tch.Install(devsSpineToLeafContainer.at(i));
    }
    for (std::size_t i = 0; i < nLeaf; ++i)
    {
        queueDiscsLeafToSpineContainer.at(i) = tch.Install(devsLeafToSpineContainer.at(i));
        queueDiscsLeafToServerContainer.at(i) = tch.Install(devsLeafToServerContainer.at(i));
    }

    /********************** install IP addresses **********************/
    Ipv4AddressHelper ipv4;

    std::vector<Ipv4InterfaceContainer> ipv4SpineContainer(nSpine);
    std::vector<Ipv4InterfaceContainer> ipv4LeafToSpineContainer(nLeaf);
    std::vector<Ipv4InterfaceContainer> ipv4LeafToServerContainer(nLeaf);
    std::vector<Ipv4InterfaceContainer> ipv4ServerContainer(nLeaf);

    // IP addresses for interfaces between spine and leaf switches
    // spine switches: 10.<spine ID>.<leaf ID>.1/30
    // leaf switches: 10.<spine ID>.<leaf ID>.2/30
    // Note: ID starts from 1
    for (std::size_t i = 0; i < nSpine; ++i)
    {
        for (std::size_t j = 0; j < nLeaf; ++j)
        {
            std::ostringstream subnetStr;
            subnetStr << "10." << i + 1 << "." << j + 1 << ".0";
            ipv4.SetBase(subnetStr.str().c_str(), "255.255.255.252");
            ipv4SpineContainer.at(i).Add(ipv4.Assign(devsSpineToLeafContainer.at(i).Get(j)));
            ipv4LeafToSpineContainer.at(j).Add(ipv4.Assign(devsLeafToSpineContainer.at(j).Get(i)));
        }
    }
    // IP addresses for interfaces between servers and leaf switches
    // leaf switches: 10.<leaf ID + num_spine>.<server ID>.1/30
    // servers: 10.<leaf ID + num_spine>.<server ID>.2/30
    for (std::size_t i = 0; i < nLeaf; ++i)
    {
        for (std::size_t j = 0; j < nServerPerLeaf; ++j)
        {
            std::ostringstream subnetStr;
            subnetStr << "10." << i + nSpine + 1 << "." << j + 1 << ".0";
            ipv4.SetBase(subnetStr.str().c_str(), "255.255.255.252");
            ipv4LeafToServerContainer.at(i).Add(
                ipv4.Assign(devsLeafToServerContainer.at(i).Get(j)));
            ipv4ServerContainer.at(i).Add(ipv4.Assign(devsServerToLeafContainer.at(i).Get(j)));
        }
    }
    // show all connections
    // printIpAddrList(ipv4SpineContainer,
    //                 ipv4LeafToSpineContainer,
    //                 ipv4LeafToServerContainer,
    //                 ipv4ServerContainer);

    /********************** populate routing tables **********************/
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // store all routing tables in a file
    // Ipv4GlobalRoutingHelper ipRoutingHelper;
    // Ptr<OutputStreamWrapper> routingStream =
    //     Create<OutputStreamWrapper>("routing_tables.log", std::ios::out);
    // Ipv4GlobalRoutingHelper::PrintRoutingTableAllAt(Seconds(4), routingStream);

    /************************** Monitor **************************/
    /*************************************************************/
    Time globalMonitorInterval = Seconds(0.001);

    /********************** Flow Monitor **********************/
    // FlowMonitorHelper flowMonHelper;
    // Ptr<FlowMonitor> flowMon = flowMonHelper.InstallAll();

    /********************** Link Utilization Monitor **********************/
    fs::path linkUtilOutputDir = outputBaseDir / outputDirName.str() / "link_util";
    LinkUtilTracer linkUtilTracer(devsSpineToLeafContainer,
                                  devsLeafToSpineContainer,
                                  devsLeafToServerContainer,
                                  devsServerToLeafContainer,
                                  severLeafLinkRate,
                                  leafSpineLinkRate,
                                  linkUtilOutputDir,
                                  globalMonitorInterval);
    linkUtilTracer.Run();

    // linkUtilTracer.TraceDropAllPortsLeafSwitches(linkUtilTraceInterval);
    // linkUtilTracer.TraceDropAllPortsSpineSwitches(linkUtilTraceInterval);

    // linkUtilTracer.TraceRateLeafToSpineAll(globalMonitorInterval);
    // linkUtilTracer.TraceRateServerToLeafAll(linkUtilTraceInterval);

    /********************** Queue Bounds Monitor **********************/
    // std::ostringstream queueBoundsOutputDirOss;
    // queueBoundsOutputDirOss << outputDirName.str() << "_Queue_Bounds";
    // fs::path queueBoundsOutputDir = outputParentDir / queueBoundsOutputDirOss.str();

    // QueueBoundsTracer queueBoundsTracer(queueDiscsSpineContainer,
    //                                     queueDiscsLeafToSpineContainer,
    //                                     queueDiscsLeafToServerContainer,
    //                                     queueBoundsOutputDir,
    //                                     numQueues);
    // queueBoundsTracer.Run(globalMonitorInterval);

    /********************** TCP Retransmission Monitor **********************/
    // std::ostringstream tcpRetransmissionOutputFileName;
    // tcpRetransmissionOutputFileName << outputDirName.str() <<
    // "_TCP_Retransmission.csv"; TcpRetransmissionTracer
    // tcpRetransmissionTracer(outputParentDir,
    //                                                 tcpRetransmissionOutputFileName.str());
    // tcpRetransmissionTracer.Run(globalMonitorInterval);

    /********************** ApproxPrioQueueDisc Queue Bounds Monitor **********************/
    // if (schedulingScheme == "DancingQ")
    // {
    //     uint32_t queueBoundsTraceLeafId = 1;
    //     uint32_t queueBoundsTraceSpineOrServerId = 5;
    //     Ptr<BucketQueueDisc> bucketQueueDisc =
    //         DynamicCast<BucketQueueDisc>(queueDiscsLeafToServerContainer.at(queueBoundsTraceLeafId)
    //                                          .Get(queueBoundsTraceSpineOrServerId));
    //     bucketQueueDisc->SetAttribute("EnablePrintQueueBounds", BooleanValue(true));
    // }

    /********************** PCAP Monitor **********************/
    // uint32_t pcapLeafId = 1;
    // uint32_t pcapServerId = 5;
    // Ptr<NetDevice> pcapNetDev = devsServerToLeafContainer.at(pcapLeafId).Get(pcapServerId);
    // p2pLeafServer.EnablePcap("sink_app", pcapNetDev);
    // MLOG(ipv4ServerContainer.at(pcapLeafId).GetAddress(pcapServerId));

    /********************** Simulation Progress Monitor **********************/
    // std::function<void()> traceSimProgress = [&traceSimProgress, schedulingScheme,
    // stopTimeSecond] {
    //     MLOG(schedulingScheme << " simulation ran " << Simulator::Now() << ", "
    //                           << stopTimeSecond - Simulator::Now() << " left");
    //     if (!Simulator::IsFinished())
    //     {
    //         Simulator::Schedule(Seconds(stopTimeSecond.GetSeconds() / 10), traceSimProgress);
    //     }
    // };
    // Simulator::Schedule(Seconds(0), traceSimProgress);

    /************************** Apps **************************/
    /**********************************************************/
    fs::path cdfCsvPath =
        fs::current_path() / "scratch/dcn-deadline" / ("cdf_" + distNameFlowSize + ".csv");
    fs::path flowOutputDir = outputBaseDir / outputDirName.str() / "fct";
    uint16_t l4PortNum = 9;
    // Compute the thrFlowSizeInit for CrazyFlowDeadline
    uint32_t thrFlowSizeInit = (65536 / pktSizeBytes) * pktSizeBytes;

    CrazyFlowDeadline flowGen(serverNodeContainer,
                              ipv4ServerContainer,
                              l4PortNum,
                              enablePerFlowTag,
                              rngExponMeanFlowInterval,
                              rngExponMeanFlowDeadline,
                              thrFlowSizeDeadline,
                              thrFlowSizeInit,
                              processDelay,
                              severLeafLinkRate,
                              leafSpineLinkRate,
                              stopTimeSecond,
                              stopTimeSecondWithGrace);

    flowGen.Run(cdfCsvPath, flowOutputDir, globalMonitorInterval);

    // test a single flow
    // uint32_t usedSourceGroupId = 1;
    // uint32_t usedSourceId = 0;
    // uint32_t usedSinkGroupId = 1;
    // uint32_t usedSinkId = 5;
    // Ptr<Node> usedSourceNode = serverNodeContainer.at(usedSourceGroupId).Get(usedSourceId);
    // Ipv4Address usedSourceIpv4Addr =
    //     ipv4ServerContainer.at(usedSourceGroupId).GetAddress(usedSourceId);
    // Ipv4Address usedSinkIpv4Addr =
    // ipv4ServerContainer.at(usedSinkGroupId).GetAddress(usedSinkId);
    // flowGen.StartSinks(flowOutputDir);
    // flowGen.StartOneFlow(usedSourceNode, usedSourceIpv4Addr, usedSinkIpv4Addr, 65536, 10000000);

    // check the used TCP version
    // uint32_t usedSourceGroupId = 1;
    // uint32_t usedSourceId = 0;
    // Ptr<Node> usedSourceNode =
    // serverNodeContainer.at(usedSourceGroupId).Get(usedSourceId); Ptr<TcpL4Protocol>
    // tcpProto = usedSourceNode->GetObject<TcpL4Protocol>(); TypeIdValue socketId;
    // tcpProto->GetAttribute("SocketType", socketId);
    // std::cout << socketId.Get().GetName() << std::endl;

    /************************** Sim **************************/
    /*********************************************************/
    Simulator::Stop(stopTimeSecondWithGrace + NanoSeconds(1));
    Simulator::Run();
    Simulator::Destroy();
    // flowMon->SerializeToXmlFile("flow_mon.xml", false, false);
    return 0;
}
