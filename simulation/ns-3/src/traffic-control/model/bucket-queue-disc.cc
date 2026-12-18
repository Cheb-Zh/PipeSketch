
/*
 * Chengbo Zhou 29.06.2025
 */

#include "bucket-queue-disc.h"

#include "queue-disc.h"

#include "ns3/drop-tail-queue.h"
#include "ns3/log.h"
#include "ns3/object-factory.h"
#include "ns3/packet-metadata-tag.h"
#include "ns3/priority-tag.h"
#include "ns3/simulator.h"
#include "ns3/string.h"

#include <cmath>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <numeric>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("BucketQueueDisc");

NS_OBJECT_ENSURE_REGISTERED(BucketQueueDisc);

TypeId
BucketQueueDisc::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::BucketQueueDisc")
            .SetParent<QueueDisc>()
            .SetGroupName("TrafficControl")
            .AddConstructor<BucketQueueDisc>()
            .AddAttribute("BufferMgmtType",
                          "Buffer management type",
                          EnumValue<BufferMgmtType>(BufferMgmtType::SHARED),
                          MakeEnumAccessor<BufferMgmtType>(&BucketQueueDisc::m_bufferMgmtType),
                          MakeEnumChecker(BufferMgmtType::SHARED,
                                          "SHARED",
                                          BufferMgmtType::PER_QUEUE,
                                          "PER_QUEUE"))
            .AddAttribute("SharedBufferRatio",
                          "The ratio of the shared buffer size among the entire buffer size",
                          DoubleValue(0.6),
                          MakeDoubleAccessor(&BucketQueueDisc::m_sharedBufferRatio),
                          MakeDoubleChecker<double>())
            .AddAttribute("MaxSize",
                          "The max queue size. If the BufferMgmtType is SHARED, this value is the "
                          "size for the egress port. If the BufferMgmtType is PER_QUEUE, this "
                          "value is the size for each queue",
                          QueueSizeValue(QueueSize("10p")),
                          MakeQueueSizeAccessor(&QueueDisc::SetMaxSize, &QueueDisc::GetMaxSize),
                          MakeQueueSizeChecker())
            .AddAttribute("NumQueues",
                          "The number of queues",
                          UintegerValue(8),
                          MakeUintegerAccessor(&BucketQueueDisc::m_numQueues),
                          MakeUintegerChecker<uint32_t>(1))
            .AddAttribute("WindowSize",
                          "Size (in packets) of the sliding window",
                          UintegerValue(20),
                          MakeUintegerAccessor(&BucketQueueDisc::m_wndSize),
                          MakeUintegerChecker<uint32_t>())
            .AddAttribute("MaxPriority",
                          "Maximum packet priority",
                          UintegerValue(1000),
                          MakeUintegerAccessor(&BucketQueueDisc::m_maxPrio),
                          MakeUintegerChecker<uint32_t>())
            .AddAttribute("RankStoreMode",
                          "Mode for storing packet ranks",
                          EnumValue<RankStoreMode>(RankStoreMode::WINDOW),
                          MakeEnumAccessor<RankStoreMode>(&BucketQueueDisc::m_rankStoreMode),
                          MakeEnumChecker(RankStoreMode::EWMA,
                                          "EWMA",
                                          RankStoreMode::WINDOW,
                                          "WINDOW",
                                          RankStoreMode::STATIC,
                                          "STATIC",
                                          RankStoreMode::SPPIFO,
                                          "SPPIFO",
                                          RankStoreMode::PRIOQUEUE,
                                          "PRIOQUEUE",
                                          RankStoreMode::OPTIMUM,
                                          "OPTIMUM"))
            .AddAttribute(
                "TriggerMode",
                "Trigger mode for updating queue bounds",
                EnumValue<UpdateTriggerMode>(UpdateTriggerMode::WINDOW_FULL),
                MakeEnumAccessor<UpdateTriggerMode>(&BucketQueueDisc::m_updateTriggerMode),
                MakeEnumChecker(UpdateTriggerMode::WINDOW_FULL,
                                "WINDOW_FULL",
                                UpdateTriggerMode::MIN_PLUS_ONE,
                                "MIN_PLUS_ONE",
                                UpdateTriggerMode::MIN_PLUS_DISCREPANCY,
                                "MIN_PLUS_DISCREPANCY"))
            .AddAttribute(
                "TriggerThreshold",
                "Inversion threshold for triggering queue bounds update, applied to all queues.",
                UintegerValue(100),
                MakeUintegerAccessor(&BucketQueueDisc::m_threshold),
                MakeUintegerChecker<uint32_t>(0))
            .AddAttribute("CutomizedQueueBounds",
                          "Set the queue bounds with the given cutomized values.",
                          StringValue(""),
                          MakeStringAccessor(&BucketQueueDisc::m_cutomizedQueueBounds),
                          MakeStringChecker())
            .AddAttribute("EnablePrintQueueBounds",
                          "Enable printing queue bounds",
                          BooleanValue(false),
                          MakeBooleanAccessor(&BucketQueueDisc::m_enablePrintQueueBounds),
                          MakeBooleanChecker())
            .AddTraceSource("PacketMetadata",
                            "Read the packet metadata",
                            MakeTraceSourceAccessor(&BucketQueueDisc::m_tracePacketMetadata),
                            "ns3::QueueDiscItem::TracedCallback")
            .AddTraceSource("QueueBounds",
                            "Read the queue bounds",
                            MakeTraceSourceAccessor(&BucketQueueDisc::m_traceQueueBounds),
                            "ns3::TracedCallback<const std::vector<uint32_t>&>");

    return tid;
}

