/*
 * Author: Chengbo Zhou
 * Data: 2026.06.09
 */

#include "approx-prio-sppifo-queue-disc.h"

#include "ns3/string.h"

#include <sstream>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("ApproxPrioSppifoQueueDisc");
NS_OBJECT_ENSURE_REGISTERED(ApproxPrioSppifoQueueDisc);

TypeId
ApproxPrioSppifoQueueDisc::GetTypeId()
{
    static TypeId tid = TypeId("ns3::ApproxPrioSppifoQueueDisc")
                            .SetParent<ApproxPrioQueueDisc>()
                            .SetGroupName("TrafficControl")
                            .AddConstructor<ApproxPrioSppifoQueueDisc>();
    return tid;
}

ApproxPrioSppifoQueueDisc::ApproxPrioSppifoQueueDisc()
{
    NS_LOG_FUNCTION(this);
}

ApproxPrioSppifoQueueDisc::~ApproxPrioSppifoQueueDisc()
{
    NS_LOG_FUNCTION(this);
}

void
ApproxPrioSppifoQueueDisc::UpdateQueueBounds(uint32_t pktPriority, uint32_t qid)
{
    NS_LOG_FUNCTION(this << pktPriority << qid);
    auto bound0 = GetQueueBound(0);
    if ((qid == 0) && (pktPriority < bound0))
    {
        // push-down
        int32_t rankDiff = pktPriority - bound0;
        for (std::size_t qid = 0; qid < m_numPrioQueues; ++qid)
        {
            SetQueueBoundWithDiff(qid, rankDiff);
        }
    }
    else
    {
        // push-up
        SetQueueBound(qid, pktPriority);
    }
}

} // namespace ns3
