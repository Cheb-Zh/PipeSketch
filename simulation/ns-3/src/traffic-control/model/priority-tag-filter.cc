
/*
 * Chengbo Zhou 29.06.2025
 */

#include "priority-tag-filter.h"

#include "packet-filter.h"

#include "ns3/abort.h"
#include "ns3/packet.h"
#include "ns3/priority-tag.h"
#include "ns3/queue-item.h"
#include "ns3/uinteger.h"

#include <cstdint>

namespace ns3
{
NS_LOG_COMPONENT_DEFINE("PriorityTagFilter");

NS_OBJECT_ENSURE_REGISTERED(PriorityTagFilter);

TypeId
PriorityTagFilter::GetTypeId()
{
    static TypeId tid = TypeId("ns3::PriorityTagFilter")
                            .SetParent<PacketFilter>()
                            .SetGroupName("TrafficControl")
                            .AddConstructor<PriorityTagFilter>()
                            .AddAttribute("NumQueues",
                                          "The number of queues",
                                          UintegerValue(0),
                                          MakeUintegerAccessor(&PriorityTagFilter::SetNumQueues,
                                                               &PriorityTagFilter::GetNumQueues),
                                          MakeUintegerChecker<uint32_t>(1));

    return tid;
}

PriorityTagFilter::PriorityTagFilter()
{
    NS_LOG_FUNCTION(this);
}

PriorityTagFilter::PriorityTagFilter(uint32_t numQueues)
{
    NS_LOG_FUNCTION(this);
    NS_ABORT_MSG_IF(numQueues < 1, "The number of queue must be at least 1.");
    m_numQueues = numQueues;
}

PriorityTagFilter::~PriorityTagFilter()
{
    NS_LOG_FUNCTION(this);
}

void
PriorityTagFilter::DoDispose()
{
    m_queueBounds.clear();
    Object::DoDispose();
}

void
PriorityTagFilter::SetNumQueues(uint32_t numQueues)
{
    NS_LOG_FUNCTION(this << numQueues);
    m_numQueues = numQueues;
    m_queueBounds.resize(numQueues);
}

uint32_t
PriorityTagFilter::GetNumQueues() const
{
    NS_LOG_FUNCTION(this);
    return m_numQueues;
}

bool
PriorityTagFilter::CheckProtocol(Ptr<QueueDiscItem> item) const
{
    NS_LOG_FUNCTION(this << item);
    PriorityTag priorityTag;
    return item->GetPacket()->PeekPacketTag(priorityTag);
}

int32_t
PriorityTagFilter::DoClassify(Ptr<QueueDiscItem> item) const
{
    NS_LOG_FUNCTION(this << item);
    NS_ABORT_MSG_IF(m_numQueues < 1,
                    "The number of queue must be at least 1. Please call GetNumQueues() to "
                    "initialize the value.");

    return 0;
}

} // namespace ns3