BucketQueueDisc::BucketQueueDisc()
    : QueueDisc(QueueDiscSizePolicy::MULTIPLE_QUEUES)
{
    NS_LOG_FUNCTION(this);
}

BucketQueueDisc::~BucketQueueDisc()
{
    NS_LOG_FUNCTION(this);
}

std::vector<uint32_t>
BucketQueueDisc::GetQueueBounds() const
{
    NS_LOG_FUNCTION(this);
    return m_queueBounds;
}

std::vector<uint32_t>
BucketQueueDisc::GetThresholds() const
{
    NS_LOG_FUNCTION(this);
    return m_thresholds;
}

uint32_t
BucketQueueDisc::GetThreshold() const
{
    NS_LOG_FUNCTION(this);
    return m_threshold;
}

UpdateTriggerMode
BucketQueueDisc::GetUpdateTriggerMode() const
{
    NS_LOG_FUNCTION(this);
    return m_updateTriggerMode;
}

void
BucketQueueDisc::DoDispose()
{
    NS_LOG_FUNCTION(this);
    QueueDisc::DoDispose();
}

bool
BucketQueueDisc::DoEnqueue(Ptr<QueueDiscItem> item)
{
    NS_LOG_FUNCTION(this << item);

    /******************* Monitor *******************/
    // if (m_enablePrintQueueBounds)
    // {
    //     std::ostringstream reStr;
    //     GetStats().Print(reStr);
    //     reStr << "CZ current size: " << GetCurrentSize();
    //     std::cout << reStr.str() << std::endl;
    // }

    /******************* Enqueue *******************/
    // Queue 0 has the highest priority
    // extract packet priority tag (0 is the highest priority)
    PriorityTag priorityTag;
    uint32_t pktPriority = 0;
    bool pktWithPrio = true;
    if (item->GetPacket()->PeekPacketTag(priorityTag))
    {
        pktPriority = priorityTag.GetPriority();
    }
    else
    {
        NS_LOG_LOGIC("BucketQueueDisc:DoEnqueue: Didn't extract priority tag in the arrived "
                     "packet. Use queue "
                     << 0 << " for enqueuing.");
        pktWithPrio = false;
    }

    // compute the queue ID
    uint32_t queueId = 0;
    if (pktWithPrio)
    {
        for (int i = (m_numQueues - 1); i >= 0; --i)
        {
            if (pktPriority >= m_queueBounds.at(i))
            {
                queueId = i;
                break;
            }
        }
    }

    NS_LOG_LOGIC("BucketQueueDisc:DoEnqueue: Packet enqueued in queue "
                 << queueId << " with size: " << item->GetPacket()->GetSize() << " and rank "
                 << pktPriority);

    // std::cout << "BucketQueueDisc:DoEnqueue: Packet enqueued in queue " << queueId
    //           << " with size: " << item->GetPacket()->GetSize() << " and rank " << pktPriority
    //           << std::endl;

    Ptr<QueueDisc> queueDisc = GetQueueDiscClass(queueId)->GetQueueDisc();

    if (m_enablePrintQueueBounds)
    {
        if (queueDisc->GetCurrentSize().GetValue() > 0)
        {
            std::ostringstream childQueueInfo;
            childQueueInfo << "------------ Queue " << queueId << " ------------ " << std::endl;
            queueDisc->GetStats().Print(childQueueInfo);
            childQueueInfo << "CZ current size: " << queueDisc->GetCurrentSize();
            std::cout << childQueueInfo.str() << std::endl;
        }
    }

    // check buffer usage, potentially drop pacekts
    if (m_bufferMgmtType == BufferMgmtType::SHARED)
    {
        // check the queue occupancy of the static buffer
        if ((queueDisc->GetCurrentSize() + item).GetValue() > m_sharedBufferStaticQueueSize)
        {
            if ((m_sharedBufferCurSize + item).GetValue() <= m_sharedBufferMaxSize)
            {
                m_sharedBufferCurSize = m_sharedBufferCurSize + item;
                // MLOG("At time " << Simulator::Now() << ": " << this
                //                 << " Enqueue: current m_sharedBufferCurSize = "
                //                 << m_sharedBufferCurSize);
            }
            else
            {
                NS_LOG_LOGIC("BucketQueueDisc:DoEnqueue: Queue full -- dropping pkt");
                DropBeforeEnqueue(item, LIMIT_EXCEEDED_DROP);
                return false;
            }
        }
    }
    else if (m_bufferMgmtType == BufferMgmtType::PER_QUEUE)
    {
        if ((queueDisc->GetCurrentSize() + item) > queueDisc->GetMaxSize())
        {
            NS_LOG_LOGIC("BucketQueueDisc:DoEnqueue: Queue full -- dropping pkt");
            DropBeforeEnqueue(item, LIMIT_EXCEEDED_DROP);
            return false;
        }
    }
    else
    {
        NS_ABORT_MSG("The given buffer management type " << m_bufferMgmtType << " is invalid.");
    }

    // MLOG("At time " << Simulator::Now() << ": " << this << " enqueus a packet in queue " <<
    // queueId
    //                 << " with size: " << item->GetPacket()->GetSize() << " and rank "
    //                 << pktPriority);

    // if packet does not have priority tag, enqueue it into the highest-priority queue and return
    if (!pktWithPrio)
    {
        return GetQueueDiscClass(0)->GetQueueDisc()->Enqueue(item);
    }

    /******************* Update Queue Window and Bound *******************/
    if (m_rankStoreMode == RankStoreMode::WINDOW)
    {
        HandleWindow(queueId, pktPriority);
    }
    else if (m_rankStoreMode == RankStoreMode::EWMA)
    {
        HandleEwma(queueId, pktPriority);
    }
    else if (m_rankStoreMode == RankStoreMode::STATIC)
    {
        // do nothing
    }
    else if (m_rankStoreMode == RankStoreMode::SPPIFO)
    {
        HandleSppifo(queueId, pktPriority);
    }
    else if (m_rankStoreMode == RankStoreMode::PRIOQUEUE)
    {
        HandlePrioqueue(queueId, pktPriority);
    }
    else if (m_rankStoreMode == RankStoreMode::OPTIMUM)
    {
        // do nothing
    }
    else
    {
        NS_ABORT_MSG("The update trigger mode " << m_updateTriggerMode << " is invalid.");
    }

    /******************* Store Enqueue Metadata *******************/
    PacketMetadataTag pktMetadataTag;
    uint32_t queueBoundNext = 0;
    uint32_t updateIndexNext = 0;
    if (queueId < m_numQueues - 1)
    {
        queueBoundNext = m_queueBounds.at(queueId + 1);
        updateIndexNext = m_updateIndexQueue.at(queueId + 1);
    }

    if (item->GetPacket()->PeekPacketTag(pktMetadataTag))
    {
        pktMetadataTag.SetEnqueueMetadata(Simulator::Now().GetNanoSeconds(),
                                          queueId,
                                          queueDisc->GetNPackets(),
                                          GetStats().nTotalDroppedPackets,
                                          m_queueBounds.at(queueId),
                                          queueBoundNext);
        pktMetadataTag.SetUpdateMetadata(m_updateIndexPort,
                                         m_updateIndexQueue.at(queueId),
                                         updateIndexNext);
        item->GetPacket()->ReplacePacketTag(pktMetadataTag);
    }

    // push the packet rank to the queue, and push the value of 0 for inversions
    m_wndRanksInQueue.at(queueId).push_back(pktPriority);
    m_wndNInversions.at(queueId).push_back(0);
    m_wndInversions.at(queueId).push_back(0);

    return queueDisc->Enqueue(item);
}

