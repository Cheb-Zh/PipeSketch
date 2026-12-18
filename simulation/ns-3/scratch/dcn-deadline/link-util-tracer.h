/**
 * Author: Chengbo Zhou
 * Data: 2026.07.07
 */

#ifndef LINK_UTIL_TRACER_H
#define LINK_UTIL_TRACER_H

#include "ns3/core-module.h"
#include "ns3/internet-module.h"
#include "ns3/node-container.h"

#include <filesystem>
#include <string>

using namespace ns3;
namespace fs = std::filesystem;

#define MLOG(msg) std::cout << msg << std::endl

class LinkUtilTracer
{
    /**
     * @brief A tracer that tracing the utilization at all links in a given data center network
     * topology.
     */

  public:
    /**
     * @brief Constructor.
     *
     * @param devsSpineContainer All NetDevice on all spine switches that connected to all leaf
     * switches.
     * @param devsLeafToSpineContainer All NetDevice on all leaf switches that connected to all
     * spine switches.
     * @param devsLeafToServerContainer All NetDevice on all leaf switches that connected to all
     * servers.
     * @param devsServerContainer All NetDevice on all servers that connected to all leaf switches.
     * @param linkRateServerLeaf Link rate between a server and a leaf switch.
     * @param linkRateLeafSpine Link rate between a leaf and spine switch.
     * @param outputDir Path of the output directory.
     * @param writeTimeInterval Time interval for triggering upting and writing the outputs.
     */
    LinkUtilTracer(const std::vector<NetDeviceContainer>& devsSpineToLeafContainer,
                   const std::vector<NetDeviceContainer>& devsLeafToSpineContainer,
                   const std::vector<NetDeviceContainer>& devsLeafToServerContainer,
                   const std::vector<NetDeviceContainer>& devsServerToLeafContainer,
                   const DataRate linkRateServerLeaf,
                   const DataRate linkRateLeafSpine,
                   const fs::path outputDir,
                   const Time writeTimeInterval);
    /**
     * @brief Run the link utilization tracing.
     */
    void Run();

  private:
    /**
     * @brief A data structure used to hold the statistics at a NetDeivce,
     */
    struct DevInfo
    {
        uint64_t phyTxSentByte{0};
        uint64_t phyTxDropPkt{0};
        uint64_t lastPhyTxSentByte{0};
        uint64_t lastPhyTxDropPkt{0};
    };

    /**
     * @brief Create all output files.
     *
     */
    void CreateOutputFileAll();

    /**
     * @brief Hook the link utilization for all NetDevice.
     */
    bool HookTracingAll();

    /**
     * @brief Scheduling the next event for writing the link utilization information into the otuput
     * files.
     */
    void ScheduleNextWrite();

    /**
     * @brief Write the traced statistics at a NetDevice into the given output file.
     *
     * @param forwardDevInfo A reference to the DevInfo object of a NetDevice
     * @param reverseDevInfo A reference to the DevInfo object of a NetDevice that is connected to
     * the NetDevice coupled with forwardDevInfo
     * @param outputPath The output path
     * @param linkRate The rate of the link between the two NetDevice coupled with forwardDevInfo
     * and reverseDevInfo.
     */
    void WriteDevInfo(DevInfo& forwardDevInfo,
                      DevInfo& reverseDevInfo,
                      const fs::path& outputPath,
                      const DataRate& linkRate);

    /**
     * @brief Trace a single NetDevice. @NotImplemented
     *
     */
    void TraceSingleDevRate(Ptr<NetDevice> dev, const std::string& prefix, Time scheduleInterval);

    /**
     * @brief Callback function to trace the total Bytes sent by the NetDevice.
     *
     * @param byteCount A reference to the unsigned integer that store the total number of bytes
     * sent.
     * @param packet A pointer to the packet sent; required by Trace Callback of
     * PointToPointNetDevice.
     */
    static void PointToPointNetDevicePhyTxEndCallbackByteCount(uint64_t& byteCount,
                                                               Ptr<const Packet> packet);
    /**
     * @brief Callback function to trace the total Bytes dropped by the NetDevice.
     *
     * @param pktCount A reference to the unsigned integer that store the total number of packets
     * dropped.
     * @param packet A pointer to the packet sent; required by Trace Callback of
     * PointToPointNetDevice.
     */
    static void PointToPointNetDevicePhyTxDrop(uint64_t& pktCount, Ptr<const Packet> packet);

    const std::vector<NetDeviceContainer> m_devsSpineToLeafContainer; //!< spine-to-leaf links with
                                                                      //!< a size of nSpine * mLeaf
    const std::vector<NetDeviceContainer>
        m_devsLeafToSpineContainer; //!< leaf-to-spine links with a size of nLeaf * nSpine
    const std::vector<NetDeviceContainer>
        m_devsLeafToServerContainer; //!< leaf-to-server links with a size of nLeaf *
                                     //!< m_nServerPerLeaf
    const std::vector<NetDeviceContainer>
        m_devsServerToLeafContainer; //!< server-to-leaf links with a size of nLeaf *
    //!< m_nServerPerLeaf
    const DataRate m_linkRateServerLeaf; //!< link rate between servers and leaf switches
    const DataRate m_linkRateLeafSpine;  //!< link rate between leaf and spine switches
    const fs::path m_outputDir;          //!< path of the directory for all outputs
    const Time m_writeTimeInterval;      //!< Time interval for writing the netdev
                                         //!< statistics into the output files

    uint32_t m_nSpine;         //!< number of spine switches
    uint32_t m_nLeaf;          //!< number of leaf switches
    uint32_t m_nServerPerLeaf; //!< number of servers per leaf switch
    uint32_t m_nServer;        //!< total number of servers

    std::vector<std::vector<DevInfo>> m_devInfoSpineToLeaf; //!< statistics for each spine-to-leaf
                                                            //!< link, with a size of nSpine * nLeaf
    std::vector<std::vector<DevInfo>> m_devInfoLeafToSpine; //!< statistics for each leaf-to-spine
                                                            //!< link, with a size of nLeaf * nSpine
    std::vector<std::vector<DevInfo>>
        m_devInfoLeafToServer; //!< statistics for each leaf-to-server link, with a size of nLeaf *
                               //!< nServerPerLeaf
    std::vector<std::vector<DevInfo>>
        m_devInfoServerToLeaf; //!< statistics for each server-to-leaf link, with a size of nLeaf *
    //!< nServerPerLeaf

    std::vector<std::vector<fs::path>>
        m_spineLeafFilePaths; //!< all spine-leaf output pathes, with a size of nSpine * nLeaf
    std::vector<std::vector<fs::path>>
        m_leafServerFilePaths; //!< all leaf-server output file pathes with
                               //!< a size of nLeaf * nServerPerLeaf
};

#endif