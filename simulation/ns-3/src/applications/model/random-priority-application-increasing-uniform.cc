

/*
 * Chengbo Zhou 14.08.2025
 */

#include "random-priority-application-increasing-uniform.h"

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

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("RandomPriorityApplicationIncreasingUniform");

NS_OBJECT_ENSURE_REGISTERED(RandomPriorityApplicationIncreasingUniform);

TypeId
RandomPriorityApplicationIncreasingUniform::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::RandomPriorityApplicationIncreasingUniform")
            .SetParent<SourceApplication>()
            .SetGroupName("Application")
            .AddConstructor<RandomPriorityApplicationIncreasingUniform>()
            .AddAttribute(
                "DataRate",
                "The average rate for generating packets",
                DataRateValue(DataRate("5Mbps")),
                MakeDataRateAccessor(&RandomPriorityApplicationIncreasingUniform::m_avgRate),
                MakeDataRateChecker())
            .AddAttribute(
                "PacketSize",
                "The size (in Bytes) of packets sent",
                UintegerValue(512),
                MakeUintegerAccessor(&RandomPriorityApplicationIncreasingUniform::m_pktSize),
                MakeUintegerChecker<uint32_t>(64))
            .AddAttribute(
                "Protocol",
                "The type of protocol is used",
                TypeIdValue(UdpSocketFactory::GetTypeId()),
                MakeTypeIdAccessor(&RandomPriorityApplicationIncreasingUniform::m_SocketTid),
                MakeTypeIdChecker())
            .AddAttribute(
                "IstDistribution",
                "A RandomVariableStream used to pick the packet IST (Inter-send Time)",
                StringValue("ns3::ConstantRandomVariable[Constant=1.0]"),
                MakePointerAccessor(&RandomPriorityApplicationIncreasingUniform::m_rngIst),
                MakePointerChecker<RandomVariableStream>())
            .AddAttribute("MinPriorityFirst",
                          "Minimum priority of the first uniform distribution",
                          UintegerValue(1),
                          MakeUintegerAccessor(
                              &RandomPriorityApplicationIncreasingUniform::m_minPriorityFirst),
                          MakeUintegerChecker<uint32_t>())
            .AddAttribute("MaxPriorityFirst",
                          "Maximum priority of the first uniform distribution",
                          UintegerValue(100),
                          MakeUintegerAccessor(
                              &RandomPriorityApplicationIncreasingUniform::m_maxPriorityFirst),
                          MakeUintegerChecker<uint32_t>(1))
            .AddAttribute("MinPrioritySecond",
                          "Minimum priority of the second uniform distribution",
                          UintegerValue(500),
                          MakeUintegerAccessor(
                              &RandomPriorityApplicationIncreasingUniform::m_minPrioritySecond),
                          MakeUintegerChecker<uint32_t>())
            .AddAttribute("MaxPrioritySecond",
                          "Maximum priority of the second uniform distribution",
                          UintegerValue(600),
                          MakeUintegerAccessor(
                              &RandomPriorityApplicationIncreasingUniform::m_maxPrioritySecond),
                          MakeUintegerChecker<uint32_t>(1))
            .AddAttribute(
                "TimeOffset",
                "Offset subtracted from the current simulation time to compute elapsed time for "
                "priority generation.",
                TimeValue(Seconds(0)),
                MakeTimeAccessor(&RandomPriorityApplicationIncreasingUniform::m_timeOffset),
                MakeTimeChecker())
            .AddAttribute(
                "SimDuration",
                "Duration of the simulation",
                TimeValue(Seconds(0)),
                MakeTimeAccessor(&RandomPriorityApplicationIncreasingUniform::m_simDuration),
                MakeTimeChecker())

        ;
    return tid;
}

RandomPriorityApplicationIncreasingUniform::RandomPriorityApplicationIncreasingUniform()
    : m_socket(nullptr),
      m_unsentPacket(nullptr),
      m_numPktSent(0)
{
}

RandomPriorityApplicationIncreasingUniform::~RandomPriorityApplicationIncreasingUniform()
{
    NS_LOG_FUNCTION(this);
}