Ptr<QueueDiscItem>
BucketQueueDisc::DoDequeue()
{
    NS_LOG_FUNCTION(this);
    // Queue 0 has the highest priority
    Ptr<QueueDisc> queueDisc;
    Ptr<QueueDiscItem> item;

    for (std::size_t queueId = 0; queueId < m_numQueues; ++queueId)
    {
        // if (queueId != 0)
        // {
        //     return nullptr;
        // }
        queueDisc = GetQueueDiscClass(queueId)->GetQueueDisc();
        NS_LOG_LOGIC("Queue size " << queueId << ": " << queueDisc->GetCurrentSize());
        if ((item = queueDisc->Dequeue()))
        {
            uint32_t pktRank = m_wndRanksInQueue.at(queueId).front();
            uint32_t nInversions = m_wndNInversions.at(queueId).front();
            uint32_t inversions = m_wndInversions.at(queueId).front();

            // Safe check if the rank of the dequeued packet is the same as the one stored in
            // windows
            PriorityTag priorityTag;
            if (item->GetPacket()->PeekPacketTag(priorityTag))
            {
                uint32_t pktPrio = priorityTag.GetPriority();
                NS_ABORT_MSG_IF(pktPrio != pktRank,
                                "The dequeued packet rank differs from the one stored in window.");

                m_wndRanksInQueue.at(queueId).pop_front();
                m_wndNInversions.at(queueId).pop_front();
                m_wndInversions.at(queueId).pop_front();

                UpdateInversionsWindows(pktRank);
            }

            // std::cout << "prio = " << pktPrio << "  inversions = " << nInversions
            //           << "  nPktInQueue=" << GetNPackets() << std::endl;
            // update packet metadata

            PacketMetadataTag pktMetadataTag;
            if (item->GetPacket()->PeekPacketTag(pktMetadataTag))
            {
                pktMetadataTag.SetDequeueMetadata(Simulator::Now().GetNanoSeconds(),
                                                  queueDisc->GetNPackets(),
                                                  nInversions,
                                                  inversions);
                item->GetPacket()->ReplacePacketTag(pktMetadataTag);
                m_tracePacketMetadata(item);
            }

            if (m_bufferMgmtType == BufferMgmtType::SHARED)
            {
                // update the current size of the shared buffer pool, when the queue
                // used for deueuing has a size that is >= m_sharedBufferStaticQueueSize
                if (queueDisc->GetCurrentSize().GetValue() >= m_sharedBufferStaticQueueSize)
                {
                    m_sharedBufferCurSize = m_sharedBufferCurSize - item;
                    // MLOG("At time " << Simulator::Now() << ": " << this
                    //                 << " Dequeue: current m_sharedBufferCurSize = "
                    //                 << m_sharedBufferCurSize << "; current size of queue "
                    //                 << queueId << " = " << queueDisc->GetCurrentSize());
                }
            }
            NS_LOG_LOGIC("DoDequeue: Packet is sent.");
            return item;
        }
    }
    NS_LOG_LOGIC(this << "DoDequeue: Queues are empty. No packet is sent out.");
    return item;
}

