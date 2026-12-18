/**
 * Author: Chengbo Zhou
 * Data: 2026.07.07
 */

#include "link-util-tracer.h"

#include "ns3/callback.h"
#include "ns3/net-device.h"
#include "ns3/nstime.h"
#include "ns3/point-to-point-net-device.h"
#include "ns3/ptr.h"
#include "ns3/simulator.h"

#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

LinkUtilTracer::LinkUtilTracer(const std::vector<NetDeviceContainer>& devsSpineToLeafContainer,
                               const std::vector<NetDeviceContainer>& devsLeafToSpineContainer,
                               const std::vector<NetDeviceContainer>& devsLeafToServerContainer,
                               const std::vector<NetDeviceContainer>& devsServerToLeafContainer,
                               const DataRate linkRateServerLeaf,
                               const DataRate linkRateLeafSpine,
                               const fs::path outputDir,
                               const Time writeTimeInterval)
    : m_devsSpineToLeafContainer(devsSpineToLeafContainer),
      m_devsLeafToSpineContainer(devsLeafToSpineContainer),
      m_devsLeafToServerContainer(devsLeafToServerContainer),
      m_devsServerToLeafContainer(devsServerToLeafContainer),
      m_linkRateServerLeaf(linkRateServerLeaf),
      m_linkRateLeafSpine(linkRateLeafSpine),
      m_outputDir(outputDir),
      m_writeTimeInterval(writeTimeInterval)

{
    m_nSpine = m_devsSpineToLeafContainer.size();
    m_nLeaf = devsLeafToSpineContainer.size();
    m_nServerPerLeaf = devsServerToLeafContainer.at(0).GetN();
    m_nServer = m_nLeaf * m_nServerPerLeaf;

    // intialize the vectors for DevInfo
    m_devInfoSpineToLeaf.resize(m_nSpine, std::vector<DevInfo>(m_nLeaf));
    m_devInfoLeafToSpine.resize(m_nLeaf, std::vector<DevInfo>(m_nSpine));
    m_devInfoLeafToServer.resize(m_nLeaf, std::vector<DevInfo>(m_nServerPerLeaf));
    m_devInfoServerToLeaf.resize(m_nLeaf, std::vector<DevInfo>(m_nServerPerLeaf));

    // initialize output file paths
    if (!fs::exists(m_outputDir))
    {
        fs::create_directories(m_outputDir);
    }
    // set the default file name is "output.csv"
    m_spineLeafFilePaths.resize(m_nSpine, std::vector<fs::path>(m_nLeaf, "output.csv"));
    m_leafServerFilePaths.resize(m_nLeaf, std::vector<fs::path>(m_nServerPerLeaf, "output.csv"));
}

void
LinkUtilTracer::Run()
{
    if (HookTracingAll())
    {
        CreateOutputFileAll();
        ScheduleNextWrite();
    }
}

