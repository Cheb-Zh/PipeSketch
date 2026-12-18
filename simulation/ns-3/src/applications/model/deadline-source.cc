/**
 * Author: Chengbo Zhou
 * Data: 2026.07.18
 */

#include "deadline-source.h"

#include "deadline-sink.h"

#include "ns3/boolean.h"
#include "ns3/log.h"
#include "ns3/node.h"
#include "ns3/nstime.h"
#include "ns3/packet.h"
#include "ns3/priority-tag.h"
#include "ns3/simulator.h"
#include "ns3/socket-factory.h"
#include "ns3/socket.h"
#include "ns3/tcp-socket-base.h"
#include "ns3/tcp-socket-factory.h"
#include "ns3/trace-source-accessor.h"
#include "ns3/uinteger.h"

#include <algorithm>
#include <cstdint>
#include <sys/types.h>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("DeadlineSource");

NS_OBJECT_ENSURE_REGISTERED(DeadlineSource);

TypeId
DeadlineSource::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::DeadlineSource")
            .SetParent<SourceApplication>()
            .SetGroupName("Applications")
            .AddConstructor<DeadlineSource>()
            .AddAttribute("FlowId",
                          "Flow identifier",
                          UintegerValue(0),
                          MakeUintegerAccessor(&DeadlineSource::m_flowId),
                          MakeUintegerChecker<uint32_t>(0))
            .AddAttribute("FlowCreationTs",
                          "Flow creation timestamp",
                          UintegerValue(0),
                          MakeUintegerAccessor(&DeadlineSource::m_flowCreationTsNs),
                          MakeUintegerChecker<uint32_t>(0))
            .AddAttribute("SendSize",
                          "The amount of data to send each time.",
                          UintegerValue(512),
                          MakeUintegerAccessor(&DeadlineSource::m_sendSize),
                          MakeUintegerChecker<uint32_t>(1))
            .AddAttribute("MaxBytes",
                          "The total number of bytes to send. "
                          "Once these bytes are sent, "
                          "no data  is sent again. The value zero means "
                          "that there is no limit.",
                          UintegerValue(0),
                          MakeUintegerAccessor(&DeadlineSource::m_maxBytes),
                          MakeUintegerChecker<uint64_t>())
            .AddAttribute("PerFlowTag",
                          "True: tag packet priority with the flow deadline, instead of the "
                          "remaining slack time to the deadline.",
                          BooleanValue(false),
                          MakeBooleanAccessor(&DeadlineSource::m_perFlowTag),
                          MakeBooleanChecker())
            .AddAttribute(
                "FlowDeadline",
                "Relative deadline (i.e., slack time) in nanoseconds of the flow to complete.",
                UintegerValue(0),
                MakeUintegerAccessor(&DeadlineSource::m_flowDeadline),
                MakeUintegerChecker<uint32_t>())
            .AddAttribute("Protocol",
                          "The type of protocol to use.",
                          TypeIdValue(TcpSocketFactory::GetTypeId()),
                          MakeTypeIdAccessor(&DeadlineSource::m_tid),
                          MakeTypeIdChecker())
            .AddAttribute("EnableSeqTsSizeHeader",
                          "Add SeqTsSizeHeader to each packet",
                          BooleanValue(false),
                          MakeBooleanAccessor(&DeadlineSource::m_enableSeqTsSizeHeader),
                          MakeBooleanChecker())
            .AddTraceSource("Tx",
                            "A new packet is sent",
                            MakeTraceSourceAccessor(&DeadlineSource::m_txTrace),
                            "ns3::Packet::TracedCallback")
            .AddTraceSource("TxWithSeqTsSize",
                            "A new packet is created with SeqTsSizeHeader",
                            MakeTraceSourceAccessor(&DeadlineSource::m_txTraceWithSeqTsSize),
                            "ns3::PacketSink::SeqTsSizeCallback")
            .AddTraceSource("TcpRetransmission",
                            "The TCP socket retransmitted a packet",
                            MakeTraceSourceAccessor(&DeadlineSource::m_retransmissionTrace),
                            "ns3::TcpSocketBase::RetransmissionCallback");

    return tid;
}

DeadlineSource::DeadlineSource()
    : m_socket(nullptr),
      m_connected(false),
      m_totBytes(0),
      m_unsentPacket(nullptr),
      m_flowStartTsNs(0)
{
    NS_LOG_FUNCTION(this);
}

DeadlineSource::~DeadlineSource()
{
    NS_LOG_FUNCTION(this);
}

