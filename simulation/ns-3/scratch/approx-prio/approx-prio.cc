/**
 * Author: Chengbo Zhou
 * Data: 2026.06.07
 */

/**
 * This script is used to run the microbenchmarks for different scheduling schemes
 * that approximate priority queuing under a given rank distribution.
 */

#include "approx-prio-utilities.h"

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/internet-module.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/traffic-control-module.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <iostream>
#include <string>

#define MLOG(msg) std::cout << msg << std::endl

using namespace ns3;
/************************** Global Variables **************************/
namespace fs = std::filesystem;

// Name of the project
std::string projectName = "ApproxPrio";
NS_LOG_COMPONENT_DEFINE(projectName);

int
main(int argc, char* argv[])
{
    LogComponentEnable(projectName, ns3::LOG_LEVEL_LOGIC);
    // LogComponentEnable("ApproxPrioQueueDisc", ns3::LOG_LEVEL_INFO);
    // LogComponentEnable("ApproxPrioSppifoQueueDisc", ns3::LOG_LEVEL_INFO);
    // LogComponentEnable("RandomPriorityApplication", ns3::LOG_LEVEL_ERROR);
    // LogComponentEnable("RandomPrioritySink", ns3::LOG_LEVEL_ALL);
    // LogComponentEnable("RandomPriorityRandomDistributionSource", ns3::LOG_LEVEL_INFO);
    // LogComponentEnable("PointToPointNetDevice", ns3::LOG_LEVEL_INFO);
    // LogComponentEnable("RandomVariableStream", ns3::LOG_LEVEL_INFO);
    Time::SetResolution(Time::NS);

    /************************** Config Parser **************************/
    /*******************************************************************/
    std::string approxAlgo = ""; // Algorithm used for approximating priority queuing

    // simulation related paramters
    double simSeconds = 1;
    uint32_t simSeed = 1; // 1 is the initial seed for ns3
    uint16_t traceEnabled = 0;
    uint32_t pktSize = 1000;          // packet size in bytes
    std::string dataRate = "100Gbps"; // sending rate
    double txUtil = 0.8;              // Link utilization for packet sending
    uint32_t numQueues = 16;

    // packet priority distribution related paramters
    std::string priorityDistName = "normal"; // distribution used for packet priority generation
    double minPriority = 1;                  // min. priority
    double maxPriority = 1000.0;             // max. priority
    int64_t rngPriorityStreamNum = 10;       // stream number of rng for packet priority
    double prioRngSwitchProb = 0.001; // probability for changing the priority distribution for each
                                      // packet by calling RandomPriorityRandomDistributionSource:
    uint32_t prioRngSwitchStep = 100000; // step for switching priority RNG (in number of packets)
                                         // by calling RandomPriorityApplicationMultiPrio

    // queue bound update related paramters
    std::string staticQueueBounds = "";

    // Dancing-Q related parameters
    uint32_t dancingqWndSize = 10;

    // PipeSketch related parameters
    uint32_t pipesketchValueBitWidth = 32;
    uint32_t pipesketchFactorA = 32;
    uint32_t pipesketchWndSize = 100;
    uint32_t pipesketchNumWnds = 5;
    double pipesketchEwmaA = 0.125;

    CommandLine cmd(__FILE__);
    cmd.AddValue("ApproxAlgo", "Algorithm used for approximating priority queuing", approxAlgo);
    // simulation related paramters
    cmd.AddValue("SimSeconds", "Simulation duration in seconds", simSeconds);
    cmd.AddValue("TraceEnabled", "Enable tracing", traceEnabled);
    cmd.AddValue("Seed", "Seed for RNG", simSeed);
    cmd.AddValue("DataRate", "Sending rate", dataRate);
    cmd.AddValue("TxUtil", "Link utilization for packet sending", txUtil);
    cmd.AddValue("PktSize", "Packet size", pktSize);
    cmd.AddValue("NumQueues", "Number of queues", numQueues);
    // packet priority distribution related paramters
    cmd.AddValue("PriorityDistName", "Distribution for the priority generation", priorityDistName);
    cmd.AddValue("MinPriority", "Minimum priority", minPriority);
    cmd.AddValue("MaxPriority", "Maximum priority", maxPriority);
    cmd.AddValue("StreamNumPktPrio",
                 "Stream number of rng for packet priority",
                 rngPriorityStreamNum);
    cmd.AddValue("PrioRngSwitchProb",
                 "Under random distribution, the probability for changing the priority "
                 "distribution for each packet",
                 prioRngSwitchProb);
    // queue bound update related paramters
    cmd.AddValue("StaticQueueBounds",
                 "The optimal queue bounds string. Each bound is sperated by '|' and starts with "
                 "the highest-priority queue bound, so the queue with index 0.",
                 staticQueueBounds);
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

    // check the input values
    NS_ABORT_MSG_IF((txUtil < 0 || txUtil > 1),
                    projectName + ": The given txUtil is invalid. It should be within (0, 1)");
    NS_ABORT_MSG_IF(minPriority < 0, projectName + ": The given minimal priority is negative.");
    NS_ABORT_MSG_IF(maxPriority < minPriority,
                    projectName + ": The given maximal priority is less than minimal priority.");

    /************************** Config Post-process **************************/
    /*************************************************************************/
    // set seed
    RngSeedManager::SetSeed(simSeed);

    // map the given prirotiy distribution name to the input priority distribution string
    std::ostringstream ossPriorityDist; // used to create the RandomVariable for sender application
    std::ostringstream
        ossPriorityDistOutFile; // construct the string or prioritz distribution for output file
    if (priorityDistName == "uniform")
    {
        ossPriorityDist << "ns3::UniformRandomVariable[Min=" << minPriority
                        << "|Max=" << maxPriority << "|Stream=" << rngPriorityStreamNum << "]";
        ossPriorityDistOutFile << "uniform";
    }
    else if (priorityDistName == "normal")
    {
        double normalDistMean = (maxPriority - minPriority + 1) / 2;
        double normalDistVariance = normalDistMean * normalDistMean / 80;
        double normalBound = std::max(std::abs(maxPriority - normalDistMean),
                                      std::abs(normalDistMean - minPriority));
        ossPriorityDist << "ns3::NormalRandomVariable[Mean=" << normalDistMean
                        << "|Variance=" << normalDistVariance << "|Bound=" << normalBound
                        << "|Stream=" << rngPriorityStreamNum << "]";
        ossPriorityDistOutFile << "normal_mean_" << normalDistMean << "_var_" << normalDistVariance;
    }
    else if (priorityDistName == "expon")
    {
        double exponDistMean = 100;
        ossPriorityDist << "ns3::ExponentialRandomVariable[Mean=" << exponDistMean
                        << "|Bound=" << maxPriority << "|Stream=" << rngPriorityStreamNum << "]";
        ossPriorityDistOutFile << "expon_mean_" << exponDistMean;
    }
    else if (priorityDistName == "random")
    {
        ossPriorityDistOutFile << "random_" << "priodistswitchprob_" << prioRngSwitchProb;
    }
    else if (priorityDistName == "increasinguniform")
    {
        ossPriorityDistOutFile << "multiprio_" << "priodistswitchstep" << prioRngSwitchStep;
    }
    else
    {
        NS_ABORT_MSG("The given packet priority distribution" << priorityDistName << "is invalid");
    }

    // print config before starting simulation
    std::ostringstream simConfigOss;
    simConfigOss << "ApproxAlgo: " << approxAlgo << std::endl
                 << "SimSeconds: " << simSeconds << std::endl
                 << "Seed: " << simSeed << std::endl
                 << "TraceEnabled: " << traceEnabled << std::endl
                 << "DataRate: " << dataRate << std::endl
                 << "TxUtil: " << txUtil << std::endl
                 << "PktSize: " << pktSize << std::endl
                 << "NumQueues: " << numQueues << std::endl
                 << "PriorityDistName: " << priorityDistName << std::endl
                 << "MinPriority: " << minPriority << std::endl
                 << "MaxPriority: " << maxPriority << std::endl;

    NS_LOG_INFO(simConfigOss.str());

    /************************** Init **************************/
    /**********************************************************/
    // create a sender node (index 0) and a receiver node (index 1).
    NodeContainer nodes;
    nodes.Create(2);

    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue(dataRate));
    p2p.SetChannelAttribute("Delay", StringValue("5ns"));

    // set the size of netdev queue to be 1. So the queuing behavior of the node is fullly
    // controlled by traffic control layer
    p2p.SetQueue("ns3::DropTailQueue", "MaxSize", QueueSizeValue(QueueSize("1p")));
    NetDeviceContainer netDevs = p2p.Install(nodes);

    // p2p.EnablePcapAll(approxAlgo);

    InternetStackHelper stack;
    stack.Install(nodes);

    // traffic controll should be added before calling Ipv4AddressHelper.Assign, which installs
    // a default traffic controll configuration if it does not exist
    TrafficControlHelper tch;
    std::string bufferSize = "5000p"; // size of the buffer for the egress port is 5000 packets
    std::ostringstream ossApproxAlgoStr;
    if (approxAlgo == "priority")
    {
        tch.SetRootQueueDisc("ns3::SortedQueueDisc",
                             "MaxSize",
                             QueueSizeValue(QueueSize(bufferSize)));
        ossApproxAlgoStr << "priority";
    }
    else if (approxAlgo == "fifo")
    {
        // use the ApproxPrioStaticQueueDisc, but with only one queue and set its bound to 0
        tch.SetRootQueueDisc("ns3::ApproxPrioStaticQueueDisc",
                             "NumQueues",
                             UintegerValue(1),
                             "MaxSize",
                             QueueSizeValue(QueueSize(bufferSize)),
                             "CollectInversions",
                             BooleanValue(true),
                             "QueueBounds",
                             StringValue("0"));
        ossApproxAlgoStr << "fifo";
    }
    else if (approxAlgo == "static")
    {
        tch.SetRootQueueDisc("ns3::ApproxPrioStaticQueueDisc",
                             "NumQueues",
                             UintegerValue(numQueues),
                             "MaxSize",
                             QueueSizeValue(QueueSize(bufferSize)),
                             "CollectInversions",
                             BooleanValue(true),
                             "QueueBounds",
                             StringValue(staticQueueBounds));
        ossApproxAlgoStr << "static";
    }
    else if (approxAlgo == "optimal")
    {
        tch.SetRootQueueDisc("ns3::ApproxPrioStaticQueueDisc",
                             "NumQueues",
                             UintegerValue(numQueues),
                             "MaxSize",
                             QueueSizeValue(QueueSize(bufferSize)),
                             "CollectInversions",
                             BooleanValue(true),
                             "QueueBounds",
                             StringValue(staticQueueBounds));
        ossApproxAlgoStr << "optimal";
    }
    else if (approxAlgo == "sppifo")
    {
        tch.SetRootQueueDisc("ns3::ApproxPrioSppifoQueueDisc",
                             "NumQueues",
                             UintegerValue(numQueues),
                             "MaxSize",
                             QueueSizeValue(QueueSize(bufferSize)),
                             "CollectInversions",
                             BooleanValue(true));
        ossApproxAlgoStr << "sppifo";
    }
    else if (approxAlgo == "dancingq")
    {
        tch.SetRootQueueDisc("ns3::ApproxPrioDancingqQueueDisc",
                             "NumQueues",
                             UintegerValue(numQueues),
                             "MaxSize",
                             QueueSizeValue(QueueSize(bufferSize)),
                             "CollectInversions",
                             BooleanValue(true),
                             "WindowSize",
                             UintegerValue(dancingqWndSize));
        ossApproxAlgoStr << "dancingq_wndsize_" << dancingqWndSize;
    }
    else if (approxAlgo == "pipesketch")
    {
        tch.SetRootQueueDisc("ns3::ApproxPrioPipesketchQueueDisc",
                             "NumQueues",
                             UintegerValue(numQueues),
                             "MaxSize",
                             QueueSizeValue(QueueSize(bufferSize)),
                             "CollectInversions",
                             BooleanValue(true),
                             "ValueBitWidth",
                             UintegerValue(pipesketchValueBitWidth),
                             "FactorA",
                             UintegerValue(pipesketchFactorA),
                             "WndSize",
                             UintegerValue(pipesketchWndSize),
                             "NumWnds",
                             UintegerValue(pipesketchNumWnds),
                             "EwmaAlpha",
                             DoubleValue(pipesketchEwmaA));
        ossApproxAlgoStr << "pipesketch_valuebitwidth_" << pipesketchValueBitWidth << "_factora_"
                         << pipesketchFactorA << "_wndsize_" << pipesketchWndSize << "_numwnds_"
                         << pipesketchNumWnds;
    }
    else
    {
        NS_ABORT_MSG("The given ApproxAlgo "
                     << approxAlgo
                     << " is invalid. The supported algorithms are {priority, static, sppifo, "
                        "dancingq, pipesketch}.");
    }

    tch.Install(netDevs.Get(0)); // intall QueueDisc in the sender egress nic

    // setup IPv4 addresses and routing table
    Ipv4AddressHelper ipv4;
    ipv4.SetBase("10.0.1.0", "255.255.255.0");
    Ipv4InterfaceContainer ipv4Ifs = ipv4.Assign(netDevs);
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    /************************** Sink App **************************/
    /**************************************************************/
    double sinkStartTime = 1;
    double sourceStartTime = sinkStartTime + 1;
    double sourceEndTime = sourceStartTime + simSeconds;
    double sinkEndTime = sourceEndTime + 1;

    std::string socketType = "ns3::UdpSocketFactory";
    uint16_t portApp = 6666;
    // setup the output file path
    fs::path outputDir = fs::current_path() / ".." / "schemes" / approxAlgo / "results_microbenchmark";
    std::ostringstream ossOutputFileName;
    ossOutputFileName << ossApproxAlgoStr.str() << "_datarate_" << dataRate << "_pktsize_"
                      << pktSize << "_txutil_" << txUtil << "_numq_" << numQueues << "_"
                      << ossPriorityDistOutFile.str() << "_" << minPriority << "_" << maxPriority
                      << "_seed_" << simSeed << ".csv";

    std::string outputFileName = ossOutputFileName.str();
    // setup sink with cutomized RandomPrioritySinkHelper
    RandomPrioritySinkHelper pktSinkHelper(socketType,
                                           InetSocketAddress(ipv4Ifs.GetAddress(1), portApp),
                                           outputDir,
                                           outputFileName);

    ApplicationContainer sinkApps = pktSinkHelper.Install(nodes.Get(1));
    sinkApps.Start(Seconds(sinkStartTime));
    sinkApps.Stop(Seconds(sinkEndTime));

    /************************** Source App **************************/
    /****************************************************************/
    // set Inter-send time distribution
    double istMean = DataRate(dataRate).CalculateBytesTxTime(pktSize).GetNanoSeconds() / txUtil;
    // the cumulative probability of exponential distribution to genErate Inter-send Time
    double maxProb = std::nextafter(1.0, 0.0);            // get the closest double value to 1
    double bound = GetExponentialBound(istMean, maxProb); // the bound for the Inter-send Time
    int64_t istStreamNum = 100;                           // do NOT change it!!!!
    std::ostringstream oss;
    oss << "ns3::ExponentialRandomVariable[Mean=" << istMean << "|Bound=" << bound
        << "|Stream=" << istStreamNum << "]";
    // oss << "ns3::ConstantRandomVariable[Constant=" << istMean << "]";
    const std::string IstDist = oss.str();
    oss.str("");
    oss.clear();

    // setup priority generation distribution
    ApplicationContainer sourceApps;
    if (priorityDistName == "random")
    {
        RandomPriorityRandomDistributionSourceHelper rndPrioAppHelper =
            RandomPriorityRandomDistributionSourceHelper(
                socketType,
                InetSocketAddress(ipv4Ifs.GetAddress(1), portApp));

        rndPrioAppHelper.SetAppConfig(dataRate,
                                      minPriority,
                                      maxPriority,
                                      pktSize,
                                      IstDist,
                                      prioRngSwitchProb,
                                      rngPriorityStreamNum);
        sourceApps = rndPrioAppHelper.Install(nodes.Get(0));
    }
    else
    {
        RandomPriorityApplicationHelper rndPrioAppHelper =
            RandomPriorityApplicationHelper(socketType,
                                            InetSocketAddress(ipv4Ifs.GetAddress(1), portApp));

        rndPrioAppHelper.SetRndPrioAppConfig(dataRate,
                                             ossPriorityDist.str(),
                                             IstDist,
                                             minPriority,
                                             maxPriority,
                                             pktSize);
        sourceApps = rndPrioAppHelper.Install(nodes.Get(0));
    }
    sourceApps.Start(Seconds(sourceStartTime));
    sourceApps.Stop(Seconds(sourceEndTime));

    /************************** Tracing **************************/
    /*************************************************************/
    // sender components
    Ptr<Node> t_senderNode = nodes.Get(0);
    Ptr<NetDevice> t_senderDev = t_senderNode->GetDevice(0);
    Ptr<ApproxPrioQueueDisc> t_senderQueueDisc = DynamicCast<ApproxPrioQueueDisc>(
        t_senderNode->GetObject<TrafficControlLayer>()->GetRootQueueDiscOnDevice(t_senderDev));

    // receiver components
    Ptr<Node> receiverNode = nodes.Get(1);

    /************************** Tracing Sender PHY sending rate **************************/
    // call callback function to update phyTxPktCount upon a packet is fully sent by sender PHY
    // Please do not put this tracing inside if (traceEnabled){}

    // uint64_t phyTxPktCount = 0;
    // double traceIntervalSeconds = simSeconds / 10;
    // std::function<void()> tracePhyTxRate;
    // if (DynamicCast<PointToPointNetDevice>(t_senderDev)
    //         ->TraceConnectWithoutContext(
    //             "PhyTxEnd",
    //             MakeBoundCallback(&PointToPointNetDevicePhyTxEndCallbackPktCount,
    //                               std::ref(phyTxPktCount))))
    // {
    //     NS_LOG_LOGIC(projectName + ": Tracing PHY TX rate succeeded");

    //     // compute rate by scheduling periodic events
    //     tracePhyTxRate = [&tracePhyTxRate, pktSize, &phyTxPktCount, traceIntervalSeconds]() {
    //         static uint64_t lastPhyTxPktCount = 0;
    //         double rate =
    //             ((phyTxPktCount - lastPhyTxPktCount) * pktSize * 8) / traceIntervalSeconds;
    //         NS_LOG_INFO(projectName + ": PHY sending rate = " << rate << "bps");
    //         lastPhyTxPktCount = phyTxPktCount;
    //         if (!Simulator::IsFinished())
    //         {
    //             Simulator::Schedule(Seconds(traceIntervalSeconds), tracePhyTxRate);
    //         }
    //     };
    //     Simulator::Schedule(Seconds(traceIntervalSeconds), tracePhyTxRate);
    // }
    // else
    // {
    //     NS_LOG_LOGIC(projectName + ": Tracing PHY TX rate failed");
    // }

    if (traceEnabled)
    {
        /************************** Tracing Sender TX QueueDisc **************************/
        // bool senderTraced1 = t_senderQueueDisc->TraceConnectWithoutContext(
        //     "PacketsInQueue",
        //     MakeCallback(&QueueDiscPacketsInQueueCallback));

        // if (senderTraced1)
        // {
        //     NS_LOG_LOGIC("Dacing-q: Tracing sender TX queue succeeded");
        // }
        // else
        // {
        //     NS_LOG_LOGIC("Dacing-q: Tracing sender TX queue failed");
        // }

        /************************** Tracing Sender netdev **************************/
        // bool senderMacTxTraced =
        //     DynamicCast<PointToPointNetDevice>(t_senderDev)
        //         ->TraceConnectWithoutContext("MacTx",
        //                                      MakeCallback(&PointToPointNetDeviceMacTxCallback));

        // bool senderPhyTxEndTraced =
        //     DynamicCast<PointToPointNetDevice>(t_senderDev)
        //         ->TraceConnectWithoutContext("PhyTxEnd",
        //                                      MakeCallback(&PointToPointNetDevicePhyTxEndCallback));

        // if (senderMacTxTraced && senderPhyTxEndTraced)
        // {
        //     NS_LOG_LOGIC("Dacing-q: Tracing sender MAC and PHY succeeded");
        // }
        // else
        // {
        //     NS_LOG_LOGIC("Dacing-q: Tracing sender MAC and PHY failed");
        // }

        /************************** Tracing Sender TX Queue in netdev
         * **************************/
        // Ptr<Queue<Packet>> txQueue =
        // DynamicCast<PointToPointNetDevice>(t_senderDev)->GetQueue();
        // txQueue->TraceConnectWithoutContext("PacketsInQueue",
        //                                     MakeCallback(&QueuePacketsInQueueCallback));
    }

    /************************** Run Sim **************************/
    /*************************************************************/
    Simulator::Run();
    Simulator::Destroy();
    return 0;
}