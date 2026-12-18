/**
 * Author: Chengbo Zhou
 * Data: 2026.07.18
 */

#include "deadline-sink.h"

#include "ns3/address-utils.h"
#include "ns3/boolean.h"
#include "ns3/inet-socket-address.h"
#include "ns3/inet6-socket-address.h"
#include "ns3/ipv4-packet-info-tag.h"
#include "ns3/ipv6-packet-info-tag.h"
#include "ns3/log.h"
#include "ns3/node.h"
#include "ns3/packet-metadata-tag.h"
#include "ns3/packet.h"
#include "ns3/priority-tag.h"
#include "ns3/simulator.h"
#include "ns3/socket-factory.h"
#include "ns3/socket.h"
#include "ns3/string.h"
#include "ns3/trace-source-accessor.h"
#include "ns3/udp-socket-factory.h"
#include "ns3/udp-socket.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("DeadlineSink");

NS_OBJECT_ENSURE_REGISTERED(DeadlineSink);

TypeId
DeadlineSink::GetTypeId()
{
    static TypeId tid = TypeId("ns3::DeadlineSink")
                            .SetParent<SinkApplication>()
                            .SetGroupName("Applications")
                            .AddConstructor<DeadlineSink>()
                            .AddAttribute("Protocol",
                                          "The type id of the protocol to use for the rx socket.",
                                          TypeIdValue(UdpSocketFactory::GetTypeId()),
                                          MakeTypeIdAccessor(&DeadlineSink::m_tid),
                                          MakeTypeIdChecker())
                            .AddAttribute("OutputDir",
                                          "Directory path of the output file.",
                                          StringValue("./"),
                                          MakeStringAccessor(&DeadlineSink::m_outputDir),
                                          MakeStringChecker())
                            .AddAttribute("OutputFile",
                                          "Output file name.",
                                          StringValue("output.csv"),
                                          MakeStringAccessor(&DeadlineSink::m_outputFile),
                                          MakeStringChecker());
    return tid;
}

DeadlineSink::DeadlineSink()
    : m_socket(nullptr),
      m_socket6(nullptr),
      m_socketList(),
      m_outputDir(),
      m_outputFile()
{
    NS_LOG_FUNCTION(this);
}

DeadlineSink::DeadlineSink(std::string outputDir, std::string outputFile)
    : m_socket(nullptr),
      m_socket6(nullptr),
      m_socketList(),
      m_outputDir(outputDir),
      m_outputFile(outputFile)
{
    NS_LOG_FUNCTION(this);
}

DeadlineSink::~DeadlineSink()
{
    NS_LOG_FUNCTION(this);
}

void
DeadlineSink::DoInitialize()
{
    Application::DoInitialize();
    m_batchSize = 10; // results are intermediately stored when 10 flows complete newly.
    m_nFlowBatch = 0;

    // check the given outputDir and outputFile
    if (!m_outputDir.empty())
    {
        if (!fs::exists(m_outputDir))
        {
            fs::create_directories(m_outputDir);
        }
    }
    else
    {
        NS_LOG_LOGIC("The output directory is not given. No output file will be generated");
    }

    if (m_outputFile.empty())
    {
        m_outputFile = "output.csv";
    }

    m_outputPath = fs::path(m_outputDir) / fs::path(m_outputFile);
    StoreResults(DeadlineSink::CSV_HEADER, false);
}

Ptr<Socket>
DeadlineSink::GetListeningSocket() const
{
    NS_LOG_FUNCTION(this);
    return m_socket;
}

std::list<Ptr<Socket>>
DeadlineSink::GetAcceptedSockets() const
{
    NS_LOG_FUNCTION(this);
    return m_socketList;
}

void
DeadlineSink::DoDispose()
{
    NS_LOG_FUNCTION(this);

    m_socket->Close();
    m_socketList.clear();
    m_flowInfos.clear();
    Application::DoDispose();
}

