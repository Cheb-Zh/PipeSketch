/*
 * Author: Chengbo Zhou
 * Data: 2026.06.01
 */

#include "approx-prio-queue-disc.h"

#include "ns3/drop-tail-queue.h"
#include "ns3/log.h"
#include "ns3/object-factory.h"
#include "ns3/packet-metadata-tag.h"
#include "ns3/priority-tag.h"
#include "ns3/queue-disc.h"
#include "ns3/simulator.h"
#include "ns3/string.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <numeric>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("ApproxPrioQueueDisc");
NS_OBJECT_ENSURE_REGISTERED(ApproxPrioQueueDisc);

TypeId
ApproxPrioQueueDisc::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::ApproxPrioQueueDisc")
            .SetParent<QueueDisc>()
            .SetGroupName("TrafficControl")
            .AddAttribute("MaxSize",
                          "The maximum buffer size for an egress port.",
                          QueueSizeValue(QueueSize("100p")),
                          MakeQueueSizeAccessor(&QueueDisc::SetMaxSize, &QueueDisc::GetMaxSize),
                          MakeQueueSizeChecker())
            .AddAttribute("NumQueues",
                          "The number of queues",
                          UintegerValue(8),
                          MakeUintegerAccessor(&ApproxPrioQueueDisc::SetNumQueues,
                                               &ApproxPrioQueueDisc::GetNumQueues),
                          MakeUintegerChecker<uint32_t>(1))
            .AddAttribute("BesteffortQueue",
                          "Set the lowest-priority queue for the best-effor traffic.",
                          BooleanValue(false),
                          MakeBooleanAccessor(&ApproxPrioQueueDisc::m_besteffortQueue),
                          MakeBooleanChecker())
            .AddAttribute(
                "SharedBufferRatio",
                "Shared-buffer ratio in the range [0,1]. For example, a value of 0.3 indicates "
                "that 30% of the total buffer is shared among all queues, while the remaining 70% "
                "is equally divided among the queues as dedicated buffer space. The default ratio "
                "is 0, so there is no shared-buffer pool.",
                DoubleValue(0),
                MakeDoubleAccessor(&ApproxPrioQueueDisc::m_sharedBufferRatio),
                MakeDoubleChecker<double>())
            .AddAttribute("CollectInversions",
                          "True for collecting scheduling rank inversion statistics.",
                          BooleanValue(false),
                          MakeBooleanAccessor(&ApproxPrioQueueDisc::m_collectInversions),
                          MakeBooleanChecker())
            .AddTraceSource("PacketMetadata",
                            "Read the packet metadata.",
                            MakeTraceSourceAccessor(&ApproxPrioQueueDisc::m_tracePacketMetadata),
                            "ns3::QueueDiscItem::TracedCallback");
    return tid;
}

ApproxPrioQueueDisc::ApproxPrioQueueDisc()
    : QueueDisc(QueueDiscSizePolicy::MULTIPLE_QUEUES)
{
    NS_LOG_FUNCTION(this);
}

ApproxPrioQueueDisc::~ApproxPrioQueueDisc()
{
    NS_LOG_FUNCTION(this);
}

uint32_t
ApproxPrioQueueDisc::GetNumQueues() const
{
    return m_numQueues;
}

void
ApproxPrioQueueDisc::SetNumQueues(uint32_t numQueues)
{
    m_numQueues = numQueues;
}

void
ApproxPrioQueueDisc::PrintQueueBounds()
{
    std::ostringstream outputSs;
    outputSs << "(";
    uint32_t preLastQid = m_numPrioQueues - 1;
    for (std::size_t qid = 0; qid < preLastQid; ++qid)
    {
        outputSs << m_queueBounds.at(qid) << ", ";
    }
    outputSs << m_queueBounds.at(preLastQid) << ")";
    MLOG(outputSs.str());
}