void
DeadlineSource::SetMaxBytes(uint64_t maxBytes)
{
    NS_LOG_FUNCTION(this << maxBytes);
    m_maxBytes = maxBytes;
}

Ptr<Socket>
DeadlineSource::GetSocket() const
{
    NS_LOG_FUNCTION(this);
    return m_socket;
}

void
DeadlineSource::DoDispose()
{
    NS_LOG_FUNCTION(this);

    m_socket = nullptr;
    m_unsentPacket = nullptr;
    // chain up
    Application::DoDispose();
}

// Application Methods
void
DeadlineSource::StartApplication() // Called at time specified by Start
{
    NS_LOG_FUNCTION(this);
    Address from;

    // std::cout << "DeadlineSource: at " << Simulator::Now() << ", start deadline souce" <<
    // std::endl;

    // Create the socket if not already
    if (!m_socket)
    {
        m_socket = Socket::CreateSocket(GetNode(), m_tid);
        int ret = -1;

        // Fatal error if socket type is not NS3_SOCK_STREAM or NS3_SOCK_SEQPACKET
        if (m_socket->GetSocketType() != Socket::NS3_SOCK_STREAM &&
            m_socket->GetSocketType() != Socket::NS3_SOCK_SEQPACKET)
        {
            NS_FATAL_ERROR("Using BulkSend with an incompatible socket type. "
                           "BulkSend requires SOCK_STREAM or SOCK_SEQPACKET. "
                           "In other words, use TCP instead of UDP.");
        }

        NS_ABORT_MSG_IF(m_peer.IsInvalid(), "'Remote' attribute not properly set");

        if (!m_local.IsInvalid())
        {
            NS_ABORT_MSG_IF((Inet6SocketAddress::IsMatchingType(m_peer) &&
                             InetSocketAddress::IsMatchingType(m_local)) ||
                                (InetSocketAddress::IsMatchingType(m_peer) &&
                                 Inet6SocketAddress::IsMatchingType(m_local)),
                            "Incompatible peer and local address IP version");
            ret = m_socket->Bind(m_local);
        }
        else
        {
            if (Inet6SocketAddress::IsMatchingType(m_peer))
            {
                ret = m_socket->Bind6();
            }
            else if (InetSocketAddress::IsMatchingType(m_peer))
            {
                ret = m_socket->Bind();
            }
        }

        if (ret == -1)
        {
            NS_FATAL_ERROR("Failed to bind socket");
        }

        if (InetSocketAddress::IsMatchingType(m_peer))
        {
            m_socket->SetIpTos(m_tos); // Affects only IPv4 sockets.
        }
        m_socket->Connect(m_peer);
        m_socket->ShutdownRecv();
        m_socket->SetConnectCallback(MakeCallback(&DeadlineSource::ConnectionSucceeded, this),
                                     MakeCallback(&DeadlineSource::ConnectionFailed, this));
        m_socket->SetSendCallback(MakeCallback(&DeadlineSource::DataSend, this));
        NS_LOG_INFO(m_connected);
        Ptr<TcpSocketBase> tcpSocket = DynamicCast<TcpSocketBase>(m_socket);
        if (tcpSocket)
        {
            tcpSocket->TraceConnectWithoutContext(
                "Retransmission",
                MakeCallback(&DeadlineSource::PacketRetransmitted, this));
        }
    }
    if (m_connected)
    {
        m_socket->GetSockName(from);
        SendData(from, m_peer);
    }
}

void
DeadlineSource::StopApplication() // Called at time specified by Stop
{
    NS_LOG_FUNCTION(this);

    if (m_socket)
    {
        m_socket->Close();
        m_connected = false;
    }
    else
    {
        NS_LOG_WARN("DeadlineSource found null socket to close in StopApplication");
    }
}