void
DeadlineSink::StartApplication()
{
    NS_LOG_FUNCTION(this);
    if (!m_socket)
    {
        m_socket = Socket::CreateSocket(GetNode(), m_tid);
        auto local = m_local;
        if (local.IsInvalid())
        {
            local = InetSocketAddress(Ipv4Address::GetAny(), m_port);
            NS_LOG_INFO(this << " Binding on port " << m_port << " / " << local << ".");
        }
        else if (InetSocketAddress::IsMatchingType(local))
        {
            m_port = InetSocketAddress::ConvertFrom(local).GetPort();
            const auto ipv4 = InetSocketAddress::ConvertFrom(local).GetIpv4();
            NS_LOG_INFO(this << " Binding on " << ipv4 << " port " << m_port << " / " << local
                             << ".");
        }
        else if (Inet6SocketAddress::IsMatchingType(local))
        {
            m_port = Inet6SocketAddress::ConvertFrom(local).GetPort();
            const auto ipv6 = Inet6SocketAddress::ConvertFrom(local).GetIpv6();
            NS_LOG_INFO(this << " Binding on " << ipv6 << " port " << m_port << " / " << local
                             << ".");
        }
        if (m_socket->Bind(local) == -1)
        {
            NS_FATAL_ERROR("Failed to bind socket");
        }
        m_socket->Listen();
        m_socket->ShutdownSend();
        if (addressUtils::IsMulticast(local))
        {
            if (auto udpSocket = DynamicCast<UdpSocket>(m_socket))
            {
                // equivalent to setsockopt (MCAST_JOIN_GROUP)
                udpSocket->MulticastJoinGroup(0, local);
            }
            else
            {
                NS_FATAL_ERROR("Error: joining multicast on a non-UDP socket");
            }
        }
        m_socket->SetRecvCallback(MakeCallback(&DeadlineSink::HandleRead, this));
        m_socket->SetRecvPktInfo(true);
        m_socket->SetAcceptCallback(MakeNullCallback<bool, Ptr<Socket>, const Address&>(),
                                    MakeCallback(&DeadlineSink::HandleAccept, this));
        m_socket->SetCloseCallbacks(MakeCallback(&DeadlineSink::HandlePeerClose, this),
                                    MakeCallback(&DeadlineSink::HandlePeerError, this));
    }

    if (m_local.IsInvalid() && !m_socket6)
    {
        // local address is not specified, so create another socket to also listen to all IPv6
        // addresses
        m_socket6 = Socket::CreateSocket(GetNode(), m_tid);
        auto local = Inet6SocketAddress(Ipv6Address::GetAny(), m_port);
        if (m_socket6->Bind(local) == -1)
        {
            NS_FATAL_ERROR("Failed to bind socket");
        }
        m_socket6->Listen();
        m_socket6->ShutdownSend();
        if (addressUtils::IsMulticast(local))
        {
            if (auto udpSocket = DynamicCast<UdpSocket>(m_socket6))
            {
                // equivalent to setsockopt (MCAST_JOIN_GROUP)
                udpSocket->MulticastJoinGroup(0, local);
            }
            else
            {
                NS_FATAL_ERROR("Error: joining multicast on a non-UDP socket");
            }
        }
        m_socket6->SetRecvCallback(MakeCallback(&DeadlineSink::HandleRead, this));
        m_socket6->SetRecvPktInfo(true);
        m_socket6->SetAcceptCallback(MakeNullCallback<bool, Ptr<Socket>, const Address&>(),
                                     MakeCallback(&DeadlineSink::HandleAccept, this));
        m_socket6->SetCloseCallbacks(MakeCallback(&DeadlineSink::HandlePeerClose, this),
                                     MakeCallback(&DeadlineSink::HandlePeerError, this));
    }
}

void
DeadlineSink::StopApplication()
{
    NS_LOG_FUNCTION(this);
    while (!m_socketList.empty()) // these are accepted sockets, close them
    {
        auto acceptedSocket = m_socketList.front();
        m_socketList.pop_front();
        acceptedSocket->Close();
    }
    if (m_socket)
    {
        m_socket->Close();
        m_socket->SetRecvCallback(MakeNullCallback<void, Ptr<Socket>>());
    }
    if (m_socket6)
    {
        m_socket6->Close();
        m_socket6->SetRecvCallback(MakeNullCallback<void, Ptr<Socket>>());
    }

    for (auto& [socket, flowInfo] : m_flowInfos)
    {
        UpdateOutputStr(flowInfo);
    }

    // store the rest of results into the output CSV file
    if (!m_outputStr.str().empty())
    {
        StoreResults(m_outputStr.str(), true);
    }
}

void
DeadlineSink::HandleAccept(Ptr<Socket> socket, const Address& from)
{
    NS_LOG_FUNCTION(this << socket << from);
    socket->SetRecvCallback(MakeCallback(&DeadlineSink::HandleRead, this));
    m_socketList.push_back(socket);
    m_flowInfos.emplace(socket, FlowInfo{});
}

