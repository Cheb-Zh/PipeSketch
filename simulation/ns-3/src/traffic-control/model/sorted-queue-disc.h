

/*
 * Chengbo Zhou 15.09.2025
 */

#ifndef SORTED_QUEUE_DISC_H
#define SORTED_QUEUE_DISC_H

#include "queue-disc.h"

#include <cstdint>
#include <queue>
#include <set>
#include <vector>

#define MLOG(msg) std::cout << msg << std::endl

namespace ns3
{

/**
 * @ingroup traffic-control
 *
 * A priority queue which holds a sorted list for packets.
 *
 */
class SortedQueueDisc : public QueueDisc
{
  public:
    /**
     * @brief Get the type ID.
     * @return the object TypeId
     */
    static TypeId GetTypeId();
    /**
     * @brief SortedQueueDisc constructor
     *
     */
    SortedQueueDisc();

  public:
    ~SortedQueueDisc() override;

    // Reasons for dropping packets
    static constexpr const char* LIMIT_EXCEEDED_DROP =
        "Queue disc limit exceeded"; //!< Packet dropped due to queue disc limit exceeded

  private:
    bool DoEnqueue(Ptr<QueueDiscItem> item) override;
    Ptr<QueueDiscItem> DoDequeue() override;
    Ptr<const QueueDiscItem> DoPeek() override;
    bool CheckConfig() override;
    void InitializeParams() override;

    struct SortedItem
    {
        uint32_t pktPrio;
        uint32_t queueId;
    };

    struct SortedItemCmp
    {
        bool operator()(const SortedItem& a, const SortedItem& b) const
        {
            return a.pktPrio < b.pktPrio;
        }
    };

    std::multiset<SortedItem, SortedItemCmp> m_sortedSet;
    std::queue<uint32_t> m_freeQueueIds;
    uint32_t m_nQueues;
};

} // namespace ns3

#endif /* SORTED_QUEUE_DISC_H */