void
LinkUtilTracer::CreateOutputFileAll()
{
    // create output file between spine to leaf
    for (std::size_t i = 0; i < m_nSpine; ++i)
    {
        for (std::size_t j = 0; j < m_nLeaf; ++j)
        {
            std::ostringstream fileNameOss;
            fileNameOss << "link_util_spine_" << (i + 1) << "_leaf_" << (j + 1) << ".csv";
            fs::path outputPath = m_outputDir / fs::path(fileNameOss.str());
            m_spineLeafFilePaths.at(i).at(j) = outputPath;

            std::ofstream outputFile;
            outputFile.open(outputPath); // if the file does not exist, it will be created.
            outputFile << "TimestampNs,IntervalNs,"
                          "LinkUtilSpineToLeaf,LastSentByteSpineToLeaf,LastDropPktSpineToLeaf,"
                          "TotalSentByteSpineToLeaf,TotalDropPktServerToLeaf,"
                          "LinkUtilLeafToSpine,LastSentByteLeafToSpine,LastDropPktLeafToSpine,"
                          "TotalSentByteLeafToSpine,TotalDropPktLeafToSpine\n";

            outputFile.close();
        }
    }
    // create output file between leaf to server
    for (std::size_t i = 0; i < m_nLeaf; ++i)
    {
        for (std::size_t j = 0; j < m_nServerPerLeaf; ++j)
        {
            std::ostringstream fileNameOss;
            fileNameOss << "link_util_leaf_" << (i + 1) << "_server_" << (j + 1) << ".csv";
            fs::path outputPath = m_outputDir / fs::path(fileNameOss.str());
            m_leafServerFilePaths.at(i).at(j) = outputPath;

            std::ofstream outputFile;
            outputFile.open(outputPath); // if the file does not exist, it will be created.
            outputFile << "TimestampNs,IntervalNs,"
                          "LinkUtilServerToLeaf,LastSentByteServerToLeaf,LastDropPktServerToLeaf,"
                          "TotalSentByteServerToLeaf,TotalDropPktServerToLeaf,"
                          "LinkUtilLeafToServer,LastSentByteLeafToServer,LastDropPktLeafToServer,"
                          "TotalSentByteLeafToServer,TotalDropPktLeafToServer\n";

            outputFile.close();
        }
    }
}

bool
LinkUtilTracer::HookTracingAll()
{
    // trace between spine and leaf
    for (std::size_t i = 0; i < m_nSpine; ++i)
    {
        for (std::size_t j = 0; j < m_nLeaf; ++j)
        {
            // trace netdevs from spine to leaf
            Ptr<PointToPointNetDevice> tracedDevSpineToLeaf =
                DynamicCast<PointToPointNetDevice>(m_devsSpineToLeafContainer.at(i).Get(j));

            DevInfo& devInfoSpineToLeaf = m_devInfoSpineToLeaf.at(i).at(j);

            auto tracedSentSpineToLeaf = tracedDevSpineToLeaf->TraceConnectWithoutContext(
                "PhyTxEnd",
                MakeBoundCallback(&PointToPointNetDevicePhyTxEndCallbackByteCount,
                                  std::ref(devInfoSpineToLeaf.phyTxSentByte)));
            auto tracedDropSpineToLeaf = tracedDevSpineToLeaf->TraceConnectWithoutContext(
                "PhyTxDrop",
                MakeBoundCallback(&PointToPointNetDevicePhyTxDrop,
                                  std::ref(devInfoSpineToLeaf.phyTxDropPkt)));

            // trace netdevs from leaf to spine
            Ptr<PointToPointNetDevice> tracedDevLeafToSpine =
                DynamicCast<PointToPointNetDevice>(m_devsLeafToSpineContainer.at(j).Get(i));

            DevInfo& devInfoLeafToSpine = m_devInfoLeafToSpine.at(j).at(i);

            auto tracedSentLeafToSpine = tracedDevLeafToSpine->TraceConnectWithoutContext(
                "PhyTxEnd",
                MakeBoundCallback(&PointToPointNetDevicePhyTxEndCallbackByteCount,
                                  std::ref(devInfoLeafToSpine.phyTxSentByte)));
            auto tracedDropLeafToSpine = tracedDevLeafToSpine->TraceConnectWithoutContext(
                "PhyTxDrop",
                MakeBoundCallback(&PointToPointNetDevicePhyTxDrop,
                                  std::ref(devInfoLeafToSpine.phyTxDropPkt)));

            if (!(tracedSentSpineToLeaf && tracedDropSpineToLeaf && tracedSentLeafToSpine &&
                  tracedDropLeafToSpine))
            {
                MLOG("Failed: trace netdevs between spine and leaf switches");
                return false;
            }
        }
    }

    // trace between leaf switches and servers
    for (std::size_t i = 0; i < m_nLeaf; ++i)
    {
        for (std::size_t j = 0; j < m_nServerPerLeaf; ++j)
        {
            // trace netdevs from leaf to server
            Ptr<PointToPointNetDevice> tracedDevLeafToServer =
                DynamicCast<PointToPointNetDevice>(m_devsLeafToServerContainer.at(i).Get(j));

            DevInfo& devInfoLeafToServer = m_devInfoLeafToServer.at(i).at(j);

            auto tracedSentLeafToServer = tracedDevLeafToServer->TraceConnectWithoutContext(
                "PhyTxEnd",
                MakeBoundCallback(&PointToPointNetDevicePhyTxEndCallbackByteCount,
                                  std::ref(devInfoLeafToServer.phyTxSentByte)));
            auto tracedDropLeafToServer = tracedDevLeafToServer->TraceConnectWithoutContext(
                "PhyTxDrop",
                MakeBoundCallback(&PointToPointNetDevicePhyTxDrop,
                                  std::ref(devInfoLeafToServer.phyTxDropPkt)));

            // trace netdevs from server to spine
            Ptr<PointToPointNetDevice> tracedDevServerToLeaf =
                DynamicCast<PointToPointNetDevice>(m_devsServerToLeafContainer.at(i).Get(j));

            DevInfo& devInfoServerToLeaf = m_devInfoServerToLeaf.at(i).at(j);

            auto tracedSentServerToLeaf = tracedDevServerToLeaf->TraceConnectWithoutContext(
                "PhyTxEnd",
                MakeBoundCallback(&PointToPointNetDevicePhyTxEndCallbackByteCount,
                                  std::ref(devInfoServerToLeaf.phyTxSentByte)));
            auto tracedDropServerToLeaf = tracedDevServerToLeaf->TraceConnectWithoutContext(
                "PhyTxDrop",
                MakeBoundCallback(&PointToPointNetDevicePhyTxDrop,
                                  std::ref(devInfoServerToLeaf.phyTxDropPkt)));

            if (!(tracedSentLeafToServer && tracedDropLeafToServer && tracedSentServerToLeaf &&
                  tracedDropServerToLeaf))
            {
                MLOG("Failed: trace netdevs between leaf switches and servers");
                return false;
            }
        }
    }
    // MLOG("Succeeded: trace all netdevs");
    return true;
}

