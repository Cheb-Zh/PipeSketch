/*
 * Author: Chengbo Zhou
 * Data: 2026.06.17
 */

#include "random-priority-random-distribution-source.h"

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

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>

#define MLOG(msg) std::cout << msg << std::endl

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("RandomPriorityRandomDistributionSource");

NS_OBJECT_ENSURE_REGISTERED(RandomPriorityRandomDistributionSource);

TypeId
RandomPriorityRandomDistributionSource::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::RandomPriorityRandomDistributionSource")
            .SetParent<SourceApplication>()
            .SetGroupName("Application")
            .AddConstructor<RandomPriorityRandomDistributionSource>()
            .AddAttribute("Protocol",
                          "The type of protocol is used",
                          TypeIdValue(UdpSocketFactory::GetTypeId()),
                          MakeTypeIdAccessor(&RandomPriorityRandomDistributionSource::m_SocketTid),
                          MakeTypeIdChecker())
            .AddAttribute("DataRate",
                          "The average rate for generating packets",
                          DataRateValue(DataRate("5Mbps")),
                          MakeDataRateAccessor(&RandomPriorityRandomDistributionSource::m_avgRate),
                          MakeDataRateChecker())
            .AddAttribute("PacketSize",
                          "The size (in Bytes) of packets sent",
                          UintegerValue(512),
                          MakeUintegerAccessor(&RandomPriorityRandomDistributionSource::m_pktSize),
                          MakeUintegerChecker<uint32_t>(64))
            .AddAttribute(
                "MinPriority",
                "Minimum priority that a packet carries",
                UintegerValue(0),
                MakeUintegerAccessor(&RandomPriorityRandomDistributionSource::m_minPriority),
                MakeUintegerChecker<uint32_t>())
            .AddAttribute(
                "MaxPriority",
                "Maximum priority that a packet carries",
                UintegerValue(1000),
                MakeUintegerAccessor(&RandomPriorityRandomDistributionSource::m_maxPriority),
                MakeUintegerChecker<uint32_t>(1))
            .AddAttribute("IstDistribution",
                          "A RandomVariableStream used to pick the packet IST (Inter-send Time)",
                          StringValue("ns3::ConstantRandomVariable[Constant=1.0]"),
                          MakePointerAccessor(&RandomPriorityRandomDistributionSource::m_rngIst),
                          MakePointerChecker<RandomVariableStream>())
            .AddAttribute(
                "PrioRngSwitchProb",
                "Probability for changing the priority distribution for each packet",
                DoubleValue(0.001),
                MakeDoubleAccessor(&RandomPriorityRandomDistributionSource::m_prioDistSwitchProb),
                MakeDoubleChecker<double>())
            .AddAttribute(
                "StreamBaseId",
                "Base stream ID for the random number generators used in this class.",
                IntegerValue(10),
                MakeIntegerAccessor(&RandomPriorityRandomDistributionSource::m_streamBaseId),
                MakeIntegerChecker<int64_t>(1))

        ;
    return tid;
}

RandomPriorityRandomDistributionSource::RandomPriorityRandomDistributionSource()
    : m_socket(nullptr),
      m_unsentPacket(nullptr),
      m_numPktSent(0),
      m_numPktSentDist(0)
{
}

RandomPriorityRandomDistributionSource::~RandomPriorityRandomDistributionSource()
{
    NS_LOG_FUNCTION(this);
}

Ptr<Socket>
RandomPriorityRandomDistributionSource::GetSocket() const
{
    NS_LOG_FUNCTION(this);
    return m_socket;
};

int64_t
RandomPriorityRandomDistributionSource::AssignStreams(int64_t stream)
{
    NS_LOG_FUNCTION(this << stream);
    auto currentStream = stream;
    m_prioSwitchControlRng->SetStream(currentStream++);
    m_prioSwitchIndexRng->SetStream(currentStream++);

    m_uniformRng->SetStream(currentStream++);

    m_normalRng->SetStream(currentStream++);
    m_normalMeanRng->SetStream(currentStream++);
    m_normalVarRng->SetStream(currentStream++);

    m_exponRng->SetStream(currentStream++);
    m_exponRng->SetStream(currentStream++);
    currentStream += Application::AssignStreams(currentStream);
    return (currentStream - stream);
}

void
RandomPriorityRandomDistributionSource::DoDispose()
{
    NS_LOG_FUNCTION(this);
    m_socket = nullptr;
    m_unsentPacket = nullptr;
    Application::DoDispose();
}

void
RandomPriorityRandomDistributionSource::StartApplication()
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
    // initialize all rngs
    InitRngs();

    // Ensure no pending event
    CancelEvents();
    ScheduleNextTx();
    NS_LOG_DEBUG(this->GetTypeId() << ": starts sending pakcets...");
}

