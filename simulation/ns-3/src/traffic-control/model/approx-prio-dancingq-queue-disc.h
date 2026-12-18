/*
 * Author: Chengbo Zhou
 * Data: 2026.06.07
 */

#ifndef APPROX_PRIO_DANCINGQ_QUEUE_DISC_H
#define APPROX_PRIO_DANCINGQ_QUEUE_DISC_H

#include "approx-prio-queue-disc.h"

#include <filesystem>

#define MLOG(msg) std::cout << msg << std::endl
namespace fs = std::filesystem;

namespace ns3
{

/**
 * @ingroup traffic-control
 * @brief A child class of ApproxPrioQueueDisc implements Dancing-Q
 * (https://dl.acm.org/doi/abs/10.1145/3808663) approach for approximating priority queuing.
 */

class ApproxPrioDancingqQueueDisc : public ApproxPrioQueueDisc
{
  public:
    /**
     * @brief Get the type ID.
     * @return the object TypeId
     */
    static TypeId GetTypeId();
    /**
     * @brief ApproxPrioDancingqQueueDisc constructor
     *
     */
    ApproxPrioDancingqQueueDisc();
    ~ApproxPrioDancingqQueueDisc() override;

  protected:
    void UpdateQueueBounds(uint32_t pktPriority, uint32_t qid) override;
    void InitializeOthers() override;

  private:
    void UpdateObservationWindow(uint32_t pktPriority, uint32_t qid);

    // queue-bound update management
    uint32_t m_wndSize; //!< observation window size for tracing packet priority distribution
    std::vector<uint64_t>
        m_windows; //!< observation windows for accumulating packet priorities in each queue
    std::vector<uint32_t> m_nPktSeenBeforeUpdate; //!< number of packets of each observation window
                                                  //!< that have been seen before an update
    uint64_t m_numValidUpdates;                   //!< number of valid updates
    uint64_t m_numInvalidUpdates;                 //!< number of invalid updates
};
} // namespace ns3

#endif /* APPROX_PRIO_DANCINGQ_QUEUE_DISC_H */