// Private helpers
void
DeadlineSource::SendData(const Address& from, const Address& to)
{
    NS_LOG_FUNCTION(this);

    while (m_maxBytes == 0 || m_totBytes < m_maxBytes)
    { // Time to send more

        // uint64_t to allow the comparison later.
        // the result is in a uint32_t range anyway, because
        // m_sendSize is uint32_t.
        uint64_t toSend = m_sendSize;
        // Make sure we don't send too many
        if (m_maxBytes > 0)
        {
            toSend = std::min(toSend, m_maxBytes - m_totBytes);
        }

        NS_LOG_LOGIC("sending packet at " << Simulator::Now());

        Ptr<Packet> packet;
        if (m_unsentPacket)
        {
            packet = m_unsentPacket;
            toSend = packet->GetSize();
        }
        else if (m_enableSeqTsSizeHeader)
        {
            SeqTsSizeHeader header;
            header.SetSeq(m_seq++);
            header.SetSize(toSend);
            NS_ABORT_IF(toSend < header.GetSerializedSize());
            packet = Create<Packet>(toSend - header.GetSerializedSize());
            // Trace before adding header, for consistency with PacketSink
            m_txTraceWithSeqTsSize(packet, from, to, header);
            packet->AddHeader(header);
        }
        else
        {
            packet = Create<Packet>(toSend);

            // add the priority tag
            uint32_t priority = 0;
            if (m_perFlowTag)
            {
                priority = m_flowDeadline;
            }
            else
            {
                // set priority to 0 if m_flowSlackTime is negative. Note that priority == 0
                // indicates no priority. So this packet is treated as a background traffic for
                // traffic scheduling.
                m_flowSlackTime =
                    m_flowDeadline - (Simulator::Now().GetNanoSeconds() - m_flowStartTsNs);
                priority = std::max(0, m_flowSlackTime);
            }
            PriorityTag prioTag(priority);
            prioTag.SetFlowId(m_flowId);
            prioTag.SetFlowSize(m_maxBytes);
            prioTag.SetflowCreationTsNs(m_flowCreationTsNs);
            prioTag.SetflowStartTsNs(m_flowStartTsNs);
            // MLOG("Source: " << m_flowStartTsNs);
            packet->AddPacketTag(prioTag);
            packet->AddByteTag(prioTag);
        }

        int actual = m_socket->Send(packet);
        if ((unsigned)actual == toSend)
        {
            m_totBytes += actual;
            m_txTrace(packet);
            m_unsentPacket = nullptr;
        }
        else if (actual == -1)
        {
            // We exit this loop when actual < toSend as the send side
            // buffer is full. The "DataSent" callback will pop when
            // some buffer space has freed up.
            NS_LOG_DEBUG("Unable to send packet; caching for later attempt");
            m_unsentPacket = packet;
            break;
        }
        else if (actual > 0 && (unsigned)actual < toSend)
        {
            // A Linux socket (non-blocking, such as in DCE) may return
            // a quantity less than the packet size.  Split the packet
            // into two, trace the sent packet, save the unsent packet
            NS_LOG_DEBUG("Packet size: " << packet->GetSize() << "; sent: " << actual
                                         << "; fragment saved: " << toSend - (unsigned)actual);
            Ptr<Packet> sent = packet->CreateFragment(0, actual);
            Ptr<Packet> unsent = packet->CreateFragment(actual, (toSend - (unsigned)actual));
            m_totBytes += actual;
            m_txTrace(sent);
            m_unsentPacket = unsent;
            break;
        }
        else
        {
            NS_FATAL_ERROR("Unexpected return value from m_socket->Send ()");
        }
    }
    // Check if time to close (all sent)
    if (m_totBytes == m_maxBytes && m_connected)
    {
        m_socket->Close();
        m_connected = false;
    }
}

void
DeadlineSource::ConnectionSucceeded(Ptr<Socket> socket)
{
    NS_LOG_FUNCTION(this << socket);
    NS_LOG_LOGIC("DeadlineSource Connection succeeded");
    m_connected = true;
    Address from;
    Address to;
    socket->GetSockName(from);
    socket->GetPeerName(to);
    m_flowStartTsNs =
        static_cast<uint64_t>(Simulator::Now().GetNanoSeconds()); // set the flow start timestamp
    SendData(from, to);
}

void
DeadlineSource::ConnectionFailed(Ptr<Socket> socket)
{
    NS_LOG_FUNCTION(this << socket);
    NS_LOG_LOGIC("DeadlineSource, Connection Failed");
}

void
DeadlineSource::DataSend(Ptr<Socket> socket, uint32_t)
{
    NS_LOG_FUNCTION(this);

    if (m_connected)
    { // Only send new data if the connection has completed
        Address from;
        Address to;
        socket->GetSockName(from);
        socket->GetPeerName(to);
        SendData(from, to);
    }
}

void
DeadlineSource::PacketRetransmitted(Ptr<const Packet> p,
                                    const TcpHeader& header,
                                    const Address& localAddr,
                                    const Address& peerAddr,
                                    Ptr<const TcpSocketBase> socket)
{
    NS_LOG_FUNCTION(this << p << header << localAddr << peerAddr << socket);
    m_retransmissionTrace(p, header, localAddr, peerAddr, socket);
}

} // Namespace ns3