void
ApproxPrioQueueDisc::PrintUpdateIndexQueue()
{
    std::ostringstream outputSsNum;
    std::ostringstream outputSsPerc;
    outputSsNum << "";
    outputSsPerc << "";
    uint32_t sum = std::accumulate(m_updateIndexQueue.begin(), m_updateIndexQueue.end(), 0);
    uint32_t preLastQid = m_numPrioQueues - 1;
    for (std::size_t qid = 0; qid < preLastQid; ++qid)
    {
        uint32_t numTmp = m_updateIndexQueue.at(qid);
        outputSsNum << numTmp << ",";
        outputSsPerc << (double)numTmp / sum << ",";
    }
    outputSsNum << m_updateIndexQueue.at(preLastQid) << "";
    outputSsPerc << (double)m_updateIndexQueue.at(preLastQid) / sum << "";
    MLOG(outputSsNum.str());
    MLOG(outputSsPerc.str());
}

void
ApproxPrioQueueDisc::DoDispose()
{
    NS_LOG_FUNCTION(this);
    QueueDisc::DoDispose();
}

uint32_t
ApproxPrioQueueDisc::GetQueueBound(uint32_t qid)
{
    return m_queueBounds.at(qid);
}

void
ApproxPrioQueueDisc::SetQueueBound(uint32_t qid, uint32_t newBound)
{
    m_queueBounds.at(qid) = newBound;
}

void
ApproxPrioQueueDisc::SetQueueBoundWithDiff(uint32_t qid, int32_t boundDiff)
{
    m_queueBounds.at(qid) += boundDiff;
}

uint32_t
ApproxPrioQueueDisc::IncrementUpdateIndexPort()
{
    return ++m_updateIndexPort;
}

uint32_t
ApproxPrioQueueDisc::IncrementUpdateIndexQueue(uint32_t qid)
{
    return ++m_updateIndexQueue.at(qid);
}

bool
ApproxPrioQueueDisc::DoEnqueue(Ptr<QueueDiscItem> item)
{
    NS_LOG_FUNCTION(this << item);
    // Queue 0 has the highest priority
    // extract packet priority tag
    PriorityTag priorityTag;
    uint32_t pktPriority = 0;
    uint32_t queueId = 0;
    if (item->GetPacket()->PeekPacketTag(priorityTag))
    {
        pktPriority = priorityTag.GetPriority();
        if (pktPriority == 0)
        {
            // priority=0 indicates that the packet is background traffic and should be enqueued
            // into the lowest priority queue.
            queueId = m_numQueues - 1;
        }
        else
        {
            for (int i = (m_numPrioQueues - 1); i >= 0; --i)
            {
                if (pktPriority >= m_queueBounds.at(i))
                {
                    queueId = i;
                    break;
                }
            }
            // update queue bounds according to the given algorithm. This function must be called
            // before packet drop (Consider in hardware switch, packet drop can not be known in the
            // ingress pipeline because buffer is full).
            UpdateQueueBounds(pktPriority, queueId);
        }
        NS_LOG_INFO("ApproxPrioQueueDisc:DoEnqueue: Packet enqueued in queue "
                    << queueId << " with size: " << item->GetPacket()->GetSize() << " and priority "
                    << pktPriority);
    }
    else
    {
        NS_LOG_INFO("ApproxPrioQueueDisc:DoEnqueue: Didn't extract priority tag in the arrived "
                    "packet. Use queue "
                    << 0 << " for enqueuing.");
    }

    Ptr<QueueDisc> queueDisc = GetQueueDiscClass(queueId)->GetQueueDisc();
    // drop packet is the queue buffer limit is exceeded.
    if ((queueDisc->GetCurrentSize() + item).GetValue() > m_perQueueMaxSize.GetValue())
    {
        NS_LOG_INFO((m_sharedBufferCurSize + item).GetValue());
        if ((m_sharedBufferCurSize + item).GetValue() <= m_sharedBufferMaxSize.GetValue())
        {
            m_sharedBufferCurSize = m_sharedBufferCurSize + item;
        }
        else
        {
            NS_LOG_INFO("ApproxPrioQueueDisc::DoEnqueue: Reach the queue buffer limit, the packet "
                        "is dropped.");
            DropBeforeEnqueue(item, "Reach the queue buffer limit, the packet is dropped");
            return false;
        }
    }

    if (m_collectInversions)
    {
        // store enqueue metadata
        PacketMetadataTag pktMetadataTag;
        uint32_t queueBoundNext = 0;
        uint32_t updateIndexNext = 0;
        if (queueId < m_numPrioQueues - 1)
        {
            queueBoundNext = m_queueBounds.at(queueId + 1);
            updateIndexNext = m_updateIndexQueue.at(queueId + 1);
        }

        if (item->GetPacket()->PeekPacketTag(pktMetadataTag))
        {
            pktMetadataTag.SetEnqueueMetadata(Simulator::Now().GetNanoSeconds(),
                                              queueId,
                                              queueDisc->GetNPackets(),
                                              GetStats().nTotalDroppedPackets,
                                              m_queueBounds.at(queueId),
                                              queueBoundNext);
            pktMetadataTag.SetUpdateMetadata(m_updateIndexPort,
                                             m_updateIndexQueue.at(queueId),
                                             updateIndexNext);
            item->GetPacket()->ReplacePacketTag(pktMetadataTag);
        }

        // push the packet priority to the queue, and push the value of 0 for inversions
        m_wndPrioritiesInQueue.at(queueId).push_back(pktPriority);
        m_wndNInversions.at(queueId).push_back(0);
        m_wndInversions.at(queueId).push_back(0);
    }

    return queueDisc->Enqueue(item);
}

