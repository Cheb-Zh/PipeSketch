

/*
 * Chengbo Zhou 29.06.2025
 */

#include "random-priority-application.h"

#include "ns3/packet-metadata-tag.h"
#include "ns3/packet-socket-address.h"
#include "ns3/packet.h"
#include "ns3/pointer.h"
#include "ns3/priority-queue-scheduler.h"
#include "ns3/priority-tag.h"
#include "ns3/random-variable-stream.h"
#include "ns3/simulator.h"
#include "ns3/socket-factory.h"
#include "ns3/socket.h"
#include "ns3/string.h"
#include "ns3/udp-socket-factory.h"

#include <cstdint>
#include <iostream>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("RandomPriorityApplication");

NS_OBJECT_ENSURE_REGISTERED(RandomPriorityApplication);

TypeId
RandomPriorityApplication::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::RandomPriorityApplication")
            .SetParent<SourceApplication>()
            .SetGroupName("Application")
            .AddConstructor<RandomPriorityApplication>()
            .AddAttribute("DataRate",
                          "The average rate for generating packets",
                          DataRateValue(DataRate("5Mbps")),
                          MakeDataRateAccessor(&RandomPriorityApplication::m_avgRate),
                          MakeDataRateChecker())
            .AddAttribute("PacketSize",
                          "The size (in Bytes) of packets sent",
                          UintegerValue(512),
                          MakeUintegerAccessor(&RandomPriorityApplication::m_pktSize),
                          MakeUintegerChecker<uint32_t>(64))
            .AddAttribute("Protocol",
                          "The type of protocol is used",
                          TypeIdValue(UdpSocketFactory::GetTypeId()),
                          MakeTypeIdAccessor(&RandomPriorityApplication::m_SocketTid),
                          MakeTypeIdChecker())
            .AddAttribute("PriorityDistribution",
                          "A RandomVariableStream used to pick the packet priority",
                          StringValue("ns3::ConstantRandomVariable[Constant=1.0]"),
                          MakePointerAccessor(&RandomPriorityApplication::m_rngPriority),
                          MakePointerChecker<RandomVariableStream>())
            .AddAttribute("IstDistribution",
                          "A RandomVariableStream used to pick the packet IST (Inter-send Time)",
                          StringValue("ns3::ConstantRandomVariable[Constant=1.0]"),
                          MakePointerAccessor(&RandomPriorityApplication::m_rngIst),
                          MakePointerChecker<RandomVariableStream>())
            .AddAttribute("MinPriority",
                          "Minimum priority that a packet carries",
                          UintegerValue(0),
                          MakeUintegerAccessor(&RandomPriorityApplication::m_minPriority),
                          MakeUintegerChecker<uint32_t>())
            .AddAttribute("MaxPriority",
                          "Maximum priority that a packet carries",
                          UintegerValue(100),
                          MakeUintegerAccessor(&RandomPriorityApplication::m_maxPriority),
                          MakeUintegerChecker<uint32_t>(1));
    return tid;
}

RandomPriorityApplication::RandomPriorityApplication()
    : m_socket(nullptr),
      m_unsentPacket(nullptr),
      m_numPktSent(0)
{
}

RandomPriorityApplication::~RandomPriorityApplication()
{
    NS_LOG_FUNCTION(this);
}

Ptr<Socket>
RandomPriorityApplication::GetSocket() const
{
    NS_LOG_FUNCTION(this);
    return m_socket;
};

int64_t
RandomPriorityApplication::AssignStreams(int64_t stream)
{
    NS_LOG_FUNCTION(this << stream);
    auto currentStream = stream;
    m_rngPriority->SetStream(currentStream++);
    m_rngIst->SetStream(currentStream++);
    currentStream += Application::AssignStreams(currentStream);
    NS_LOG_ERROR("AssignStreams is called");
    return (currentStream - stream);
}

void
RandomPriorityApplication::DoDispose()
{
    NS_LOG_FUNCTION(this);
    m_socket = nullptr;
    m_unsentPacket = nullptr;
    Application::DoDispose();
}

