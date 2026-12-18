

/*
 * Chengbo Zhou 29.06.2025
 */

#ifndef BUCKET_QUEUE_DISC_H
#define BUCKET_QUEUE_DISC_H

#include "queue-disc.h"

#include <cstdint>
#include <deque>
#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

#define MLOG(msg) std::cout << msg << std::endl

namespace ns3
{

/**
 * Trigger mode for updating queue bounds
 */
enum UpdateTriggerMode
{
    WINDOW_FULL,
    MIN_PLUS_ONE,
    MIN_PLUS_DISCREPANCY,
};

enum RankStoreMode
{
    EWMA,
    WINDOW,
    STATIC,
    SPPIFO,
    PRIOQUEUE,
    OPTIMUM,
};

enum BufferMgmtType
{
    SHARED,
    PER_QUEUE,
};

class PacketMetadataTag;

class BucketQueueDisc : public QueueDisc
{
  public:
    // Structure that keeps all enqueue and dequeue metadata for collection
    struct DataToCollect
    {
        // Enqueue metadata
        Time md_EnqTimestamp;
        uint32_t md_EnqQueueDepth;
        uint32_t md_EnqQueueId;
        // uint32_t md_Enq

        // Dequeue metadata
    };

    static TypeId GetTypeId();
    BucketQueueDisc();
    ~BucketQueueDisc() override;

    std::vector<uint32_t> GetQueueBounds() const;
    uint32_t GetThreshold() const;
    std::vector<uint32_t> GetThresholds() const;
    UpdateTriggerMode GetUpdateTriggerMode() const;

    // Reasons for dropping packets
    static constexpr const char* LIMIT_EXCEEDED_DROP =
        "The shared buffer limit exceeded"; //!< Packet dropped due to queue disc limit exceeded
    // Strings for queue actions
    static constexpr const char* QUEUE_ACTION_ENQUEUE = "[Enqueue]";
    static constexpr const char* QUEUE_ACTION_DEQUEUE = "[Dequeue]";
    static constexpr const char* QUEUE_ACTION_UPDATE = "[Update]";

  protected:
    /**
     * @brief Dispose of the object
     */
    void DoDispose() override;

  private:
    /************************* Inherited Functions *************************/
    /***********************************************************************/
    bool DoEnqueue(Ptr<QueueDiscItem> item) override;
    Ptr<QueueDiscItem> DoDequeue() override;
    Ptr<const QueueDiscItem> DoPeek() override;
    bool CheckConfig() override;
    void InitializeParams() override;

    /************************* Handlers *************************/
    /************************************************************/
    /*
     * Top handler for the RankStoreMode::Window
     */
    void HandleWindow(std::size_t queueId, uint32_t pktPriority);

    /*
     * Logic to handle update for each queue for the RankStoreMode::Window.
     * called by the function HandleWindow
     */
    void UpdateLogicWindow(std::size_t queueId, uint32_t pktPriority);

    /*
     * Top handler for the RankStoreMode::EWMA
     */
    void HandleEwma(std::size_t queueId, uint32_t pktPriority);

    /*
     * Top handler for the RankStoreMode::SPPIFO
     */
    void HandleSppifo(std::size_t queueId, uint32_t pktPriority);

    /*
     * Top handler for the RankStoreMode::PRIOQUEUE
     */
    void HandlePrioqueue(std::size_t queueId, uint32_t pktPriority);

    /************************* Window and Bound Update *************************/
    /***************************************************************************/
    /*
     * Adjust the queue bound if the trigger condition is met using inversion threshold.
     * Currently, this function is NOT used.
     */
    void AdjustQueueBound(std::size_t queueId, uint32_t pktPriority);

    /*
     * Update the packet rank window for a queue
     */
    void UpdateWindow(std::size_t queueId, uint32_t pktPriority);

    /*
     * Compute a new queue bound for RankStoreMode::WINDOW
     * @return True if the queue bound is updated
     */
    uint32_t ComputeNewQueueBoundWindow(std::size_t queueId);

    /*
     * Check the validity of the newly updated queue bound.
     * @return True if it is valid (between the bounds of the two adjacent queues)
     */
    bool CheckNewBound(std::size_t queueId, uint32_t newBound);