void
RandomPriorityRandomDistributionSource::StopApplication()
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
RandomPriorityRandomDistributionSource::InitRngs()
{
    // Rng: control switching the priority distribution
    m_prioSwitchControlRng = CreateObject<UniformRandomVariable>();
    m_prioSwitchControlRng->SetAttribute("Min", DoubleValue(0));
    m_prioSwitchControlRng->SetAttribute("Max", DoubleValue(1));

    // Rng: index the next choosen distribution
    m_prioSwitchIndexRng = CreateObject<UniformRandomVariable>();
    m_prioSwitchIndexRng->SetAttribute("Min", DoubleValue(0));
    m_prioSwitchIndexRng->SetAttribute("Max", DoubleValue(2));

    // Rng: uniform priority distribution
    m_uniformRng = CreateObject<UniformRandomVariable>();
    m_uniformRng->SetAttribute("Min", DoubleValue(m_minPriority));
    m_uniformRng->SetAttribute("Max", DoubleValue(m_maxPriority));

    // Rng: normal priority distribution
    m_normalRng = CreateObject<NormalRandomVariable>();
    double normalMeanBase = (m_maxPriority - m_minPriority) / 2;
    double normalMeanRange =
        (m_maxPriority - m_minPriority) *
        0.8; // restrict that 80% of the priority range can be used as the mean value.
    double normalStdMin =
        0.3 * normalMeanBase / 3; // Set this minimum standard derivation so that the random values
                                  // are drawn approximately from 30% of the the value domain
    double normalStdMax =
        0.9 * normalMeanBase / 3; // Set this maximum standard derivation so that the random values
                                  // are drawn approximately from 90% of the the value domain

    m_normalMeanRng = CreateObject<UniformRandomVariable>();
    m_normalMeanRng->SetAttribute("Min", DoubleValue(normalMeanBase - normalMeanRange / 2));
    m_normalMeanRng->SetAttribute("Max", DoubleValue(normalMeanBase + normalMeanRange / 2));
    m_normalVarRng = CreateObject<UniformRandomVariable>();
    m_normalVarRng->SetAttribute("Min", DoubleValue(std::pow(normalStdMin, 2)));
    m_normalVarRng->SetAttribute("Max", DoubleValue(std::pow(normalStdMax, 2)));

    // Rng: exponential priority distribution
    m_exponRng = CreateObject<ExponentialRandomVariable>();
    m_exponMeanRng = CreateObject<UniformRandomVariable>();
    m_exponMeanRng->SetAttribute("Min", DoubleValue(100));
    m_exponMeanRng->SetAttribute("Max", DoubleValue(200));

    // start the distribution with uniform
    m_curPrioRng = m_uniformRng;
    // Assign the stream IDs to all Rngs
    AssignStreams(m_streamBaseId);
}

void
RandomPriorityRandomDistributionSource::CancelEvents()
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
RandomPriorityRandomDistributionSource::ScheduleNextTx()
{
    NS_LOG_FUNCTION(this);
    // get the random Inter-send Time in second
    Time rndNextTime(m_rngIst->GetValue());
    m_sendEvent =
        Simulator::Schedule(rndNextTime, &RandomPriorityRandomDistributionSource::SendPacket, this);
    NS_LOG_DEBUG(this->GetTypeId() << ": Scheduled a packet after " << rndNextTime);
}

void
RandomPriorityRandomDistributionSource::SendPacket()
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

    NS_LOG_DEBUG(this->GetTypeId() << ": Generated a packet with priority " << priority);

    m_socket->Send(pkt2Send);
    ++m_numPktSent;
    ScheduleNextTx();
}

uint32_t
RandomPriorityRandomDistributionSource::GetPktPriority()
{
    NS_LOG_FUNCTION(this);

    if (m_prioSwitchControlRng->GetValue() < m_prioDistSwitchProb)
    {
        UpdatePrioDistribution();
        NS_LOG_INFO("RandomPriorityRandomDistributionSource: "
                    << m_numPktSentDist << " packets are sent under this priority distribution.");
        m_numPktSentDist = 0;
    }
    m_numPktSentDist++;
    return GetValidPriority();
}

void
RandomPriorityRandomDistributionSource::UpdatePrioDistribution()
{
    NS_LOG_FUNCTION(this);

    switch (m_prioSwitchIndexRng->GetInteger())
    {
    case 0: {
        // uniform distribution
        m_curPrioRng = m_uniformRng;
        NS_LOG_INFO("RandomPriorityRandomDistributionSource: Switched to uniform distribution.");
        break;
    }
    case 1: {
        // normal distribution
        double normalMean = m_normalMeanRng->GetValue();
        double normalVar = m_normalVarRng->GetValue();
        m_normalRng->SetAttribute("Mean", DoubleValue(normalMean));
        m_normalRng->SetAttribute("Variance", DoubleValue(normalVar));
        m_curPrioRng = m_normalRng;
        NS_LOG_INFO("RandomPriorityRandomDistributionSource: Switched to normal distribution. Mean="
                    << normalMean << " Var=" << normalVar);
        break;
    }
    case 2: {
        // exponential distribution
        double exponMean = m_exponMeanRng->GetValue();
        m_exponRng->SetAttribute("Mean", DoubleValue(exponMean));
        m_curPrioRng = m_exponRng;
        NS_LOG_INFO(
            "RandomPriorityRandomDistributionSource: Switched to exponential distribution. Mean="
            << exponMean);
        break;
    }
    default: {
        StopApplication();
        break;
    }
    }
}

uint32_t
RandomPriorityRandomDistributionSource::GetValidPriority()
{
    NS_LOG_FUNCTION(this);

    while (true)
    {
        uint32_t val = m_curPrioRng->GetInteger();
        if ((val >= m_minPriority) && (val <= m_maxPriority))
        {
            return val;
        }
    }
}

} // namespace ns3