void
LinkUtilTracer::ScheduleNextWrite()
{
    // trace between spine and leaf switches
    // the forward direction is from spine to leaf
    for (std::size_t i = 0; i < m_nSpine; ++i)
    {
        for (std::size_t j = 0; j < m_nLeaf; ++j)
        {
            WriteDevInfo(m_devInfoSpineToLeaf.at(i).at(j),
                         m_devInfoLeafToSpine.at(j).at(i),
                         m_spineLeafFilePaths.at(i).at(j),
                         m_linkRateLeafSpine);
        }
    }
    // trace between leaf switches and servers
    // the forward direction is from server to leaf
    for (std::size_t i = 0; i < m_nLeaf; ++i)
    {
        for (std::size_t j = 0; j < m_nServerPerLeaf; ++j)
        {
            WriteDevInfo(m_devInfoServerToLeaf.at(i).at(j),
                         m_devInfoLeafToServer.at(i).at(j),
                         m_leafServerFilePaths.at(i).at(j),
                         m_linkRateServerLeaf);
        }
    }
    if (!Simulator::IsFinished())
    {
        Simulator::Schedule(m_writeTimeInterval, &LinkUtilTracer::ScheduleNextWrite, this);
    }
}

void
LinkUtilTracer::WriteDevInfo(DevInfo& forwardDevInfo,
                             DevInfo& reverseDevInfo,
                             const fs::path& outputPath,
                             const DataRate& linkRate)
{
    const double intervalSeconds = m_writeTimeInterval.GetSeconds();
    const double linkRateBps = linkRate.GetBitRate();

    uint64_t forwardDeltaBytes = forwardDevInfo.phyTxSentByte - forwardDevInfo.lastPhyTxSentByte;
    uint64_t forwardDeltaDrop = forwardDevInfo.phyTxDropPkt - forwardDevInfo.lastPhyTxDropPkt;

    double forwardUtil = (forwardDeltaBytes * 8.0 / intervalSeconds) / linkRateBps;

    uint64_t reverseDeltaBytes = reverseDevInfo.phyTxSentByte - reverseDevInfo.lastPhyTxSentByte;
    uint64_t reverseDeltaDrop = reverseDevInfo.phyTxDropPkt - reverseDevInfo.lastPhyTxDropPkt;

    double reverseUtil = (reverseDeltaBytes * 8.0 / intervalSeconds) / linkRateBps;

    std::ofstream outputFile(outputPath, std::ios::app);
    NS_ABORT_MSG_IF(!outputFile, "Failed to open output file: " << outputPath);

    outputFile << Simulator::Now().GetNanoSeconds() << "," << m_writeTimeInterval.GetNanoSeconds()
               << "," << forwardUtil << "," << forwardDeltaBytes << "," << forwardDeltaDrop << ","
               << forwardDevInfo.phyTxSentByte << "," << forwardDevInfo.phyTxDropPkt << ","
               << reverseUtil << "," << reverseDeltaBytes << "," << reverseDeltaDrop << ","
               << reverseDevInfo.phyTxSentByte << "," << reverseDevInfo.phyTxDropPkt << "\n";

    forwardDevInfo.lastPhyTxSentByte = forwardDevInfo.phyTxSentByte;
    forwardDevInfo.lastPhyTxDropPkt = forwardDevInfo.phyTxDropPkt;

    reverseDevInfo.lastPhyTxSentByte = reverseDevInfo.phyTxSentByte;
    reverseDevInfo.lastPhyTxDropPkt = reverseDevInfo.phyTxDropPkt;
}