void
RandomPriorityApplication::StartApplication()
{
    NS_LOG_FUNCTION(this);

    // check and create socket
    if (!m_socket)
    {
        m_socket = Socket::CreateSocket(GetNode(), m_SocketTid);
        int ret = -1;

        NS_ABORT_MSG_IF(m_peer.IsInvalid(), "Remote address not properly set");
        if (!m_local.IsInvalid())
        {
            ret = m_socket->Bind(m_local);
        }
        else
        {
            if (Inet6SocketAddress::IsMatchingType(m_peer))
            {
                ret = m_socket->Bind6();
            }
            else if (InetSocketAddress::IsMatchingType(m_peer) ||
                     PacketSocketAddress::IsMatchingType(m_peer))
            {
                ret = m_socket->Bind();
            }
        }
        if (ret == -1)
        {
            NS_FATAL_ERROR("Failed to bind socket");
        }

        m_socket->Connect(m_peer);
        m_socket->SetAllowBroadcast(true);
        m_socket->ShutdownRecv();
    }
    // Ensure no pending event
    CancelEvents();
    ScheduleNextTx();
    NS_LOG_INFO(this->GetTypeId() << ": starts sending pakcets...");
}

void
RandomPriorityApplication::StopApplication()
{
    NS_LOG_FUNCTION(this);
    CancelEvents();
    if (m_socket)
    {
        m_socket->Close();
    }
    {
        NS_LOG_WARN(this->GetTypeId() << "; found null socket to close in StopApplication");
    }
}

void
RandomPriorityApplication::CancelEvents()
{
    NS_LOG_FUNCTION(this);
    Simulator::Cancel(m_sendEvent);
    if (m_unsentPacket)
    {
        NS_LOG_DEBUG("Discarding cached packet upon CancelEvents()");
    }
    m_unsentPacket = nullptr;
}

void
RandomPriorityApplication::ScheduleNextTx()
{
    NS_LOG_FUNCTION(this);
    // get the random Inter-send Time in second
    // int64_t baseInterval = m_avgRate.CalculateBytesTxTime(m_pktSize).GetNanoSeconds();
    // Time rndNextTime(m_rngIst->GetValue() + baseInterval);
    Time rndNextTime(m_rngIst->GetValue());
    m_sendEvent = Simulator::Schedule(rndNextTime, &RandomPriorityApplication::SendPacket, this);
    NS_LOG_INFO(this->GetTypeId() << ": Scheduled a packet after " << rndNextTime);
}

void
RandomPriorityApplication::SendPacket()
{
    NS_LOG_FUNCTION(this);

    NS_ASSERT(m_sendEvent.IsExpired());

    // create a packet with priority tag
    Ptr<Packet> pkt2Send = Create<Packet>(m_pktSize);
    uint32_t priority = m_rngPriority->GetInteger();

    // add tags
    PriorityTag priotag(priority);
    PacketMetadataTag pktMetadataTag;
    pktMetadataTag.SetCreationMetadata(Simulator::Now().GetNanoSeconds(), priority, m_numPktSent);
    pkt2Send->AddPacketTag(priotag);
    pkt2Send->AddPacketTag(pktMetadataTag);

    NS_LOG_INFO(this->GetTypeId() << ": Generated a packet with priority " << priority);

    m_socket->Send(pkt2Send);
    ++m_numPktSent;
    ScheduleNextTx();
}

// void
// RandomPriorityApplication::SendPacket()
// {
//     NS_LOG_FUNCTION(this);

//     NS_ASSERT(m_sendEvent.IsExpired());

//     Ptr<Packet> pkt2Send;
//     if (m_unsentPacket)
//     {
//         pkt2Send = m_unsentPacket;
//     }
//     else
//     {
//         // create a packet with priority tag
//         pkt2Send = Create<Packet>(m_pktSize);
//         uint32_t priority = m_rngPriority->GetInteger();

//         // add tags
//         PriorityTag priotag(priority);
//         PacketMetadataTag pktMetadataTag;
//         pktMetadataTag.SetCreationMetadata(Simulator::Now().GetNanoSeconds(),
//                                            priority,
//                                            m_numPktSent);

//         pkt2Send->AddPacketTag(priotag);
//         pkt2Send->AddPacketTag(pktMetadataTag);

//         NS_LOG_INFO(this->GetTypeId() << ": Generated a packet with priority " << priority);
//     }

//     int byteSent = m_socket->Send(pkt2Send);

//     if (static_cast<uint32_t>(byteSent) == m_pktSize)
//     {
//         m_unsentPacket = nullptr;
//         ++m_numPktSent;
//     }
//     else
//     {
//         NS_LOG_WARN("Unable to send packet; caching for later attempt. Bytes sent: "
//                     << byteSent << " Bytes; Packet size: " << m_pktSize << "Bytes");
//     }
//     ScheduleNextTx();
// }

} // namespace ns3