Ptr<const QueueDiscItem>
BucketQueueDisc::DoPeek()
{
    NS_LOG_FUNCTION(this);

    // Queue 0 has the highest priority
    Ptr<const QueueDiscItem> item;

    for (uint32_t i = 0; i < m_numQueues; ++i)
    {
        if ((item = GetQueueDiscClass(i)->GetQueueDisc()->Peek()))
        {
            NS_LOG_LOGIC("Peeked from queue " << i << ": " << item);
            NS_LOG_LOGIC("Number packets queue "
                         << i << ": " << GetQueueDiscClass(i)->GetQueueDisc()->GetNPackets());
            return item;
        }
    }
    NS_LOG_LOGIC("Queues are empty");
    return item;
}

void
BucketQueueDisc::HandleWindow(std::size_t queueId, uint32_t pktPriority)
{
    if (queueId == 0)
    {
        // check queue 1, NOT queue 0
        UpdateLogicWindow(1, pktPriority);
    }
    else if (queueId == m_numQueues - 1)
    {
        UpdateLogicWindow(m_numQueues - 1, pktPriority);
    }
    else
    {
        UpdateLogicWindow(queueId, pktPriority);
        UpdateLogicWindow(queueId + 1, pktPriority);
    }
}

void
BucketQueueDisc::HandleEwma(std::size_t queueId, uint32_t pktPriority)
{
    NS_LOG_FUNCTION(this << queueId << pktPriority);
}

