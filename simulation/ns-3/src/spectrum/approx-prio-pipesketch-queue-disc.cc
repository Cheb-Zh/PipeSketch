/*
 * Author: Chengbo Zhou
 * Data: 2026.06.09
 */

#include "approx-prio-pipesketch-queue-disc.h"

#include "ns3/string.h"

#include <cmath>
#include <sstream>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("ApproxPrioPipesketchQueueDisc");
NS_OBJECT_ENSURE_REGISTERED(ApproxPrioPipesketchQueueDisc);

TypeId
ApproxPrioPipesketchQueueDisc::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::ApproxPrioPipesketchQueueDisc")
            .SetParent<ApproxPrioQueueDisc>()
            .SetGroupName("TrafficControl")
            .AddConstructor<ApproxPrioPipesketchQueueDisc>()
            .AddAttribute("ValueBitWidth",
                          "Bit width of input values.",
                          UintegerValue(32),
                          MakeUintegerAccessor(&ApproxPrioPipesketchQueueDisc::m_valueBitWidth),
                          MakeUintegerChecker<uint32_t>(1))
            .AddAttribute("FactorA",
                          "The value of factor A.",
                          UintegerValue(32),
                          MakeUintegerAccessor(&ApproxPrioPipesketchQueueDisc::m_factorA),
                          MakeUintegerChecker<uint32_t>(1))
            .AddAttribute("WndSize",
                          "Size of each window in packet.",
                          UintegerValue(100),
                          MakeUintegerAccessor(&ApproxPrioPipesketchQueueDisc::m_wndSize),
                          MakeUintegerChecker<uint32_t>(1))
            .AddAttribute("NumWnds",
                          "Number of windows.",
                          UintegerValue(5),
                          MakeUintegerAccessor(&ApproxPrioPipesketchQueueDisc::m_numWnds),
                          MakeUintegerChecker<uint32_t>(1));
    return tid;
}

ApproxPrioPipesketchQueueDisc::ApproxPrioPipesketchQueueDisc()
{
    NS_LOG_FUNCTION(this);
}

ApproxPrioPipesketchQueueDisc::~ApproxPrioPipesketchQueueDisc()
{
    NS_LOG_FUNCTION(this);
}

void
ApproxPrioPipesketchQueueDisc::UpdateQueueBounds(uint32_t pktPriority, uint32_t qid)
{
    NS_LOG_FUNCTION(this << pktPriority << qid);

    // compute bucket index
    uint32_t bucketId = std::ceil(std::log(pktPriority) / std::log(m_gamma));
    ++m_bucketWnds.at(m_wndIndex).at(bucketId);
    auto& wndPktCount = ++m_wndPktCounts.at(m_wndIndex);

    // trigger update
    if (wndPktCount >= m_wndSize)
    {
        // update global buckets
        auto& curBuckets = m_bucketWnds.at(m_wndIndex);
        for (std::size_t i = 0; i < m_numBuckets; ++i)
        {
            m_globalBuckets.at(i) += curBuckets.at(i);
        }

        // trace the number of windows that have been filled up at least once.
        if (m_numWndSeen != m_numWnds)
        {
            m_numWndSeen++;
        }

        ComputeAndUpdateQueueBounds();
        IncrementUpdateIndexPort();
        // PrintQueueBounds();

        // reset buckets in the next window
        m_wndIndex = (m_wndIndex + 1) % m_numWnds;
        auto& nextBuckets = m_bucketWnds.at(m_wndIndex);
        for (std::size_t i = 0; i < m_numBuckets; ++i)
        {
            m_globalBuckets.at(i) -= nextBuckets.at(i);
        }
        m_wndPktCounts.at(m_wndIndex) = 0;
        std::fill(nextBuckets.begin(), nextBuckets.end(), 0);
    }
}

void
ApproxPrioPipesketchQueueDisc::InitializeOthers()
{
    NS_LOG_FUNCTION(this);

    m_gamma = std::pow(2, 1 / static_cast<double>(m_factorA));
    uint32_t maxVal = std::pow(2, m_valueBitWidth) - 1;
    // bucket with the highest index is used to count the number of values of zero.
    m_numBuckets = std::ceil(std::log(maxVal) / std::log(m_gamma)) + 1;
    m_wndIndex = 0;

    uint32_t numQueues = GetNumQueues();

    m_bucketWnds.resize(m_numWnds, std::vector<uint32_t>(m_numBuckets, 0));
    m_wndPktCounts.resize(m_numWnds, 0);
    m_globalBuckets.resize(m_numBuckets, 0);
    m_quantileTargets.resize(numQueues, 0);

    // intialize the quantile targets.
    double baseValue = 1 / static_cast<double>(numQueues);
    for (std::size_t i = 1; i < numQueues; ++i)
    {
        m_quantileTargets.at(i) = baseValue * i;
    }

    m_numWndSeen = 0;
}

void
ApproxPrioPipesketchQueueDisc::ComputeAndUpdateQueueBounds()
{
    NS_LOG_FUNCTION(this);
    // update queue bounds. Queue 0 has a fixed bound of 0.
    uint32_t pktNumSum = m_wndSize * m_numWndSeen;
    // start with the bucket count for values equal to zero
    uint32_t globalCount = m_globalBuckets.at(m_numBuckets - 1);
    uint32_t bucketIndex = 0;
    for (std::size_t qid = 1; qid < GetNumQueues(); ++qid)
    {
        uint32_t curQuantileTarget = m_quantileTargets.at(qid) * pktNumSum;
        while (globalCount < curQuantileTarget)
        {
            globalCount += m_globalBuckets.at(bucketIndex);
            bucketIndex++;
        }

        uint32_t newBound =
            static_cast<uint32_t>(std::ceil(2 * std::pow(m_gamma, bucketIndex) / (m_gamma + 1)));

        SetQueueBound(qid, newBound);
    }
}

} // namespace ns3
