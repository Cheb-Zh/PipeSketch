
/*
 * Chengbo Zhou 29.06.2025
 */

#include "priority-tag.h"

#include "ns3/log.h"

#include <cstdint>

namespace ns3
{
NS_OBJECT_ENSURE_REGISTERED(PriorityTag);
NS_LOG_COMPONENT_DEFINE("PriorityTag");

TypeId
PriorityTag::GetTypeId()
{
    static TypeId tid = TypeId("ns3::PriorityTag")
                            .SetParent<Tag>()
                            .SetGroupName("Network")
                            .AddConstructor<PriorityTag>();
    return tid;
}

PriorityTag::PriorityTag()
    : m_priority(0),
      m_flowId(0),
      m_flowSize(0),
      m_flowStartTsNs(0),
      m_flowCreationTsNs(0)
{
    NS_LOG_FUNCTION(this);
}

PriorityTag::PriorityTag(uint32_t priority)
    : m_priority(priority),
      m_flowId(0),
      m_flowSize(0),
      m_flowStartTsNs(0),
      m_flowCreationTsNs(0)
{
    NS_LOG_FUNCTION(this);
}

PriorityTag::~PriorityTag()
{
    NS_LOG_FUNCTION(this);
}

void
PriorityTag::SetPriority(uint32_t priority)
{
    NS_LOG_FUNCTION(this << priority);
    m_priority = priority;
}

void
PriorityTag::SetFlowId(uint64_t flowId)
{
    NS_LOG_FUNCTION(this << flowId);
    m_flowId = flowId;
}

void
PriorityTag::SetFlowSize(uint64_t flowSize)
{
    NS_LOG_FUNCTION(this << flowSize);
    m_flowSize = flowSize;
}

void
PriorityTag::SetflowStartTsNs(uint64_t flowStartTsNs)
{
    NS_LOG_FUNCTION(this << flowStartTsNs);
    m_flowStartTsNs = flowStartTsNs;
}

void
PriorityTag::SetflowCreationTsNs(uint64_t flowCreationTsNs)
{
    NS_LOG_FUNCTION(this << flowCreationTsNs);
    m_flowCreationTsNs = flowCreationTsNs;
}

uint32_t
PriorityTag::GetPriority() const
{
    NS_LOG_FUNCTION(this);
    return m_priority;
};

uint64_t
PriorityTag::GetflowId() const
{
    NS_LOG_FUNCTION(this);
    return m_flowId;
};

uint64_t
PriorityTag::GetflowSize() const
{
    NS_LOG_FUNCTION(this);
    return m_flowSize;
};

uint64_t
PriorityTag::GetflowStartTsNs() const
{
    NS_LOG_FUNCTION(this);
    return m_flowStartTsNs;
};

uint64_t
PriorityTag::GetflowCreationTsNs() const
{
    NS_LOG_FUNCTION(this);
    return m_flowCreationTsNs;
};

TypeId
PriorityTag::GetInstanceTypeId() const
{
    NS_LOG_FUNCTION(this);
    return GetTypeId();
}

uint32_t
PriorityTag::GetSerializedSize() const
{
    NS_LOG_FUNCTION(this);
    uint32_t totalSize = sizeof(uint32_t) + sizeof(uint64_t) * 4;
    return totalSize;
}

void
PriorityTag::Serialize(TagBuffer i) const
{
    NS_LOG_FUNCTION(this << &i);
    i.WriteU32(m_priority);
    i.WriteU64(m_flowId);
    i.WriteU64(m_flowSize);
    i.WriteU64(m_flowStartTsNs);
    i.WriteU64(m_flowCreationTsNs);
}

void
PriorityTag::Deserialize(TagBuffer i)
{
    NS_LOG_FUNCTION(this << &i);
    m_priority = i.ReadU32();
    m_flowId = i.ReadU64();
    m_flowSize = i.ReadU64();
    m_flowStartTsNs = i.ReadU64();
    m_flowCreationTsNs = i.ReadU64();
}

void
PriorityTag::Print(std::ostream& os) const
{
    NS_LOG_FUNCTION(this << &os);
    os << "Priority = " << m_priority;
}
} // namespace ns3
