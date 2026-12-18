

/*
 * Chengbo Zhou 14.08.2025
 */

#include "random-priority-application-multi-prio.h"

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

#include <cstddef>
#include <cstdint>
#include <iostream>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("RandomPriorityApplicationMultiPrio");

NS_OBJECT_ENSURE_REGISTERED(RandomPriorityApplicationMultiPrio);

TypeId
RandomPriorityApplicationMultiPrio::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::RandomPriorityApplicationMultiPrio")
            .SetParent<SourceApplication>()
            .SetGroupName("Application")
            .AddConstructor<RandomPriorityApplicationMultiPrio>()
            .AddAttribute("DataRate",
                          "The average rate for generating packets",
                          DataRateValue(DataRate("5Mbps")),
                          MakeDataRateAccessor(&RandomPriorityApplicationMultiPrio::m_avgRate),
                          MakeDataRateChecker())
            .AddAttribute("PacketSize",
                          "The size (in Bytes) of packets sent",
                          UintegerValue(512),
                          MakeUintegerAccessor(&RandomPriorityApplicationMultiPrio::m_pktSize),
                          MakeUintegerChecker<uint32_t>(64))
            .AddAttribute("Protocol",
                          "The type of protocol is used",
                          TypeIdValue(UdpSocketFactory::GetTypeId()),
                          MakeTypeIdAccessor(&RandomPriorityApplicationMultiPrio::m_SocketTid),
                          MakeTypeIdChecker())
            .AddAttribute(
                "PrioRngSwitchStep",
                "Step for switching priority RNG (in number of packets)",
                UintegerValue(100000),
                MakeUintegerAccessor(&RandomPriorityApplicationMultiPrio::m_prioRngSwitchStep),
                MakeUintegerChecker<uint32_t>())
            .AddAttribute("IstDistribution",
                          "A RandomVariableStream used to pick the packet IST (Inter-send Time)",
                          StringValue("ns3::ConstantRandomVariable[Constant=1.0]"),
                          MakePointerAccessor(&RandomPriorityApplicationMultiPrio::m_rngIst),
                          MakePointerChecker<RandomVariableStream>())
            .AddAttribute("MinPriority",
                          "Minimum priority that a packet carries",
                          UintegerValue(0),
                          MakeUintegerAccessor(&RandomPriorityApplicationMultiPrio::m_minPriority),
                          MakeUintegerChecker<uint32_t>())
            .AddAttribute("MaxPriority",
                          "Maximum priority that a packet carries",
                          UintegerValue(100),
                          MakeUintegerAccessor(&RandomPriorityApplicationMultiPrio::m_maxPriority),
                          MakeUintegerChecker<uint32_t>(1));
    return tid;
}

RandomPriorityApplicationMultiPrio::RandomPriorityApplicationMultiPrio()
    : m_socket(nullptr),
      m_unsentPacket(nullptr),
      m_numPktSent(0)
{
}

RandomPriorityApplicationMultiPrio::~RandomPriorityApplicationMultiPrio()
{
    NS_LOG_FUNCTION(this);
}

Ptr<Socket>
RandomPriorityApplicationMultiPrio::GetSocket() const
{
    NS_LOG_FUNCTION(this);
    return m_socket;
};

int64_t
RandomPriorityApplicationMultiPrio::AssignStreams(int64_t stream)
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
RandomPriorityApplicationMultiPrio::DoDispose()
{
    NS_LOG_FUNCTION(this);
    m_socket = nullptr;
    m_unsentPacket = nullptr;
    Application::DoDispose();
}

void
RandomPriorityApplicationMultiPrio::InitPrioRngs()
{
    m_rngIndex = 0;
    m_bimodelState = true;

    double normalDistMean = static_cast<double>(m_maxPriority - m_minPriority + 1) / 2;
    double normalBimodelDistMean = 800;
    double normalDistVariance = normalDistMean * normalDistMean / 80;
    double exponDistMean = 0.0;

    // uniform
    m_uniformRng = CreateObject<UniformRandomVariable>();
    m_uniformRng->SetAttribute("Min", DoubleValue(m_minPriority));
    m_uniformRng->SetAttribute("Max", DoubleValue(m_maxPriority));

    // normal
    m_normalRng = CreateObject<NormalRandomVariable>();
    m_normalRng->SetAttribute("Mean", DoubleValue(normalDistMean));
    m_normalRng->SetAttribute("Variance", DoubleValue(normalDistVariance));

    // normal - bimodel
    m_normalBimodelRng = CreateObject<NormalRandomVariable>();
    m_normalBimodelRng->SetAttribute("Mean", DoubleValue(normalBimodelDistMean));
    m_normalBimodelRng->SetAttribute("Variance", DoubleValue(normalDistVariance));

    // expon
    m_exponRng = CreateObject<ExponentialRandomVariable>();
    exponDistMean = 100.0;
    m_exponRng->SetAttribute("Mean", DoubleValue(exponDistMean));
}

void
RandomPriorityApplicationMultiPrio::StartApplication()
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

    InitPrioRngs();
}

void
RandomPriorityApplicationMultiPrio::StopApplication()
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
RandomPriorityApplicationMultiPrio::CancelEvents()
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
RandomPriorityApplicationMultiPrio::ScheduleNextTx()
{
    NS_LOG_FUNCTION(this);
    // get the random Inter-send Time in second
    Time rndNextTime(m_rngIst->GetValue());
    m_sendEvent =
        Simulator::Schedule(rndNextTime, &RandomPriorityApplicationMultiPrio::SendPacket, this);
    NS_LOG_INFO(this->GetTypeId() << ": Scheduled a packet after " << rndNextTime);
}

uint32_t
RandomPriorityApplicationMultiPrio::GetPktPriority()
{
    uint32_t pktPrio = 0;
    switch (m_rngIndex)
    {
    case 0:
        pktPrio = m_uniformRng->GetInteger();
        break;
    case 1:
        pktPrio = m_normalRng->GetInteger();
        break;
    case 2:
        if (m_bimodelState)
        {
            pktPrio = m_normalBimodelRng->GetInteger();
        }
        else
        {
            pktPrio = m_exponRng->GetInteger();
        }
        m_bimodelState = !m_bimodelState;
        break;
    case 3:
        pktPrio = m_exponRng->GetInteger();
        break;
    default:
        StopApplication();
    }
    return pktPrio;
}

void
RandomPriorityApplicationMultiPrio::SendPacket()
{
    NS_LOG_FUNCTION(this);

    NS_ASSERT(m_sendEvent.IsExpired());

    // get the index of the priority RNG
    m_rngIndex = m_numPktSent / m_prioRngSwitchStep;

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