void
DeadlineSink::HandleRead(Ptr<Socket> socket)
{
    NS_LOG_FUNCTION(this << socket);
    // MLOG("Sink received");
    Address from;
    while (auto packet = socket->RecvFrom(from))
    {
        auto it = m_flowInfos.find(socket);
        NS_ASSERT_MSG(it != m_flowInfos.end(),
                      "Received data on a socket that is not stored in m_flowInfos");

        FlowInfo& flowInfo = it->second;
        if (packet->GetSize() == 0)
        { // EOF
            MLOG("Flow " << flowInfo.flowId << ": Socket is closed");
            break;
        }

        PriorityTag prioTag;
        if (packet->FindFirstMatchingByteTag(prioTag))
        {
            const uint64_t payloadSize = packet->GetSize();
            const uint64_t pktPrio = prioTag.GetPriority();
            if (!flowInfo.firstPktSeen)
            {
                flowInfo.firstPktSeen = true;
                flowInfo.flowId = prioTag.GetflowId();
                flowInfo.flowDeadline = pktPrio;
                flowInfo.CreationTs = prioTag.GetflowCreationTsNs();
                flowInfo.startTs = prioTag.GetflowStartTsNs();
                flowInfo.flowSize = prioTag.GetflowSize();
                flowInfo.recFlowSize = payloadSize;
            }
            else
            {
                flowInfo.recFlowSize += payloadSize;
            }

            const uint64_t remainingFlowSize = flowInfo.flowSize - flowInfo.recFlowSize;

            NS_LOG_INFO("Rceived a packet with size "
                        << payloadSize << " Bytes from flow " << flowInfo.flowId
                        << ". The remaining flow size is " << remainingFlowSize << " Bytes.");
            // The flow has completed, so store its statistics now. The flow completion
            // time is measured when all application payload has been received, so there
            // is no need to wait for TCP connection termination, which requires exchanging
            // FIN packets.
            if (remainingFlowSize == 0)
            {
                flowInfo.completed = true;
                UpdateOutputStr(flowInfo);
                CheckStoreResults();
                m_flowInfos.erase(it);
            }
        }
    }
}

void
DeadlineSink::HandlePeerClose(Ptr<Socket> socket)
{
    NS_LOG_FUNCTION(this << socket);
    // MLOG(socket << " Node " << GetNode()->GetId() << " Close");

    // check if the corresponding FlowInfo still exists in the map m_flowInfos.
    if (m_flowInfos.contains(socket))
    {
        FlowInfo& flowInfo = m_flowInfos.at(socket);
        if (!flowInfo.completed)
        {
            NS_LOG_INFO("Flow " << flowInfo.flowId << " is closed, but with "
                                << (flowInfo.flowSize - flowInfo.recFlowSize)
                                << " Bytes remaining size.");
        }
        else
        {
            NS_LOG_INFO("Flow " << flowInfo.flowId << " is closed completely");
        }
        UpdateOutputStr(flowInfo);
        CheckStoreResults();
        m_flowInfos.erase(socket);
    }
}

void
DeadlineSink::HandlePeerError(Ptr<Socket> socket)
{
    NS_LOG_FUNCTION(this << socket);
    // MLOG(socket << " Node " << GetNode()->GetId() << " Error");

    // Note that HandlePeerClose() will be called first anytime this function
    // HandlePeerError() is called.

    // check if the FlowInfo is still not stored
    // Normally, it should be handled first in the HandleRead() function, then
    // in the HandlePeerClose() function.
    if (m_flowInfos.contains(socket))
    {
        FlowInfo& flowInfo = m_flowInfos.at(socket);
        if (!flowInfo.completed)
        {
            NS_LOG_INFO("Flow " << flowInfo.flowId << " is closed, but with "
                                << (flowInfo.flowSize - flowInfo.recFlowSize)
                                << " Bytes remaining size.");
        }
        else
        {
            NS_LOG_INFO("Flow " << flowInfo.flowId << " is closed completely");
        }
        UpdateOutputStr(flowInfo);
        CheckStoreResults();
        m_flowInfos.erase(socket);
    }
}

void
DeadlineSink::UpdateOutputStr(FlowInfo& flowInfo)
{
    flowInfo.endTs = Simulator::Now().GetNanoSeconds();
    const uint64_t remainingFlowSize = flowInfo.flowSize - flowInfo.recFlowSize;

    m_outputStr << flowInfo.flowId << "," << flowInfo.flowDeadline << "," << flowInfo.CreationTs
                << "," << flowInfo.startTs << "," << flowInfo.endTs << "," << flowInfo.flowSize
                << "," << remainingFlowSize << "\n";
    m_nFlowBatch++;
    // PrintFlowInfo(flowInfo);
}

void
DeadlineSink::CheckStoreResults()
{
    if (m_nFlowBatch >= m_batchSize)
    {
        if (StoreResults(m_outputStr.str(), true))
        {
            m_outputStr.str("");
            m_outputStr.clear();
            m_nFlowBatch = 0;
        }
    }
}

bool
DeadlineSink::StoreResults(const std::string& str, bool appendMode)
{
    std::ofstream outputFile;
    if (appendMode)
    {
        outputFile.open(m_outputPath, std::ios::app);
    }
    else
    {
        outputFile.open(m_outputPath);
    }

    if (!outputFile)
    {
        NS_LOG_ERROR("Failed to open the output file for storing flow information");
        return false;
    }
    else
    {
        outputFile << str;
        outputFile.close();
        return true;
    }
}

void
DeadlineSink::PrintFlowInfo(FlowInfo& flowInfo)
{
    std::ostringstream oss;
    oss << "--------------- Flow Info ---------------"
        << "\n    - Start timestamp: " << flowInfo.startTs
        << "\n    - End timestamp: " << flowInfo.endTs << "\n    - Flow Size: " << flowInfo.flowSize
        << "\n    - Remaining Size: " << (flowInfo.flowSize - flowInfo.recFlowSize);

    MLOG(oss.str());
}

} // namespace ns3
