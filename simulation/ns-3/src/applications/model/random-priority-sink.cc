
/*
 * Chengbo Zhou 02.07.2025
 */

#include "random-priority-sink.h"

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
#include "ns3/simulator.h"
#include "ns3/socket-factory.h"
#include "ns3/socket.h"
#include "ns3/string.h"
#include "ns3/trace-source-accessor.h"
#include "ns3/udp-socket-factory.h"
#include "ns3/udp-socket.h"

#include <filesystem>
#include <fstream>
#include <ios>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("RandomPrioritySink");

NS_OBJECT_ENSURE_REGISTERED(RandomPrioritySink);

TypeId
RandomPrioritySink::GetTypeId()
{
    static TypeId tid = TypeId("ns3::RandomPrioritySink")
                            .SetParent<SinkApplication>()
                            .SetGroupName("Applications")
                            .AddConstructor<RandomPrioritySink>()
                            .AddAttribute("Protocol",
                                          "The type id of the protocol to use for the rx socket.",
                                          TypeIdValue(UdpSocketFactory::GetTypeId()),
                                          MakeTypeIdAccessor(&RandomPrioritySink::m_tid),
                                          MakeTypeIdChecker())
                            .AddAttribute("OutputDir",
                                          "Directory path of the output file.",
                                          StringValue("./"),
                                          MakeStringAccessor(&RandomPrioritySink::m_outputDir),
                                          MakeStringChecker())
                            .AddAttribute("OutputFile",
                                          "Output file name.",
                                          StringValue("output.csv"),
                                          MakeStringAccessor(&RandomPrioritySink::m_outputFile),
                                          MakeStringChecker());
    return tid;
}

RandomPrioritySink::RandomPrioritySink()
    : m_socket(nullptr),
      m_socket6(nullptr),
      m_socketList(),
      m_outputDir(),
      m_outputFile(),
      m_outputTrue(false)
{
    NS_LOG_FUNCTION(this);
}

RandomPrioritySink::RandomPrioritySink(std::string outputDir, std::string outputFile)
    : m_socket(nullptr),
      m_socket6(nullptr),
      m_socketList(),
      m_outputDir(outputDir),
      m_outputFile(outputFile),
      m_outputTrue(false)
{
    NS_LOG_FUNCTION(this);
}

RandomPrioritySink::~RandomPrioritySink()
{
    NS_LOG_FUNCTION(this);
}

void
RandomPrioritySink::DoInitialize()
{
    Application::DoInitialize();
    m_batchSize = 10000; // results are intermediately stored when new 10000 packets are received.
    m_nPktBatch = 0;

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
        NS_LOG_LOGIC("The output directory is not given. Packet Metadata will not be stored in an "
                     "output file.");
    }

    if (m_outputFile.empty())
    {
        m_outputFile = "output.csv";
    }

    m_outputPath = fs::path(m_outputDir) / fs::path(m_outputFile);
    StoreResults(PacketMetadataTag::CSV_HEADER, false);
}

Ptr<Socket>
RandomPrioritySink::GetListeningSocket() const
{
    NS_LOG_FUNCTION(this);
    return m_socket;
}

std::list<Ptr<Socket>>
RandomPrioritySink::GetAcceptedSockets() const
{
    NS_LOG_FUNCTION(this);
    return m_socketList;
}

void
RandomPrioritySink::DoDispose()
{
    NS_LOG_FUNCTION(this);

    m_socket->Close();
    m_socketList.clear();
    Application::DoDispose();
}

void
RandomPrioritySink::StartApplication()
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
        m_socket->SetRecvCallback(MakeCallback(&RandomPrioritySink::HandleRead, this));
        m_socket->SetRecvPktInfo(true);
        m_socket->SetAcceptCallback(MakeNullCallback<bool, Ptr<Socket>, const Address&>(),
                                    MakeCallback(&RandomPrioritySink::HandleAccept, this));
        m_socket->SetCloseCallbacks(MakeCallback(&RandomPrioritySink::HandlePeerClose, this),
                                    MakeCallback(&RandomPrioritySink::HandlePeerError, this));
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
        m_socket6->SetRecvCallback(MakeCallback(&RandomPrioritySink::HandleRead, this));
        m_socket6->SetRecvPktInfo(true);
        m_socket6->SetAcceptCallback(MakeNullCallback<bool, Ptr<Socket>, const Address&>(),
                                     MakeCallback(&RandomPrioritySink::HandleAccept, this));
        m_socket6->SetCloseCallbacks(MakeCallback(&RandomPrioritySink::HandlePeerClose, this),
                                     MakeCallback(&RandomPrioritySink::HandlePeerError, this));
    }
}

void
RandomPrioritySink::StopApplication()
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

    // store the rest of results into the output CSV file
    if (!m_outputStr.str().empty())
    {
        StoreResults(m_outputStr.str(), true);
    }
}

// void
// RandomPrioritySink::InitializeOutputFile()
// {
//     if (!m_outputDir.empty())
//     {
//         if (!fs::exists(m_outputDir))
//         {
//             fs::create_directories(m_outputDir);
//         }
//         m_outputTrue = true;
//     }
//     else
//     {
//         NS_LOG_LOGIC("The output directory is not given. Packet Metadata will not be stored in an
//         "
//                      "output file.");
//         m_outputTrue = false;
//     }
// }

void
RandomPrioritySink::HandleRead(Ptr<Socket> socket)
{
    NS_LOG_FUNCTION(this << socket);
    Address from;
    while (auto packet = socket->RecvFrom(from))
    {
        if (packet->GetSize() == 0)
        { // EOF
            break;
        }
        PacketMetadataTag pktMetadataTag;
        if (packet->RemovePacketTag(pktMetadataTag))
        {
            pktMetadataTag.AppendCsvEntry(m_outputStr);
            m_nPktBatch++;
            if (m_nPktBatch >= m_batchSize)
            {
                if (StoreResults(m_outputStr.str(), true))
                {
                    m_outputStr.str("");
                    m_outputStr.clear();
                    m_nPktBatch = 0;
                }
            }
        }
    }
}

void
RandomPrioritySink::HandleAccept(Ptr<Socket> socket, const Address& from)
{
    NS_LOG_FUNCTION(this << socket << from);
    socket->SetRecvCallback(MakeCallback(&RandomPrioritySink::HandleRead, this));
    m_socketList.push_back(socket);
}

void
RandomPrioritySink::HandlePeerClose(Ptr<Socket> socket)
{
    NS_LOG_FUNCTION(this << socket);
}

void
RandomPrioritySink::HandlePeerError(Ptr<Socket> socket)
{
    NS_LOG_FUNCTION(this << socket);
}

bool
RandomPrioritySink::StoreResults(const std::string& str, bool appendMode)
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
        NS_LOG_ERROR("Failed to open the output file for storing packet metadata");
        return false;
    }
    else
    {
        outputFile << str;
        outputFile.close();
        return true;
    }
}

} // namespace ns3