void
BucketQueueDisc::HandleSppifo(std::size_t queueId, uint32_t pktPriority)
{
    NS_LOG_FUNCTION(this << queueId << pktPriority);
    if ((queueId == 0) && (pktPriority < m_queueBounds.at(0)))
    {
        // push-down
        uint32_t rankDiff = m_queueBounds.at(0) - pktPriority;
        for (std::size_t i = 0; i < m_numQueues; ++i)
        {
            m_queueBounds.at(i) -= rankDiff;
        }
    }
    else
    {
        // push-up
        m_queueBounds.at(queueId) = pktPriority;
    }
}

void
BucketQueueDisc::HandlePrioqueue(std::size_t queueId, uint32_t pktPriority)
{
    NS_LOG_FUNCTION(this << queueId << pktPriority);
    // do nothing
}

void
BucketQueueDisc::UpdateLogicWindow(std::size_t queueId, uint32_t pktPriority)
{
    NS_LOG_FUNCTION(this << queueId << pktPriority);
    UpdateWindow(queueId, pktPriority);
    CheckUpdateReady(queueId);
    if (m_readyUpdate.at(queueId))
    {
        uint32_t newQueueBound = ComputeNewQueueBoundWindow(queueId);
        if (CheckNewBound(queueId, newQueueBound))
        {
            m_queueBounds.at(queueId) = newQueueBound;
            m_readyUpdate.at(queueId) = false;      // reset ready for next round update
            m_wndIndexes.at(queueId) = 0;           // reset window index
            m_nPktSeenBeforeUpdate.at(queueId) = 0; // reset counter for seen packets
            m_updateIndexPort++;
            m_updateIndexQueue.at(queueId)++;

            // trace callback of queue bounds
            m_traceQueueBounds(m_queueBounds);
            // if (m_enablePrintQueueBounds)
            // {
            //     PrintQueueBounds();
            // }
        }
        else
        {
            // std::cout << "Invalid queue bound " << std::endl;
        }
    }
}

