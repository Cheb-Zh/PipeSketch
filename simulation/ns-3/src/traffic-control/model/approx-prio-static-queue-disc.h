/*
 * Author: Chengbo Zhou
 * Data: 2026.06.05
 */

#ifndef APPROX_PRIO_STATIC_QUEUE_DISC_H
#define APPROX_PRIO_STATIC_QUEUE_DISC_H

#include "approx-prio-queue-disc.h"

#define MLOG(msg) std::cout << msg << std::endl

namespace ns3
{

/**
 * @ingroup traffic-control
 * @brief A child class of ApproxPrioQueueDisc. The queue bounds are set statically.
 *
 * ApproxPrioStaticQueueDisc initializes the queue bounds with the given static values. The queue
 * bounds are never updated at runtime.
 */

class ApproxPrioStaticQueueDisc : public ApproxPrioQueueDisc
{
  public:
    /**
     * @brief Get the type ID.
     * @return the object TypeId
     */
    static TypeId GetTypeId();
    /**
     * @brief ApproxPrioStaticQueueDisc constructor
     *
     */
    ApproxPrioStaticQueueDisc();
    ~ApproxPrioStaticQueueDisc() override;

  protected:
    void UpdateQueueBounds(uint32_t pktPriority, uint32_t qid) override;
    void InitializeOthers() override;

  private:
    std::string
        m_staticQueueBoundsString; //!< String for the cutomized queue bounds. Each queue bound in
                                   //!< the given string must be seperated by "|" and starts with
                                   //!< the highest-priority queue bound, so the queue with ID 0
};
} // namespace ns3

#endif /* APPROX_PRIO_STATIC_QUEUE_DISC_H */