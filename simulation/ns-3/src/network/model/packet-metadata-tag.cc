
#include "packet-metadata-tag.h"

#include <sstream>

namespace ns3
{
NS_OBJECT_ENSURE_REGISTERED(PacketMetadataTag);
NS_LOG_COMPONENT_DEFINE("PacketMetadataTag");

TypeId
PacketMetadataTag::GetTypeId()
{
    static TypeId tid = TypeId("ns3::PacketMetadataTag")
                            .SetParent<Tag>()
                            .SetGroupName("Network")
                            .AddConstructor<PacketMetadataTag>();
    return tid;
}

PacketMetadataTag::PacketMetadataTag()
    : m_creationTimestamp(0),
      m_creationPriority(0),
      m_creationPktIndex(0),
      m_enqTimestamp(0),
      m_enqQueueId(0),
      m_enqQueueDepth(0),
      m_enqNPktDrop(0),
      m_enqQueueBound(0),
      m_deqTimestamp(0),
      m_deqQueueDepth(0),
      m_deqNInversion(0),
      m_deqInversions(0),
      m_updateIndexPort(0),
      m_updateIndexThis(0),
      m_updateIndexNext(0)
{
    NS_LOG_FUNCTION(this);
    // RegisterGetterFuncs();
}

PacketMetadataTag::~PacketMetadataTag()
{
    NS_LOG_FUNCTION(this);
}

std::vector<std::pair<std::string, std::function<std::any()>>>
PacketMetadataTag::GetFuncs() const
{
    return m_getterFuncs;
}

void
PacketMetadataTag::AppendCsvEntry(std::ostringstream& oss) const
{
    oss << m_creationTimestamp << "," << m_creationPriority << "," << m_creationPktIndex << ","
        << m_enqTimestamp << "," << m_enqQueueId << "," << m_enqQueueDepth << "," << m_enqNPktDrop
        << "," << m_enqQueueBound << "," << m_enqQueueBoundNext << "," << m_deqTimestamp << ","
        << m_deqQueueDepth << "," << m_deqNInversion << "," << m_deqInversions << ","
        << m_updateIndexPort << "," << m_updateIndexThis << "," << m_updateIndexNext << "\n";
}

/****************** compo setter and getter ******************/
void
PacketMetadataTag::SetCreationMetadata(uint64_t creationTimestamp,
                                       uint64_t creationPriority,
                                       uint64_t creationPktIndex)
{
    NS_LOG_FUNCTION(this << creationTimestamp << creationPriority);
    m_creationTimestamp = creationTimestamp;
    m_creationPriority = creationPriority;
    m_creationPktIndex = creationPktIndex;
}

void
PacketMetadataTag::SetEnqueueMetadata(uint64_t enqTimestamp,
                                      uint32_t enqQueueId,
                                      uint32_t enqQueueDepth,
                                      uint32_t enqNPktDrop,
                                      uint32_t enqQueueBound,
                                      uint32_t enqQueueBoundNext)

{
    NS_LOG_FUNCTION(this << enqTimestamp << enqQueueDepth << enqQueueId << enqQueueBound);

    m_enqTimestamp = enqTimestamp;
    m_enqQueueId = enqQueueId;
    m_enqQueueDepth = enqQueueDepth;
    m_enqNPktDrop = enqNPktDrop;
    m_enqQueueBound = enqQueueBound;
    m_enqQueueBoundNext = enqQueueBoundNext;
}

void
PacketMetadataTag::SetDequeueMetadata(uint64_t deqTimestamp,
                                      uint32_t deqQueueDepth,
                                      uint32_t deqNInversion,
                                      uint64_t deqInversions)
{
    NS_LOG_FUNCTION(this << deqTimestamp << deqQueueDepth);
    m_deqTimestamp = deqTimestamp;
    m_deqQueueDepth = deqQueueDepth;
    m_deqNInversion = deqNInversion;
    m_deqInversions = deqInversions;
}

void
PacketMetadataTag::SetUpdateMetadata(uint32_t updateIndexPort,
                                     uint32_t updateIndexThis,
                                     uint32_t updateIndexNext)
{
    NS_LOG_FUNCTION(this << m_updateIndexPort << m_updateIndexThis << m_updateIndexNext);
    m_updateIndexPort = updateIndexPort;
    m_updateIndexThis = updateIndexThis;
    m_updateIndexNext = updateIndexNext;
}

/****************** Setter and Getter for creation metadata ******************/
void
PacketMetadataTag::SetCreationTimestamp(uint64_t creationTimestamp)
{
    NS_LOG_FUNCTION(this << creationTimestamp);
    m_creationTimestamp = creationTimestamp;
}

void
PacketMetadataTag::SetCreationPriority(uint32_t creationPriority)
{
    NS_LOG_FUNCTION(this << creationPriority);
    m_creationPriority = creationPriority;
}

void
PacketMetadataTag::SetCreationPktIndex(uint64_t creationPktIndex)
{
    NS_LOG_FUNCTION(this << creationPktIndex);
    m_creationPktIndex = creationPktIndex;
}

uint64_t
PacketMetadataTag::GetCreationTimestamp() const
{
    NS_LOG_FUNCTION(this);
    return m_creationTimestamp;
}

uint32_t
PacketMetadataTag::GetCreationPriority() const
{
    NS_LOG_FUNCTION(this);
    return m_creationPriority;
}

uint64_t
PacketMetadataTag::GetCreationPktIndex() const
{
    NS_LOG_FUNCTION(this);
    return m_creationPktIndex;
}

/****************** Setter and Getter for enqueue metadata ******************/
void
PacketMetadataTag::SetEnqTimestamp(uint64_t enqTimestamp)
{
    NS_LOG_FUNCTION(this << enqTimestamp);
    m_enqTimestamp = enqTimestamp;
}

void
PacketMetadataTag::SetEnqQueueId(uint32_t enqQueueId)
{
    NS_LOG_FUNCTION(this << enqQueueId);
    m_enqQueueId = enqQueueId;
}

void
PacketMetadataTag::SetEnqQueueDepth(uint32_t enqQueueDepth)
{
    NS_LOG_FUNCTION(this << enqQueueDepth);
    m_enqQueueDepth = enqQueueDepth;
}

void
PacketMetadataTag::SetEnqNPktDrop(uint32_t enqNPktDrop)
{
    NS_LOG_FUNCTION(this << enqNPktDrop);
    m_enqNPktDrop = enqNPktDrop;
}

void
PacketMetadataTag::SetEnqQueueBound(uint32_t enqQueueBound)
{
    NS_LOG_FUNCTION(this << enqQueueBound);
    m_enqQueueBound = enqQueueBound;
}

uint64_t
PacketMetadataTag::GetEnqTimestamp() const
{
    NS_LOG_FUNCTION(this);
    return m_enqTimestamp;
}

uint32_t
PacketMetadataTag::GetEnqQueueId() const
{
    NS_LOG_FUNCTION(this);
    return m_enqQueueId;
}

uint32_t
PacketMetadataTag::GetEnqQueueDepth() const
{
    NS_LOG_FUNCTION(this);
    return m_enqQueueDepth;
}

uint32_t
PacketMetadataTag::GetEnqNPktDrop() const
{
    NS_LOG_FUNCTION(this);
    return m_enqNPktDrop;
}

uint32_t
PacketMetadataTag::GetEnqQueueBound() const
{
    NS_LOG_FUNCTION(this);
    return m_enqQueueBound;
}

/****************** Setter and Getter for dequeue metadata ******************/
void
PacketMetadataTag::SetDeqTimestamp(uint64_t deqTimestamp)
{
    NS_LOG_FUNCTION(this << deqTimestamp);
    m_deqTimestamp = deqTimestamp;
}

void
PacketMetadataTag::SetDeqQueueDepth(uint32_t deqQueueDepth)
{
    NS_LOG_FUNCTION(this << deqQueueDepth);
    m_deqQueueDepth = deqQueueDepth;
}

uint64_t
PacketMetadataTag::GetDeqTimestamp() const
{
    NS_LOG_FUNCTION(this);
    return m_deqTimestamp;
}

uint32_t
PacketMetadataTag::GetDeqQueueDepth() const
{
    NS_LOG_FUNCTION(this);
    return m_deqQueueDepth;
}

/****************** Setter and Getter for update metadata ******************/
// void
// PacketMetadataTag::SetUpdateInversion(double updateInversion)
// {
//     NS_LOG_FUNCTION(this << updateInversion);
//     m_updateInversion = updateInversion;
// }

// void
// PacketMetadataTag::SetUpdateThreshold(uint32_t updateThreshold)
// {
//     NS_LOG_FUNCTION(this << updateThreshold);
//     m_updateThreshold = updateThreshold;
// }

// void
// PacketMetadataTag::SetUpdateTrue(uint16_t updateTrue)
// {
//     NS_LOG_FUNCTION(this << updateTrue);
//     m_updateTrue = updateTrue;
// }

void
PacketMetadataTag::SetUpdateIndexPort(uint32_t updateIndexPort)
{
    NS_LOG_FUNCTION(this << updateIndexPort);
}

void
PacketMetadataTag::SetUpdateIndexThis(uint32_t updateIndexThis)
{
    NS_LOG_FUNCTION(this << updateIndexThis);
    m_updateIndexThis = updateIndexThis;
}

void
PacketMetadataTag::SetUpdateIndexNext(uint32_t updateIndexNext)
{
    NS_LOG_FUNCTION(this << updateIndexNext);
    m_updateIndexNext = updateIndexNext;
}

uint32_t
PacketMetadataTag::GetUpdateIndexPort() const
{
    NS_LOG_FUNCTION(this);
    return m_updateIndexPort;
}

uint32_t
PacketMetadataTag::GetUpdateIndexThis() const
{
    NS_LOG_FUNCTION(this);
    return m_updateIndexThis;
}

uint32_t
PacketMetadataTag::GetUpdateIndexNext() const
{
    NS_LOG_FUNCTION(this);
    return m_updateIndexNext;
}

// double
// PacketMetadataTag::GetUpdateInversion() const
// {
//     NS_LOG_FUNCTION(this);
//     return m_updateInversion;
// }

// uint32_t
// PacketMetadataTag::GetUpdateThreshold() const
// {
//     NS_LOG_FUNCTION(this);
//     return m_updateThreshold;
// }

// uint16_t
// PacketMetadataTag::GetUpdateTrue() const
// {
//     NS_LOG_FUNCTION(this);
//     return m_updateTrue;
// }

// override functions
TypeId
PacketMetadataTag::GetInstanceTypeId() const
{
    NS_LOG_FUNCTION(this);
    return GetTypeId();
}

uint32_t
PacketMetadataTag::GetSerializedSize() const
{
    NS_LOG_FUNCTION(this);

    uint32_t creationMetadataSize = sizeof(uint64_t) * 2 + sizeof(uint32_t);
    uint32_t enqueueMetadataSize = sizeof(uint64_t) + sizeof(uint32_t) * 5;
    uint32_t dequeueMetadataSize = sizeof(uint64_t) * 2 + sizeof(uint32_t) * 2;
    uint32_t updateMetadataSize = sizeof(uint32_t) * 3;

    return creationMetadataSize + enqueueMetadataSize + dequeueMetadataSize + updateMetadataSize;
}

void
PacketMetadataTag::Serialize(TagBuffer i) const
{
    NS_LOG_FUNCTION(this << &i);
    i.WriteU64(m_creationTimestamp);
    i.WriteU32(m_creationPriority);
    i.WriteU64(m_creationPktIndex);

    i.WriteU64(m_enqTimestamp);
    i.WriteU32(m_enqQueueId);
    i.WriteU32(m_enqQueueDepth);
    i.WriteU32(m_enqNPktDrop);
    i.WriteU32(m_enqQueueBound);
    i.WriteU32(m_enqQueueBoundNext);

    i.WriteU64(m_deqTimestamp);
    i.WriteU32(m_deqQueueDepth);
    i.WriteU32(m_deqNInversion);
    i.WriteU64(m_deqInversions);

    i.WriteU32(m_updateIndexPort);
    i.WriteU32(m_updateIndexThis);
    i.WriteU32(m_updateIndexNext);
    // i.WriteDouble(m_updateInversion);
    // i.WriteU32(m_updateThreshold);
    // i.WriteU16(m_updateTrue);
}

void
PacketMetadataTag::Deserialize(TagBuffer i)
{
    NS_LOG_FUNCTION(this << &i);

    m_creationTimestamp = i.ReadU64();
    m_creationPriority = i.ReadU32();
    m_creationPktIndex = i.ReadU64();

    m_enqTimestamp = i.ReadU64();
    m_enqQueueId = i.ReadU32();
    m_enqQueueDepth = i.ReadU32();
    m_enqNPktDrop = i.ReadU32();
    m_enqQueueBound = i.ReadU32();
    m_enqQueueBoundNext = i.ReadU32();

    m_deqTimestamp = i.ReadU64();
    m_deqQueueDepth = i.ReadU32();
    m_deqNInversion = i.ReadU32();
    m_deqInversions = i.ReadU64();

    m_updateIndexPort = i.ReadU32();
    m_updateIndexThis = i.ReadU32();
    m_updateIndexNext = i.ReadU32();
    // m_updateInversion = i.ReadDouble();
    // m_updateThreshold = i.ReadU32();
    // m_updateTrue = i.ReadU16();
}

void
PacketMetadataTag::Print(std::ostream& os) const
{
    NS_LOG_FUNCTION(this << &os);

    os << "creationTimestamp: " << m_creationTimestamp;
    os << "; creationPriority: " << m_creationPriority;
    os << "; creationPktIndex: " << m_creationPktIndex;
    os << "; enqTimestamp: " << m_enqTimestamp;
    os << "; enqQueueId: " << m_enqQueueId;
    os << "; enqQueueDepth: " << m_enqQueueDepth;
    os << "; enqNPktDrop: " << m_enqNPktDrop;
    os << "; enqQueueBound: " << m_enqQueueBound;
    os << "; deqTimestamp: " << m_deqTimestamp;
    os << "; deqQueueDepth: " << m_deqQueueDepth;
    // os << "; updateInversion: " << m_updateInversion;
    // os << "; updateThreshold: " << m_updateThreshold;
    // os << "; updateTrue: " << m_updateTrue;
}

// void
// PacketMetadataTag::RegisterGetterFuncs()
// {
//     m_getterFuncs.emplace_back("CreationTimestamp",
//                                [this]() -> std::any { return this->GetCreationTimestamp(); });
//     m_getterFuncs.emplace_back("CreationPriority",
//                                [this]() -> std::any { return this->GetCreationPriority(); });
//     m_getterFuncs.emplace_back("CreationPktIndex",
//                                [this]() -> std::any { return this->GetCreationPktIndex(); });

//     m_getterFuncs.emplace_back("EnqTimestamp",
//                                [this]() -> std::any { return this->GetEnqTimestamp(); });
//     m_getterFuncs.emplace_back("EnqQueueId",
//                                [this]() -> std::any { return this->GetEnqQueueId(); });
//     m_getterFuncs.emplace_back("EnqQueueDepth",
//                                [this]() -> std::any { return this->GetEnqQueueDepth(); });
//     m_getterFuncs.emplace_back("EnqNPktDrop",
//                                [this]() -> std::any { return this->GetEnqNPktDrop(); });
//     m_getterFuncs.emplace_back("EnqQueueBound",
//                                [this]() -> std::any { return this->GetEnqQueueBound(); });

//     m_getterFuncs.emplace_back("DeqTimestamp",
//                                [this]() -> std::any { return this->GetDeqTimestamp(); });
//     m_getterFuncs.emplace_back("DeqQueueDepth",
//                                [this]() -> std::any { return this->GetDeqQueueDepth(); });

//     m_getterFuncs.emplace_back("UpdateInversion",
//                                [this]() -> std::any { return this->GetUpdateInversion(); });
//     m_getterFuncs.emplace_back("UpdateThreshold",
//                                [this]() -> std::any { return this->GetUpdateThreshold(); });
//     m_getterFuncs.emplace_back("UpdateTrue",
//                                [this]() -> std::any { return this->GetUpdateTrue(); });
// }

} // namespace ns3