Ptr<QueueDiscItem>
ApproxPrioQueueDisc::DoDequeue()
{
    NS_LOG_FUNCTION(this);
    // Queue 0 has the highest priority
    Ptr<QueueDisc> queueDisc;
    Ptr<QueueDiscItem> item;

    for (std::size_t queueId = 0; queueId < m_numQueues; ++queueId)
    {
        queueDisc = GetQueueDiscClass(queueId)->GetQueueDisc();
        NS_LOG_LOGIC("Queue size " << queueId << ": " << queueDisc->GetCurrentSize());
        if ((item = queueDisc->Dequeue()))
        {
            if (m_collectInversions)
            {
                uint32_t pktPrio = m_wndPrioritiesInQueue.at(queueId).front();
                uint32_t nInversions = m_wndNInversions.at(queueId).front();
                uint32_t inversions = m_wndInversions.at(queueId).front();
                m_wndPrioritiesInQueue.at(queueId).pop_front();
                m_wndNInversions.at(queueId).pop_front();
                m_wndInversions.at(queueId).pop_front();

                UpdateInversionsWindows(pktPrio);

                // store dequeue metadata
                PacketMetadataTag pktMetadataTag;
                if (item->GetPacket()->PeekPacketTag(pktMetadataTag))
                {
                    pktMetadataTag.SetDequeueMetadata(Simulator::Now().GetNanoSeconds(),
                                                      queueDisc->GetNPackets(),
                                                      nInversions,
                                                      inversions);
                    item->GetPacket()->ReplacePacketTag(pktMetadataTag);
                    m_tracePacketMetadata(item);
                }
            }

            // update the current size of the shared-buffer pool, when the queue used for deueuing
            // has a size >= m_perQueueMaxSize which indicates the shared-buffer pool was used for
            // enqueuing this packet
            if (queueDisc->GetCurrentSize().GetValue() >= m_perQueueMaxSize.GetValue())
            {
                m_sharedBufferCurSize = m_sharedBufferCurSize - item;
                NS_LOG_INFO("Dequeue: current m_sharedBufferCurSize = "
                            << m_sharedBufferCurSize << "; current size of queue " << queueId
                            << " = " << queueDisc->GetCurrentSize());
            }

            NS_LOG_INFO(this << "ApproxPrioQueueDisc::DoDequeue: Packet is sent.");
            return item;
        }
    }
    NS_LOG_INFO(this << "DoDequeue: Queues are empty. No packet is sent out.");
    return item;
}

