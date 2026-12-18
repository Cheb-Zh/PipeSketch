/*
 * Author: Chengbo Zhou
 * Data: 2026.06.01
 */

#ifndef APPROX_PRIO_QUEUE_DISC_H
#define APPROX_PRIO_QUEUE_DISC_H

#include "queue-disc.h"

#include <deque>

#define MLOG(msg) std::cout << msg << std::endl

namespace ns3
{

class PacketMetadataTag;
class PriorityTag;

/**
 * @ingroup traffic-control
 * @brief Base class for queue disciplines (scheduling algorithms) that approximate priority
 * queuing.
 *
 * ApproxPrioQueueDisc provides common state and helper methods for queue disciplines that
 * apprixmate the queuing and scheduling behavior of a priority queue. The defination of a priority
 * queue can be found from the paper Dancing-Q: Line-Rate Dynamic Approximation of Priority Queuing
 * with Optimality Guarantees, https://dl.acm.org/doi/10.1145/3808663. ApproxPrioQueueDisc uses
 * multiple FIFO queues and a strict-priority scheduler. Each queue is assigned a queue bound
 * increasing as queue priority descreases. An arriving packet is enqueued into the lowest-priority
 * queue whose bound is smaller than the priority value (i.e., scheduling rank) carried in the
 * packet. Depending the queuing algorithm from the derived classe, the queue bounds can be static
 * or dynamic updatged at runtime. The update policy is defined by derived classes by implementing
 * UpdateQueueBounds function.
 * @sa ApproxPrioQueueDisc::UpdateQueueBounds
 */

class ApproxPrioQueueDisc : public QueueDisc
{
    /************************* Class Functions ************************/
    /******************************************************************/
  public:
    /**
     * @brief Get the type ID.
     * @return the object TypeId.
     */
    static TypeId GetTypeId();

    /**
     * @brief ApproxPrioQueueDisc constructor.
     *
     */
    ApproxPrioQueueDisc();
    ~ApproxPrioQueueDisc() override;

    /**
     * @brief Get the number of queues.
     *
     * @return the number of queues.
     */
    uint32_t GetNumQueues() const;

    /**
     * @brief Set the number of queues.
     */
    void SetNumQueues(uint32_t numQueues);

    /**
     * @brief Print the current queue bounds.
     */
    void PrintQueueBounds();

    /**
     * @brief Print the current update indexes of all queues.
     */
    void PrintUpdateIndexQueue();

    /**
     * @brief Print the number of packets that have been enqueued into each queue.
     */
    void PrintPktEnqueued();

  protected:
    /**
     * @brief Dispose of the object.
     */
    void DoDispose() override;

    /**
     * @brief Get a queue bound value.
     *
     * @param qid Queue index.
     *
     * @return the queue bound by the given queue index.
     */
    uint32_t GetQueueBound(uint32_t qid);

    /**
     * @brief Set a queue bound value.
     *
     * @param qid Queue index.
     * @param newBound New queue bound value.
     */
    void SetQueueBound(uint32_t qid, uint32_t newBound);

    /**
     * @brief Set a queue bound value based on the bound difference.
     *
     * @param qid Queue index.
     * @param boundDiff Difference between the current and target bound.
     */
    void SetQueueBoundWithDiff(uint32_t qid, int32_t boundDiff);

    /**
     * @brief Increment the update index for the entire port by one.
     *
     * @return the updated value.
     */
    uint32_t IncrementUpdateIndexPort();

    /**
     * @brief Increment the update index for a given queue by one.
     *
     * @param qid The queue index.
     *
     * @return the updated value.
     */
    uint32_t IncrementUpdateIndexQueue(uint32_t qid);

    uint32_t m_numQueues; //!< Number of queues.
    uint32_t
        m_numPrioQueues; //!< Number of queues for approximating priority queuing. If
                         //!< m_besteffortQueue is set to true, m_numPrioQueues = m_numQueues - 1.

  private:
    /************************* Inherited Functions *************************/
    bool DoEnqueue(Ptr<QueueDiscItem> item) override;
    Ptr<QueueDiscItem> DoDequeue() override;
    Ptr<const QueueDiscItem> DoPeek() override;
    bool CheckConfig() override;
    void InitializeParams() override;

    /**
     * @brief Initialize other variables.
     */
    virtual void InitializeOthers();

    /**
     * @brief Update the queue bounds.
     *
     * @param pktPriority The priority carried in the packet.
     * @param qid The queue index used for enqueing the arriving pacekt.
     */
    virtual void UpdateQueueBounds(uint32_t pktPriority, uint32_t qid) = 0;

    /**
     * @brief Update the number of inversions and absolute inversions for each packet.
     *
     * @param pktPriority The priority carried in the packet.
     *
     * It is used to collect inversion statistics.
     */
    void UpdateInversionsWindows(uint32_t pktPriority);

    /************************* Class Variables ************************/
    /******************************************************************/
    // buffer management
    double m_sharedBufferRatio; //!< Shared-buffer ratio in the range [0,1]. For example, a value of
                                //!< 0.3 indicates that 30% of the total buffer is shared among all
                                //!< queues, while the remaining 70% is equally divided among the
                                //!< queues as dedicated buffer space.
    QueueSize m_sharedBufferMaxSize; //!< Size of the shared-buffer pool.
    QueueSize m_sharedBufferCurSize; //!< Current occupancy of the shared buffer pool. It is used to
                                     //!< determine whether an arriving packet should be dropped
                                     //!< when the target queue has exhausted its dedicated buffer
                                     //!< space and the shared buffer pool is also full.
    QueueSize m_perQueueMaxSize;     //!< Buffer size for each queue.

    // flag control
    bool m_besteffortQueue;   //!< Set the lowest-priority queue for the best-effor traffic.
    bool m_collectInversions; //!< True for collection inversion statistics.

    // queue and bounds management
    std::vector<uint32_t> m_queueBounds; //!< Queue bounds.

    // collect statistics
    uint32_t m_updateIndexPort;               //!< total number of update for all queues
    std::vector<uint32_t> m_updateIndexQueue; //!< number of updates for each queue
    std::vector<std::deque<uint32_t>>
        m_wndNInversions; //!< store number of inversions for each packet
    std::vector<std::deque<uint32_t>>
        m_wndInversions; //!< store the absolute inversions for each packet
    std::vector<std::deque<uint32_t>>
        m_wndPrioritiesInQueue; //!< store packet priorities that are currently in queues

    // Traced callback: fired when a packet is dequeued
    TracedCallback<Ptr<const QueueDiscItem>> m_tracePacketMetadata;
};
} // namespace ns3

#endif /* APPROX_PRIO_QUEUE_DISC_H */