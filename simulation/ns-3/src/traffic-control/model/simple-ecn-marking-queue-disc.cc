
/*
 * Chengbo Zhou 23.09.2025
 */

#include "simple-ecn-marking-queue-disc.h"

#include "ns3/drop-tail-queue.h"
#include "ns3/log.h"
#include "ns3/object-factory.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("SimpleEcnMarkingQueueDisc");

NS_OBJECT_ENSURE_REGISTERED(SimpleEcnMarkingQueueDisc);

TypeId
SimpleEcnMarkingQueueDisc::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::SimpleEcnMarkingQueueDisc")
            .SetParent<QueueDisc>()
            .SetGroupName("TrafficControl")
            .AddConstructor<SimpleEcnMarkingQueueDisc>()
            .AddAttribute("MaxSize",
                          "The max queue size",
                          QueueSizeValue(QueueSize("1000p")),
                          MakeQueueSizeAccessor(&QueueDisc::SetMaxSize, &QueueDisc::GetMaxSize),
                          MakeQueueSizeChecker())
            .AddAttribute(
                "Threshold",
                "The threshold of ECN marking. Set with the percentage of max queue size.",
                DoubleValue(0.1),
                MakeDoubleAccessor(&SimpleEcnMarkingQueueDisc::m_markingTh),
                MakeDoubleChecker<double>(0.0));
    return tid;
}

SimpleEcnMarkingQueueDisc::SimpleEcnMarkingQueueDisc()
    : QueueDisc(QueueDiscSizePolicy::SINGLE_INTERNAL_QUEUE)
{
    NS_LOG_FUNCTION(this);
}

SimpleEcnMarkingQueueDisc::~SimpleEcnMarkingQueueDisc()
{
    NS_LOG_FUNCTION(this);
}

bool
SimpleEcnMarkingQueueDisc::DoEnqueue(Ptr<QueueDiscItem> item)
{
    NS_LOG_FUNCTION(this << item);

    if (GetCurrentSize() + item > GetMaxSize())
    {
        NS_LOG_LOGIC("Queue full -- dropping pkt");
        DropBeforeEnqueue(item, LIMIT_EXCEEDED_DROP);
        return false;
    }

    if (GetCurrentSize() + item > m_markingThQueueSize)
    {
        if (Mark(item, "Simple ECN marking (exceeding queue occupancy threshold)"))
        {
            NS_LOG_LOGIC("Mark packet with ECN");
            // MLOG("Mark packet with ECN");
        }
        else
        {
            NS_LOG_LOGIC("ECN marking failed");
        }
    }

    bool retval = GetInternalQueue(0)->Enqueue(item);
    // If Queue::Enqueue fails, QueueDisc::DropBeforeEnqueue is called by the
    // internal queue because QueueDisc::AddInternalQueue sets the trace callback

    NS_LOG_LOGIC("Number packets " << GetInternalQueue(0)->GetNPackets());

    NS_LOG_LOGIC("Number bytes " << GetInternalQueue(0)->GetNBytes());

    return retval;
}

Ptr<QueueDiscItem>
SimpleEcnMarkingQueueDisc::DoDequeue()
{
    NS_LOG_FUNCTION(this);

    Ptr<QueueDiscItem> item = GetInternalQueue(0)->Dequeue();

    if (!item)
    {
        NS_LOG_LOGIC("Queue empty");
        return nullptr;
    }

    return item;
}

Ptr<const QueueDiscItem>
SimpleEcnMarkingQueueDisc::DoPeek()
{
    NS_LOG_FUNCTION(this);

    Ptr<const QueueDiscItem> item = GetInternalQueue(0)->Peek();

    if (!item)
    {
        NS_LOG_LOGIC("Queue empty");
        return nullptr;
    }

    return item;
}

bool
SimpleEcnMarkingQueueDisc::CheckConfig()
{
    NS_LOG_FUNCTION(this);
    if (GetNQueueDiscClasses() > 0)
    {
        NS_LOG_ERROR("SimpleEcnMarkingQueueDisc cannot have classes");
        return false;
    }

    if (GetNPacketFilters() > 0)
    {
        NS_LOG_ERROR("SimpleEcnMarkingQueueDisc needs no packet filter");
        return false;
    }

    if (GetNInternalQueues() == 0)
    {
        // add a DropTail queue
        AddInternalQueue(
            CreateObjectWithAttributes<DropTailQueue<QueueDiscItem>>("MaxSize",
                                                                     QueueSizeValue(GetMaxSize())));
    }

    if (GetNInternalQueues() != 1)
    {
        NS_LOG_ERROR("SimpleEcnMarkingQueueDisc needs 1 internal queue");
        return false;
    }

    m_markingThQueueSize = QueueSize(GetMaxSize().GetUnit(), GetMaxSize().GetValue() * m_markingTh);
    return true;
}

void
SimpleEcnMarkingQueueDisc::InitializeParams()
{
    NS_LOG_FUNCTION(this);
}

} // namespace ns3
