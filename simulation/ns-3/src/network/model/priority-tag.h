
/*
 * Chengbo Zhou 29.06.2025
 */

#ifndef PRIORITY_TAG_H
#define PRIORITY_TAG_H

#include "ns3/tag.h"

#include <cstdint>

namespace ns3
{
class PriorityTag : public Tag
{
  public:
    static TypeId GetTypeId();
    PriorityTag();
    PriorityTag(uint32_t priority);
    ~PriorityTag() override;

    void SetPriority(uint32_t priority);
    void SetFlowId(uint64_t flowId);
    void SetFlowSize(uint64_t flowSize);
    void SetflowStartTsNs(uint64_t flowStartTsNs);
    void SetflowCreationTsNs(uint64_t flowCreationTsNs);

    uint32_t GetPriority() const;
    uint64_t GetflowId() const;
    uint64_t GetflowSize() const;
    uint64_t GetflowStartTsNs() const;
    uint64_t GetflowCreationTsNs() const;

    TypeId GetInstanceTypeId() const override;

    uint32_t GetSerializedSize() const override;

    void Serialize(TagBuffer i) const override;

    void Deserialize(TagBuffer i) override;

    void Print(std::ostream& os) const override;

  private:
    uint32_t m_priority;         //!< Packet priority
    uint64_t m_flowId;           //!< Flow ID
    uint64_t m_flowSize;         //!< Flow size in Bytes
    uint64_t m_flowStartTsNs;    //!< Flow start timestampe in nanoseconds
    uint64_t m_flowCreationTsNs; //!< Flow creation timestampe in nanoseconds
};
} // namespace ns3

#endif /* PRIORITY_TAG_H */