// void
// LinkUtilTracer::TraceSingleDevRate(Ptr<NetDevice> dev,
//                                    const std::string& prefix,
//                                    Time scheduleInterval)
// {
//     struct State
//     {
//         uint64_t phyTxByteSent{0};
//         uint64_t lastPhyTxByteSent{0};
//     };

//     auto state = std::make_shared<State>();

//     // use Callback function to update the amount of data sent
//     PointToPointNetDevice auto traced =
//         DynamicCast<PointToPointNetDevice>(dev)->TraceConnectWithoutContext(
//             "PhyTxEnd",
//             MakeBoundCallback(&PointToPointNetDevicePhyTxEndCallbackByteCount,
//                               std::ref(state->phyTxByteSent)));
//     if (!traced)
//     {
//         MLOG("Tracing PHY TX rate failed");
//         return;
//     }
//     // create function for computing and printing the TX rate
//     auto task = std::make_shared<std::function<void()>>();
//     *task = [state, task, prefix, scheduleInterval]() {
//         uint64_t deltaBytes = state->phyTxByteSent - state->lastPhyTxByteSent;
//         double rate = deltaBytes * 8 / scheduleInterval.GetSeconds();
//         MLOG("At " << Simulator::Now() << ": " << prefix << " PHY sending rate = " << rate
//                    << " bps");
//         state->lastPhyTxByteSent = state->phyTxByteSent;
//         if (!Simulator::IsFinished())
//         {
//             Simulator::Schedule(scheduleInterval, *task);
//         }
//     };
//     Simulator::Schedule(scheduleInterval, *task);
// }

void
LinkUtilTracer::PointToPointNetDevicePhyTxEndCallbackByteCount(uint64_t& byteCount,
                                                               Ptr<const Packet> packet)
{
    byteCount += packet->GetSize();
}

void
LinkUtilTracer::PointToPointNetDevicePhyTxDrop(uint64_t& pktCount, Ptr<const Packet> packet)
{
    ++pktCount;
}