Ptr<const QueueDiscItem>
ApproxPrioQueueDisc::DoPeek()
{
    NS_LOG_FUNCTION(this);

    // Queue 0 has the highest priority
    Ptr<const QueueDiscItem> item;

    for (std::size_t i = 0; i < m_numQueues; ++i)
    {
        if ((item = GetQueueDiscClass(i)->GetQueueDisc()->Peek()))
        {
            NS_LOG_INFO(this << "Peeked from queue " << i << ": " << item);
            NS_LOG_INFO(this << "Number of packets in queue " << i << ": "
                             << GetQueueDiscClass(i)->GetQueueDisc()->GetNPackets());
            return item;
        }
    }
    NS_LOG_INFO(this << "Queues are empty");
    return item;
}

bool
ApproxPrioQueueDisc::CheckConfig()
{
    NS_LOG_FUNCTION(this);

    if (m_numQueues < 1)
    {
        NS_LOG_ERROR("ApproxPrioQueueDisc should have at least a single queue.");
        return false;
    }

    if (GetNInternalQueues() > 0)
    {
        NS_LOG_ERROR("ApproxPrioQueueDisc cannot have internal queues.");
        return false;
    }

    // buffer initialization
    m_sharedBufferMaxSize =
        QueueSize(GetMaxSize().GetUnit(),
                  static_cast<uint32_t>(GetMaxSize().GetValue() * m_sharedBufferRatio));
    m_sharedBufferCurSize = QueueSize(QueueSizeUnit::PACKETS, 0);
    m_perQueueMaxSize =
        QueueSize(GetMaxSize().GetUnit(),
                  static_cast<uint32_t>(
                      (GetMaxSize().GetValue() - m_sharedBufferMaxSize.GetValue()) / m_numQueues));
    // initialize the child queue disciplines of simple FIFO queues.
    ObjectFactory factory;
    factory.SetTypeId("ns3::FifoQueueDisc");
    // Set the queue size higher than m_perQueueMaxSize to avoid dropping packets when
    // m_perQueueMaxSize is reached, while there is still buffer space in the shared-buffer
    // pool.
    factory.Set("MaxSize", QueueSizeValue(GetMaxSize()));
    for (uint32_t i = 0; i < m_numQueues; i++)
    {
        Ptr<QueueDisc> qd = factory.Create<QueueDisc>();
        qd->Initialize();
        Ptr<QueueDiscClass> c = CreateObject<QueueDiscClass>();
        c->SetQueueDisc(qd);
        AddQueueDiscClass(c);
    }

    // set the number of queues used for approximating priority queuing.
    m_numPrioQueues = m_besteffortQueue ? (m_numQueues - 1) : m_numQueues;
    // initialize queue bounds
    m_queueBounds = std::vector<uint32_t>(m_numPrioQueues, 0);
    InitializeOthers();

    // intialize variables for collecting statistics
    m_updateIndexPort = 0;
    m_updateIndexQueue.resize(m_numPrioQueues, 0);
    m_wndNInversions.resize(m_numPrioQueues, std::deque<uint32_t>());
    m_wndInversions.resize(m_numPrioQueues, std::deque<uint32_t>());
    m_wndPrioritiesInQueue.resize(m_numPrioQueues, std::deque<uint32_t>());

    return true;
}

void
ApproxPrioQueueDisc::InitializeParams()
{
    NS_LOG_FUNCTION(this);
}

void
ApproxPrioQueueDisc::InitializeOthers()
{
}

void
ApproxPrioQueueDisc::UpdateInversionsWindows(uint32_t pktPriority)
{
    for (std::size_t queueId = 0; queueId < m_numPrioQueues; ++queueId)
    {
        std::deque<uint32_t>& tmpWndNInversions = m_wndNInversions.at(queueId);
        std::deque<uint32_t>& tmpWndInversions = m_wndInversions.at(queueId);
        std::deque<uint32_t>& tmpWndPrioritiesInQueue = m_wndPrioritiesInQueue.at(queueId);

        for (std::size_t i = 0; i < tmpWndPrioritiesInQueue.size(); ++i)
        {
            uint32_t tmpRank = tmpWndPrioritiesInQueue.at(i);
            if (tmpRank < pktPriority)
            {
                tmpWndNInversions.at(i)++;
                tmpWndInversions.at(i) += pktPriority - tmpRank;
            }
        }
    }
}

} // namespace ns3