    /*
     * Check if a queue is ready for update
     */
    void CheckUpdateReady(std::size_t queueId);

    /************************* Inversion *************************/
    /*************************************************************/
    /*
     * Compute the number of inversions and absolute inversions for the dequeued packet.
     */
    std::pair<uint32_t, uint64_t> ComputeInversion(uint32_t pktPrio);

    /*
     * Update the windows that store number of inversions and absolute inversions for each packet.
     */
    void UpdateInversionsWindows(uint32_t pktRank);

    /************************* Utils *************************/
    /*********************************************************/
    void PrintQueueBounds() const;

    /*
     * Set static queue bounds when the RankStoreMode is RankStoreMode::STATIC
     */
    void SetStaticQueueBounds();

    /*
     * Set optimal queue bounds when the RankStoreMode is RankStoreMode::OPTIMUM
     */
    void SetOptimalQueueBounds();

    /************************* Class Variables ************************/
    /******************************************************************/
    // buffer management
    BufferMgmtType m_bufferMgmtType; // the buffer management type, See enum BufferMgmtType
    double m_sharedBufferRatio; // the ratio of the shared buffer size among the entire buffer size
    double m_sharedBufferMaxSize;         // the maximum size of the shared buffer pool
    double m_sharedBufferStaticQueueSize; // the max static size of each queue (all queues have
                                          // the same static size)
    QueueSize m_sharedBufferCurSize;      // the current size of the shared buffer pool

    // queue management
    uint32_t m_numQueues;                // number of queues
    std::vector<uint32_t> m_queueBounds; // rank bounds for each queue
    std::string
        m_cutomizedQueueBounds; // string for the cutomized queue bounds. Each queue bound
                                // in the given string must be seperated by "|" and starts with the
                                // highest-priority queue bound, so the queue with ID 0
    uint32_t m_maxPrio;         // maximum packet priority, used to set static queue bounds
    uint32_t m_wndSize;         // window size for tracing packet priority distribution
    UpdateTriggerMode
        m_updateTriggerMode; // trigger modes. See enum UpdateTriggerMode to check supported modes
    RankStoreMode m_rankStoreMode; // mode for storing packet ranks. See enum RankStoreMode to check
                                   // supported modes

    // update management
    std::vector<std::vector<uint32_t>>
        m_windows; // windows for storing packet priority distribution in each queue
    std::vector<uint32_t> m_wndIndexes;           // index of each window for the next packet
    std::vector<uint32_t> m_nPktSeenBeforeUpdate; // number of packet ranks of each window have been
                                                  // seen before trigger update
    std::vector<uint32_t> m_rankEwmas;            // EWMA of packet ranks
    std::vector<bool> m_readyUpdate;              // rank bound of a queue is ready for update

    uint32_t m_updateIndexPort;               // total number of update for all queues
    std::vector<uint32_t> m_updateIndexQueue; // number of updates for each queue

    // variables for computing rank inversions
    std::vector<std::deque<uint32_t>>
        m_wndNInversions; // store number of inversions for each packet
    std::vector<std::deque<uint32_t>>
        m_wndInversions; // store the absolute inversions for each packet
    std::vector<std::deque<uint32_t>>
        m_wndRanksInQueue; // store ranks of the packets that are currently in queues

    // control singals
    bool m_enablePrintQueueBounds;

    /************************ Currently NOT used! ************************/
    // containers used for trigger queue bound update based on inversion level
    uint32_t m_threshold;               // threshold for all
    std::vector<uint32_t> m_thresholds; // thresholds for triggering queue bound adjustment
    std::vector<double> m_inversions;   // metric for measuring inversions in each each queue
    std::vector<bool> m_updated; // tag to indicate that a queue bound is updated in the last round
    std::vector<uint32_t> m_lastPktPriorities; // priorities of the last packet in each queue
    /********************************************************************/

    // Traced callback: fired when a packet is dequeued
    TracedCallback<Ptr<const QueueDiscItem>> m_tracePacketMetadata;

    // Traced callback: fired when a queue bound is updated
    TracedCallback<const std::vector<uint32_t>&> m_traceQueueBounds;
};
} // namespace ns3

#endif /* BUCKET_QUEUE_DISC_H */