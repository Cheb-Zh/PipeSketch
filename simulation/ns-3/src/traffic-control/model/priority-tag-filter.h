

/*
 * Chengbo Zhou 29.06.2025
 */

#ifndef PRIORITY_TAG_FILTER_H
#define PRIORITY_TAG_FILTER_H

#include "packet-filter.h"

#include <cstdint>

namespace ns3
{
class PriorityTagFilter : public PacketFilter
{
  public:
    static TypeId GetTypeId();

    PriorityTagFilter();
    PriorityTagFilter(uint32_t numQueues);
    ~PriorityTagFilter() override;

    void DoDispose() override;

    void SetNumQueues(uint32_t numQueues);
    uint32_t GetNumQueues() const;

  private:
    bool CheckProtocol(Ptr<QueueDiscItem> item) const override;
    int32_t DoClassify(Ptr<QueueDiscItem> item) const override;

    std::vector<uint32_t> m_queueBounds;
    uint32_t m_numQueues;
};

} // namespace ns3

#endif /* PRIORITY_TAG_FILTER_H */