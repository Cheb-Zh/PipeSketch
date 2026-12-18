

/*
 * Chengbo Zhou 15.09.2025
 */

#include "sorted-queue-disc.h"

#include "ns3/drop-tail-queue.h"
#include "ns3/log.h"
#include "ns3/object-factory.h"
#include "ns3/packet-metadata-tag.h"
#include "ns3/priority-tag.h"
#include "ns3/simulator.h"

#include <cstdint>
#include <iterator>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("SortedQueueDisc");

NS_OBJECT_ENSURE_REGISTERED(SortedQueueDisc);

TypeId
SortedQueueDisc::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::SortedQueueDisc")
            .SetParent<QueueDisc>()
            .SetGroupName("TrafficControl")
            .AddConstructor<SortedQueueDisc>()
            .AddAttribute("MaxSize",
                          "The max queue size",
                          QueueSizeValue(QueueSize("10p")),
                          MakeQueueSizeAccessor(&QueueDisc::SetMaxSize, &QueueDisc::GetMaxSize),
                          MakeQueueSizeChecker());
    return tid;
}

// Although SortedQueueDisc does not have an internal queue, we still use
// QueueDiscSizePolicy::SINGLE_INTERNAL_QUEUE, as QueueDisc::m_maxSize is set to the
// given queue size in the default case.
SortedQueueDisc::SortedQueueDisc()
    : QueueDisc(QueueDiscSizePolicy::SINGLE_INTERNAL_QUEUE)
{
    NS_LOG_FUNCTION(this);
}

SortedQueueDisc::~SortedQueueDisc()
{
    NS_LOG_FUNCTION(this);
}

bool
SortedQueueDisc::DoEnqueue(Ptr<QueueDiscItem> item)
{
    NS_LOG_FUNCTION(this << item);

    // MLOG("At time " << Simulator::Now() << ": " << this << " current size: " <<
    // m_sortedSet.size()
    //                 << " MAX_SIZE = " << m_nQueues);

    bool enqueued = false;

    // get packet priority. If the arrived packet does not has a PriorityTag, set this packet with
    // the highest priority (value 0)
    uint32_t pktCurPrio = 0;
    PriorityTag priorityTag;
    if (item->GetPacket()->PeekPacketTag(priorityTag))
    {
        uint32_t pktPrioTmp = priorityTag.GetPriority();
        if (pktPrioTmp == 0)
        {
            // priority == 0 indicates a packet from background traffic, set the priority to the
            // maximum for sorting
            pktCurPrio = UINT32_MAX;
        }
        else
        {
            pktCurPrio = pktPrioTmp;
        }
    }

    // check buffer size
    if (m_sortedSet.size() >= m_nQueues)
    {
        auto lastItem = std::prev(m_sortedSet.end());
        if (pktCurPrio > lastItem->pktPrio)
        {
            DropBeforeEnqueue(item, LIMIT_EXCEEDED_DROP);
            NS_LOG_LOGIC(
                "Queue full -- dropping the arrived packet, as it has the lowest priority");
            // MLOG("Queue full -- dropping the arrived packet, as it has the lowest priority");
            return false;
        }

        NS_LOG_LOGIC("Queue full -- dropping the packet with the lowest priority in the queue");
        // MLOG("Queue full -- dropping the packet with the lowest priority in the queue");
        Ptr<InternalQueue> targetQueue = GetInternalQueue(lastItem->queueId);
        Ptr<QueueDiscItem> pktToDrop = targetQueue->Dequeue();
        DropAfterDequeue(pktToDrop, LIMIT_EXCEEDED_DROP);
        enqueued = targetQueue->Enqueue(item);

        NS_LOG_LOGIC("At time " << Simulator::Now() << ": " << this << " Queue "
                                << lastItem->queueId << " enqueued a packet " << item
                                << " with priority " << pktCurPrio);
    }
    else
    {
        uint32_t queueIdToEnqueue = m_freeQueueIds.front();
        m_freeQueueIds.pop();

        SortedItem sortedItem;
        sortedItem.pktPrio = pktCurPrio;
        sortedItem.queueId = queueIdToEnqueue;

        m_sortedSet.insert(sortedItem);
        enqueued = GetInternalQueue(queueIdToEnqueue)->Enqueue(item);

        NS_LOG_LOGIC("At time " << Simulator::Now() << ": " << this << " Queue " << queueIdToEnqueue
                                << " enqueued a packet " << item << " with priority "
                                << pktCurPrio);
    }

    // add menqueue metadata if a packet carries PacketMetadataTag
    PacketMetadataTag pktMetadataTag;
    if (item->GetPacket()->PeekPacketTag(pktMetadataTag))
    {
        pktMetadataTag.SetEnqTimestamp(Simulator::Now().GetNanoSeconds());
        item->GetPacket()->ReplacePacketTag(pktMetadataTag);
    }

    return enqueued;
}

