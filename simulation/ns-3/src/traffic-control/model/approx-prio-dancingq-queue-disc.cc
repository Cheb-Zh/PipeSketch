/*
 * Author: Chengbo Zhou
 * Data: 2026.06.05
 */

#include "approx-prio-dancingq-queue-disc.h"

#include "ns3/string.h"

#include <iomanip>
#include <limits>
#include <sstream>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("ApproxPrioDancingqQueueDisc");
NS_OBJECT_ENSURE_REGISTERED(ApproxPrioDancingqQueueDisc);

TypeId
ApproxPrioDancingqQueueDisc::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::ApproxPrioDancingqQueueDisc")
            .SetParent<ApproxPrioQueueDisc>()
            .SetGroupName("TrafficControl")
            .AddConstructor<ApproxPrioDancingqQueueDisc>()
            .AddAttribute("WindowSize",
                          "Size (in packets) of the sliding window",
                          UintegerValue(20),
                          MakeUintegerAccessor(&ApproxPrioDancingqQueueDisc::m_wndSize),
                          MakeUintegerChecker<uint32_t>());
    return tid;
}

ApproxPrioDancingqQueueDisc::ApproxPrioDancingqQueueDisc()
{
    NS_LOG_FUNCTION(this);
}

ApproxPrioDancingqQueueDisc::~ApproxPrioDancingqQueueDisc()
{
    NS_LOG_FUNCTION(this);
    // MLOG("NumValidUpdates: " << m_numValidUpdates);
    // MLOG("NumInvalidUpdates: " << m_numInvalidUpdates);
    // std::ostringstream invalidUpdateRatio;
    // invalidUpdateRatio << std::fixed << std::setprecision(9)
    //                    << static_cast<double>(m_numInvalidUpdates) /
    //                           (m_numValidUpdates + m_numInvalidUpdates);
    // MLOG("PercInvalidUpdates: " << invalidUpdateRatio.str());
    // PrintUpdateIndexQueue();
}

void
ApproxPrioDancingqQueueDisc::UpdateQueueBounds(uint32_t pktPriority, uint32_t qid)
{
    NS_LOG_FUNCTION(this << pktPriority << qid);
    // only update the queue 1 if the queue 0 is used to enqueue the packet
    if (qid == 0)
    {
        UpdateObservationWindow(pktPriority, 1);
    }
    else if (qid == m_numPrioQueues - 1)
    {
        UpdateObservationWindow(pktPriority, qid);
    }
    else
    {
        UpdateObservationWindow(pktPriority, qid);
        UpdateObservationWindow(pktPriority, qid + 1);
    }
}

void
ApproxPrioDancingqQueueDisc::InitializeOthers()
{
    NS_LOG_FUNCTION(this);
    if (m_numPrioQueues < 2)
    {
        NS_LOG_ERROR("ApproxPrioDancingqQueueDisc should have at least 2 queues.");
    }
    m_windows.resize(m_numPrioQueues, 0);
    m_nPktSeenBeforeUpdate.resize(m_numPrioQueues, 0);
    m_numValidUpdates = 0;
    m_numInvalidUpdates = 0;
}

void
ApproxPrioDancingqQueueDisc::UpdateObservationWindow(uint32_t pktPriority, uint32_t qid)
{
    NS_LOG_FUNCTION(this << pktPriority << qid);

    auto& pktPrioSum = m_windows.at(qid);
    pktPrioSum += pktPriority;
    auto& pktCount = m_nPktSeenBeforeUpdate.at(qid);
    ++pktCount;
    // trigger update if pktCount >= m_wndSize
    if (pktCount >= m_wndSize)
    {
        // NOTE: The new queue bound must be rounded up to the next integer value!!!
        uint32_t newBound =
            static_cast<uint32_t>(std::ceil(static_cast<double>(pktPrioSum) / m_wndSize));
        // check the validity of the new bound
        uint32_t boundPrevQueue = GetQueueBound(qid - 1);
        uint32_t boundNextQueue = std::numeric_limits<uint32_t>::max();
        if (qid != (m_numPrioQueues - 1))
        {
            boundNextQueue = GetQueueBound(qid + 1);
        }
        if ((newBound > boundPrevQueue) && (newBound < boundNextQueue))
        {
            SetQueueBound(qid, newBound);
            IncrementUpdateIndexPort();
            IncrementUpdateIndexQueue(qid);
            ++m_numValidUpdates;
        }
        else
        {
            ++m_numInvalidUpdates;
        }
        // reset the observation window
        pktPrioSum = 0;
        pktCount = 0;
    }
}

} // namespace ns3