void
BucketQueueDisc::UpdateWindow(std::size_t queueId, uint32_t pktPriority)
{
    NS_LOG_FUNCTION(this << queueId << pktPriority);
    uint32_t wndIndex = m_wndIndexes.at(queueId);
    m_windows.at(queueId).at(wndIndex) = pktPriority;
    m_wndIndexes.at(queueId) = (wndIndex + 1) % m_wndSize;
    m_nPktSeenBeforeUpdate.at(queueId)++;
}

uint32_t
BucketQueueDisc::ComputeNewQueueBoundWindow(std::size_t queueId)
{
    NS_LOG_FUNCTION(this << queueId);
    if (queueId == 0)
    {
        NS_ABORT_MSG("The highest-priority queue with index 0 has a fixed bound of 0. Its rank "
                     "bound cannot be updated.");
    }
    std::vector<uint32_t> window = m_windows.at(queueId);
    double queueBoundTmp =
        static_cast<double>(std::accumulate(window.begin(), window.end(), 0)) / m_wndSize;
    return static_cast<uint32_t>(std::ceil(queueBoundTmp));
}

bool
BucketQueueDisc::CheckNewBound(std::size_t queueId, uint32_t newBound)
{
    NS_LOG_FUNCTION(this << queueId << newBound);
    if (queueId == 0)
    {
        NS_ABORT_MSG("The highest-priority queue with index 0 has a fixed bound of 0. Its rank "
                     "bound does not need to be checked.");
    }
    // get the rank bound of the next lower-priority queue; used for checking updated bound
    uint32_t boundNextQueue = 0;
    if (queueId == m_numQueues - 1)
    {
        // There is no next lower-priority queue, set to a maximum value
        boundNextQueue = std::numeric_limits<uint32_t>::max();
    }
    else
    {
        boundNextQueue = m_queueBounds.at(queueId + 1);
    }
    return (newBound > m_queueBounds.at(queueId - 1)) && (newBound < boundNextQueue);
}

void
BucketQueueDisc::CheckUpdateReady(std::size_t queueId)
{
    // If queue is already ready for update, do nothing
    if (!m_readyUpdate.at(queueId))
    {
        if (m_updateTriggerMode == UpdateTriggerMode::WINDOW_FULL)
        {
            // the number of newly observed ranks reach the window size --> queue is ready
            // for bound update
            if (m_nPktSeenBeforeUpdate.at(queueId) >= m_wndSize)
            {
                m_readyUpdate.at(queueId) = true;
            }
        }
    }
}

std::pair<uint32_t, uint64_t>
BucketQueueDisc::ComputeInversion(uint32_t pktPrio)
{
    uint32_t nInversions = 0;
    uint64_t inversions = 0;
    for (std::size_t queueId = 0; queueId < m_numQueues; ++queueId)
    {
        for (uint32_t pktPrioTmp : m_wndRanksInQueue.at(queueId))
        {
            if (pktPrio > pktPrioTmp)
            {
                nInversions++;
                inversions += (pktPrio - pktPrioTmp);
            }
        }
    }
    return {nInversions, inversions};
}

void
BucketQueueDisc::UpdateInversionsWindows(uint32_t pktRank)
{
    for (std::size_t queueId = 0; queueId < m_numQueues; ++queueId)
    {
        std::deque<uint32_t>& tmpWndRanksInQueue = m_wndRanksInQueue.at(queueId);
        std::deque<uint32_t>& tmpWndNInversions = m_wndNInversions.at(queueId);
        std::deque<uint32_t>& tmpWndInversions = m_wndInversions.at(queueId);

        for (std::size_t i = 0; i < tmpWndRanksInQueue.size(); ++i)
        {
            uint32_t tmpRank = tmpWndRanksInQueue.at(i);
            if (tmpRank < pktRank)
            {
                tmpWndNInversions.at(i)++;
                tmpWndInversions.at(i) += pktRank - tmpRank;
            }
        }
    }
}