Ptr<Socket>
RandomPriorityApplicationIncreasingUniform::GetSocket() const
{
    NS_LOG_FUNCTION(this);
    return m_socket;
};

int64_t
RandomPriorityApplicationIncreasingUniform::AssignStreams(int64_t stream)
{
    NS_LOG_FUNCTION(this << stream);
    auto currentStream = stream;
    // m_rngPriority->SetStream(currentStream++);
    // m_rngIst->SetStream(currentStream++);
    // currentStream += Application::AssignStreams(currentStream);
    NS_LOG_ERROR("AssignStreams is called");
    return (currentStream - stream);
}

void
RandomPriorityApplicationIncreasingUniform::DoDispose()
{
    NS_LOG_FUNCTION(this);
    m_socket = nullptr;
    m_unsentPacket = nullptr;
    Application::DoDispose();
}

void
RandomPriorityApplicationIncreasingUniform::InitPrioRngs()
{
    // first uniform distribution
    m_uniformRngFirst = CreateObject<UniformRandomVariable>();
    m_uniformRngFirst->SetAttribute("Min", DoubleValue(m_minPriorityFirst));
    m_uniformRngFirst->SetAttribute("Max", DoubleValue(m_maxPriorityFirst));

    // second uniform distribution
    m_uniformRngSecond = CreateObject<UniformRandomVariable>();
    m_uniformRngSecond->SetAttribute("Min", DoubleValue(m_minPrioritySecond));
    m_uniformRngSecond->SetAttribute("Max", DoubleValue(m_maxPrioritySecond));
}

void
RandomPriorityApplicationIncreasingUniform::StartApplication()
{
    NS_LOG_FUNCTION(this);

    // Store the time parameters in nanoseconds before scheduling packet generation.
    m_timeOffsetInt = m_timeOffset.GetNanoSeconds();
    m_simDurationInt = m_simDuration.GetNanoSeconds();
    NS_ABORT_MSG_IF(m_simDurationInt <= 0,
                    "SimDuration must be positive and at least one nanosecond.");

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

    InitPrioRngs();
}

void
RandomPriorityApplicationIncreasingUniform::StopApplication()
{
    NS_LOG_FUNCTION(this);
    CancelEvents();
    if (m_socket)
    {
        m_socket->Close();
    }
    else
    {
        NS_LOG_WARN(this->GetTypeId() << "; found null socket to close in StopApplication");
    }
}

void
RandomPriorityApplicationIncreasingUniform::CancelEvents()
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
RandomPriorityApplicationIncreasingUniform::ScheduleNextTx()
{
    NS_LOG_FUNCTION(this);
    // get the random Inter-send Time in second
    Time rndNextTime(m_rngIst->GetValue());
    m_sendEvent = Simulator::Schedule(rndNextTime,
                                      &RandomPriorityApplicationIncreasingUniform::SendPacket,
                                      this);
    NS_LOG_INFO(this->GetTypeId() << ": Scheduled a packet after " << rndNextTime);
}

uint32_t
RandomPriorityApplicationIncreasingUniform::GetPktPriority()
{
    int64_t timeElapsed = Simulator::Now().GetNanoSeconds() - m_timeOffsetInt;
    const double progress =
        std::clamp(static_cast<double>(timeElapsed) / m_simDurationInt, 0.0, 1.0);
    uint32_t pktPrio = static_cast<uint32_t>((1.0 - progress) * m_uniformRngFirst->GetInteger() +
                                             progress * m_uniformRngSecond->GetInteger());
    // pktPrio += Simulator::Now().GetNanoSeconds();
    return pktPrio;
}

void
RandomPriorityApplicationIncreasingUniform::SendPacket()
{
    NS_LOG_FUNCTION(this);

    NS_ASSERT(m_sendEvent.IsExpired());

    // create a packet with priority tag
    Ptr<Packet> pkt2Send = Create<Packet>(m_pktSize);
    uint32_t priority = GetPktPriority();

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

} // namespace ns3
