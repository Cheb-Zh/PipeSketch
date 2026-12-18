/*
 * Author: Chengbo Zhou
 * Data: 2026.06.09
 */

#ifndef APPROX_PRIO_SPPIFO_QUEUE_DISC_H
#define APPROX_PRIO_SPPIFO_QUEUE_DISC_H

#include "approx-prio-queue-disc.h"

#define MLOG(msg) std::cout << msg << std::endl

namespace ns3
{

/**
 * @ingroup traffic-control
 * @brief A child class of ApproxPrioQueueDisc implements SP-PIFO
 * (https://www.usenix.org/conference/nsdi20/presentation/alcoz) approach for approximating priority
 * queuing.
 */

class ApproxPrioSppifoQueueDisc : public ApproxPrioQueueDisc
{
  public:
    /**
     * @brief Get the type ID.
     * @return the object TypeId
     */
    static TypeId GetTypeId();
    /**
     * @brief ApproxPrioSppifoQueueDisc constructor
     *
     */
    ApproxPrioSppifoQueueDisc();
    ~ApproxPrioSppifoQueueDisc() override;

  protected:
    void UpdateQueueBounds(uint32_t pktPriority, uint32_t qid) override;

  private:
};
} // namespace ns3

#endif /* APPROX_PRIO_SPPIFO_QUEUE_DISC_H */