void
BucketQueueDisc::PrintQueueBounds() const
{
    std::cout << "-----------------" << std::endl;
    for (std::size_t i = 0; i < m_numQueues; ++i)
    {
        std::cout << "Queue Bound " << i << ": " << m_queueBounds.at(i) << std::endl;
    }
}

void
BucketQueueDisc::SetStaticQueueBounds()
{
    uint32_t step = m_maxPrio / m_numQueues;
    for (std::size_t i = 0; i < m_numQueues; ++i)
    {
        m_queueBounds.at(i) = i * step;
    }
}

void
BucketQueueDisc::SetOptimalQueueBounds()
{
    std::stringstream ss(m_cutomizedQueueBounds);
    std::string token;
    std::size_t qid = 0;
    while (std::getline(ss, token, '|'))
    {
        if (!token.empty())
        {
            m_queueBounds.at(qid) = std::stoi(token);
            MLOG(std::stoi(token));
        }
        qid++;
    }
    if (qid != m_numQueues)
    {
        NS_ABORT_MSG("BucketQueueDisc: The number of the given cutomized queue bounds does not "
                     "match the given number of queues.");
    }
}

// void
// BucketQueueDisc::AdjustQueueBound(std::size_t queueId, uint32_t pktPriority)
// {
//     NS_LOG_FUNCTION(this << queueId);

//     /******************* Update Sliding Window *******************/
//     // update the sliding window for storing recent packet priorities

//     std::vector<uint32_t> window = m_windows.at(queueId);
//     uint32_t wndIndex = m_wndIndexes.at(queueId);
//     window.at(wndIndex) = pktPriority;
//     m_wndIndexes.at(queueId) = (wndIndex + 1) % m_wndSize;

//     /******************* Compute Inversions *******************/
//     double ewmaSmoothFactor = 0.5;
//     double updateInversion = 0.0;
//     // If the queue bound is updated last time, inversion is reset to 0
//     if (!m_updated.at(queueId))
//     {
//         if (m_updateTriggerMode == UpdateTriggerMode::MIN_PLUS_ONE)
//         {
//             // 0 is the highest priority
//             if (pktPriority < m_lastPktPriorities.at(queueId))
//             {
//                 updateInversion = m_inversions.at(queueId) + 1;
//             }
//             else if (pktPriority > m_lastPktPriorities.at(queueId))
//             {
//                 updateInversion = m_inversions.at(queueId) - 1;
//             }
//             else
//             {
//                 updateInversion = m_inversions.at(queueId);
//             }
//         }
//         else if (m_updateTriggerMode == UpdateTriggerMode::MIN_PLUS_DISCREPANCY)
//         {
//             updateInversion = 0.0;
//         }
//         else if (m_updateTriggerMode == UpdateTriggerMode::MIN_PLUS_DISCREPANCY_EWMA)
//         {
//             updateInversion =
//                 ewmaSmoothFactor * (static_cast<int>(m_lastPktPriorities.at(queueId)) -
//                                     static_cast<int>(pktPriority)) +
//                 (1 - ewmaSmoothFactor) * m_inversions.at(queueId);
//         }
//         else if (m_updateTriggerMode == UpdateTriggerMode::SLIDING_WINDOW)
//         {
//             updateInversion = 0.0;
//         }
//         else
//         {
//             // could be reached, if BucketQueueDisc is not created by factory with attributes
//             NS_ABORT_MSG("The given UpdateTriggerMode " << m_updateTriggerMode
//                                                         << " is not supported");
//         }
//     }
//     m_inversions.at(queueId) = updateInversion;
//     m_lastPktPriorities.at(queueId) = pktPriority;

