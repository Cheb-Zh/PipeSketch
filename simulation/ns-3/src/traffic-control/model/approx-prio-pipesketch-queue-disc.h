/*
 * Author: Chengbo Zhou
 * Data: 2026.06.09
 */

#ifndef APPROX_PRIO_PIPESKETCH_QUEUE_DISC_H
#define APPROX_PRIO_PIPESKETCH_QUEUE_DISC_H

#include "approx-prio-queue-disc.h"

#define MLOG(msg) std::cout << msg << std::endl

namespace ns3
{

/**
 * @ingroup traffic-control
 * @brief A child class of ApproxPrioQueueDisc.
 *
 * ApproxPrioPipesketchQueueDisc implements PipeSketch approach that approximates priority queuing.
 */

class ApproxPrioPipesketchQueueDisc : public ApproxPrioQueueDisc
{
  public:
    /**
     * @brief Get the type ID.
     * @return the object TypeId
     */
    static TypeId GetTypeId();
    /**
     * @brief ApproxPrioPipesketchQueueDisc constructor
     *
     */
    ApproxPrioPipesketchQueueDisc();
    ~ApproxPrioPipesketchQueueDisc() override;

  protected:
    void UpdateQueueBounds(uint32_t pktPriority, uint32_t qid) override;

  private:
    void InitializeOthers() override;

    /**
     * @brief Compute the new queue bounds from quantile queries and update them.
     */
    void ComputeAndUpdateQueueBounds();

    /**
     * Set the quantile targets based on the curent average queue depths.
     */
    void SetQuantileTargets();

    uint32_t m_valueBitWidth; //!< Bit width of the input values
    uint32_t m_factorA;       //!< Factor A used to determine the quantile estimation accurancy
    double m_gamma;           //!< DDSketch gamma value to compute bucket index

    uint32_t m_wndSize;  //!< Window size in packets
    uint32_t m_numWnds;  //!< Number of windows
    uint32_t m_wndIndex; //!< Index of the window that is currently active

    uint32_t m_numBuckets; //!< Number of buckets in each window
    std::vector<std::vector<uint32_t>>
        m_bucketWnds; //!< Windows of bucket counts to construct quantile summary
    std::vector<uint32_t> m_wndPktCounts;  //!< Packet counts in each window
    std::vector<uint32_t> m_globalBuckets; //!< Global bucket counts

    double m_ewmaAlpha; //!< Alpha value used for computing the average queue depths using EWMA
    std::vector<double> m_avgQueueDepths;  //!< Average queue depths in packets
    std::vector<double> m_quantileTargets; //!< Quantile targets in [0, 1]

    uint32_t m_numWndSeen; //!< Number of windows that have been filled up. The maximum must be the
                           //!< number of windows.
};
} // namespace ns3

#endif /* APPROX_PRIO_PIPESKETCH_QUEUE_DISC_H */