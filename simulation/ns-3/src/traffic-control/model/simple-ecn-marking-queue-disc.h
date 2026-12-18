
/*
 * Chengbo Zhou 23.09.2025
 */

#ifndef SIMPLE_ECN_MARKING_QUEUE_DISC_H
#define SIMPLE_ECN_MARKING_QUEUE_DISC_H

#include "queue-disc.h"

#define MLOG(msg) std::cout << msg << std::endl

namespace ns3
{

/**
 * @ingroup traffic-control
 *
 * Simple FIFO queue disc implementing ECM marking based on queue occupancy.
 *
 */
class SimpleEcnMarkingQueueDisc : public QueueDisc
{
  public:
    /**
     * @brief Get the type ID.
     * @return the object TypeId
     */
    static TypeId GetTypeId();
    /**
     * @brief SimpleEcnMarkingQueueDisc constructor
     *
     * Creates a queue with a depth of 1000 packets by default
     */
    SimpleEcnMarkingQueueDisc();

    ~SimpleEcnMarkingQueueDisc() override;

    // Reasons for dropping packets
    static constexpr const char* LIMIT_EXCEEDED_DROP =
        "Queue disc limit exceeded"; //!< Packet dropped due to queue disc limit exceeded

  private:
    bool DoEnqueue(Ptr<QueueDiscItem> item) override;
    Ptr<QueueDiscItem> DoDequeue() override;
    Ptr<const QueueDiscItem> DoPeek() override;
    bool CheckConfig() override;
    void InitializeParams() override;

    double m_markingTh;             // ECM marking threshold
    QueueSize m_markingThQueueSize; // ECM marking threshold
};

} // namespace ns3

#endif /* SIMPLE_ECN_MARKING_QUEUE_DISC_H */