//     /******************* Check Queue Bounds Update *******************/
//     // check queue bound adjustment
//     uint32_t curInversionThrehold = m_thresholds.at(queueId);
//     NS_LOG_INFO("current threshold: " << curInversionThrehold << " updated inversion: "
//                                       << updateInversion << " Pkt prio: " << pktPriority);
//     if (updateInversion >= curInversionThrehold)
//     {
//         NS_LOG_INFO(this->GetTypeId() << " Queue " << queueId << " " << QUEUE_ACTION_UPDATE
//                                       << ": inversion = " << updateInversion
//                                       << " exceeds the threshold " << curInversionThrehold);
//         // update the queue bound and reset all related values and tags
//         m_updated.at(queueId) = true;
//         m_inversions.at(queueId) = 0.0;
//         std::fill(window.begin(), window.end(), 0);
//     }
//     else
//     {
//         m_updated.at(queueId) = false;
//         m_inversions.at(queueId) = updateInversion;
//     }
// }

bool
BucketQueueDisc::CheckConfig()
{
    NS_LOG_FUNCTION(this);

    if (m_numQueues < 1)
    {
        NS_LOG_ERROR("BucketQueueDisc should have at least a single queue.");
        return false;
    }

    if (GetNInternalQueues() > 0)
    {
        NS_LOG_ERROR("BucketQueueDisc cannot have internal queues");
        return false;
    }

    if (GetNQueueDiscClasses() == 0)
    {
        ObjectFactory factory;
        factory.SetTypeId("ns3::FifoQueueDisc");
        factory.Set("MaxSize", QueueSizeValue(GetMaxSize()));
        for (uint32_t i = 0; i < m_numQueues; i++)
        {
            Ptr<QueueDisc> qd = factory.Create<QueueDisc>();
            qd->Initialize();
            Ptr<QueueDiscClass> c = CreateObject<QueueDiscClass>();
            c->SetQueueDisc(qd);
            AddQueueDiscClass(c);
        }
    }

    /******************* Initialize class variables *******************/
    m_sharedBufferCurSize = QueueSize(GetMaxSize().GetUnit(), 0);
    m_sharedBufferMaxSize = GetMaxSize().GetValue() * m_sharedBufferRatio;
    m_sharedBufferStaticQueueSize = (GetMaxSize().GetValue() - m_sharedBufferMaxSize) / m_numQueues;

    m_queueBounds.resize(m_numQueues, 0);
    if (m_rankStoreMode == RankStoreMode::STATIC)
    {
        SetStaticQueueBounds();
    }
    else if (m_rankStoreMode == RankStoreMode::OPTIMUM)
    {
        if (m_cutomizedQueueBounds.empty())
        {
            NS_LOG_ERROR("BucketQueueDisc: The given cutomized queue bounds string is empty");
            return false;
        }
        SetOptimalQueueBounds();
    }
    m_windows.resize(m_numQueues, std::vector<uint32_t>(m_wndSize, 0));
    m_wndIndexes.resize(m_numQueues, 0);
    m_nPktSeenBeforeUpdate.resize(m_numQueues, 0);
    m_rankEwmas.resize(m_numQueues, 0);
    m_readyUpdate.resize(m_numQueues, false);

    m_updateIndexPort = 0;
    m_updateIndexQueue.resize(m_numQueues, 0);

    // variables for computing rank inversions
    m_wndNInversions.resize(m_numQueues, std::deque<uint32_t>());
    m_wndInversions.resize(m_numQueues, std::deque<uint32_t>());
    m_wndRanksInQueue.resize(m_numQueues, std::deque<uint32_t>());

    // Currently NOT used
    m_thresholds.resize(m_numQueues, m_threshold);
    m_inversions.resize(m_numQueues, 0.0);
    m_updated.resize(m_numQueues, true);
    m_lastPktPriorities.resize(m_numQueues, 0);

    return true;
}

void
BucketQueueDisc::InitializeParams()
{
    NS_LOG_FUNCTION(this);
}
} // namespace ns3