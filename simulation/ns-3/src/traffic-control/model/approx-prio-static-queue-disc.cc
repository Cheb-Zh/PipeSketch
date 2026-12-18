/*
 * Author: Chengbo Zhou
 * Data: 2026.06.05
 */

#include "approx-prio-static-queue-disc.h"

#include "ns3/string.h"

#include <sstream>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("ApproxPrioStaticQueueDisc");
NS_OBJECT_ENSURE_REGISTERED(ApproxPrioStaticQueueDisc);

TypeId
ApproxPrioStaticQueueDisc::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::ApproxPrioStaticQueueDisc")
            .SetParent<ApproxPrioQueueDisc>()
            .SetGroupName("TrafficControl")
            .AddConstructor<ApproxPrioStaticQueueDisc>()
            .AddAttribute("QueueBounds",
                          "Set the queue bounds from the given cutomized values. Values should be "
                          "provided in string and are seperated by the '|' character.",
                          StringValue(""),
                          MakeStringAccessor(&ApproxPrioStaticQueueDisc::m_staticQueueBoundsString),
                          MakeStringChecker());
    return tid;
}

ApproxPrioStaticQueueDisc::ApproxPrioStaticQueueDisc()
{
    NS_LOG_FUNCTION(this);
}

ApproxPrioStaticQueueDisc::~ApproxPrioStaticQueueDisc()
{
    NS_LOG_FUNCTION(this);
}

void
ApproxPrioStaticQueueDisc::UpdateQueueBounds(uint32_t pktPriority, uint32_t qid)
{
}

void
ApproxPrioStaticQueueDisc::InitializeOthers()
{
    // initialize the static queue bounds
    std::stringstream ss(m_staticQueueBoundsString);
    std::string token;
    std::size_t qid = 0;

    while (std::getline(ss, token, '|'))
    {
        if (!token.empty())
        {
            SetQueueBound(qid, std::stoi(token));
            std::stringstream log_msg;
            log_msg << "ApproxPrioStaticQueueDisc: Queue bound " << qid << ": " << token;
            MLOG(log_msg.str());
        }
        qid++;
    }
    if (qid != m_numPrioQueues)
    {
        NS_ABORT_MSG(
            "ApproxPrioStaticQueueDisc: The number of the given cutomized queue bounds does not "
            "match the given number of queues for approximating priority quueing.");
    }
}
} // namespace ns3