Ptr<QueueDiscItem>
SortedQueueDisc::DoDequeue()
{
    NS_LOG_FUNCTION(this);

    if (m_sortedSet.empty())
    {
        NS_LOG_LOGIC("Queue empty");
        return nullptr;
    }
    else
    {
        uint32_t targetQueueId = m_sortedSet.begin()->queueId;
        // if ((GetInternalQueue(targetQueueId)->Peek()->GetSize() > 1000) && (m_sortedSet.size() <
        // 4))
        // {
        //     MLOG("At time " << Simulator::Now() << ": " << this
        //                     << " m_sortedSet = " << m_sortedSet.size());
        //     MLOG("At time " << Simulator::Now() << ": " << this
        //                     << " m_freeQueueIds = " << m_freeQueueIds.size());
        //     return nullptr;
        // }
        Ptr<QueueDiscItem> item = GetInternalQueue(targetQueueId)->Dequeue();

        NS_LOG_LOGIC("At time " << Simulator::Now() << ": " << this << " Queue " << targetQueueId
                                << " dequeued a packet " << item << " with priority "
                                << m_sortedSet.begin()->pktPrio);

        m_sortedSet.erase(m_sortedSet.begin());
        m_freeQueueIds.push(targetQueueId);

        // update dequeue metadata if a packet carries PacketMetadataTag
        PacketMetadataTag pktMetadataTag;
        if (item->GetPacket()->PeekPacketTag(pktMetadataTag))
        {
            pktMetadataTag.SetDeqTimestamp(Simulator::Now().GetNanoSeconds());
            item->GetPacket()->ReplacePacketTag(pktMetadataTag);
        }
        return item;
    }
}

Ptr<const QueueDiscItem>
SortedQueueDisc::DoPeek()
{
    NS_LOG_FUNCTION(this);

    if (m_sortedSet.empty())
    {
        NS_LOG_LOGIC("Queue empty");
        return nullptr;
    }
    else
    {
        uint32_t targetQueueId = m_sortedSet.begin()->queueId;
        return GetInternalQueue(targetQueueId)->Peek();
    }
}

bool
SortedQueueDisc::CheckConfig()
{
    NS_LOG_FUNCTION(this);
    if (GetNQueueDiscClasses() > 0)
    {
        NS_LOG_ERROR("SortedQueueDisc cannot have classes");
        return false;
    }

    if (GetNPacketFilters() > 0)
    {
        NS_LOG_ERROR("SortedQueueDisc needs no packet filter");
        return false;
    }

    NS_ABORT_MSG_IF(GetMaxSize().GetUnit() != QueueSizeUnit::PACKETS,
                    "SortedQueueDisc: Please use QueueSizeUnit::PACKETS for queue size unit.");

    // create queues. Each has 1 packet for queue size
    m_nQueues = GetMaxSize().GetValue();
    if (GetNInternalQueues() == 0)
    {
        for (uint32_t i = 0; i < m_nQueues; ++i)
        {
            AddInternalQueue(CreateObjectWithAttributes<DropTailQueue<QueueDiscItem>>(
                "MaxSize",
                QueueSizeValue(QueueSize("1p"))));
            m_freeQueueIds.push(i);
        }
    }
    return true;
}

void
SortedQueueDisc::InitializeParams()
{
    NS_LOG_FUNCTION(this);
}

} // namespace ns3
