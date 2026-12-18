/**
 * Author: Chengbo Zhou
 * Data: 2026.07.18
 */

#include "deadline-source-helper.h"

#include "ns3/pfabric-source.h"
#include "ns3/string.h"
#include "ns3/uinteger.h"

namespace ns3
{

DeadlineSourceHelper::DeadlineSourceHelper(const std::string& protocol, const Address& address)
    : ApplicationHelper("ns3::DeadlineSource")
{
    m_factory.Set("Protocol", StringValue(protocol));
    m_factory.Set("Remote", AddressValue(address));
}

void
DeadlineSourceHelper::SetFlowInfo(uint64_t flowId, uint64_t flowCreationTs, uint32_t flowDeadline)
{
    m_factory.Set("FlowId", UintegerValue(flowId));
    m_factory.Set("FlowCreationTs", UintegerValue(flowCreationTs));
    m_factory.Set("FlowDeadline", UintegerValue(flowDeadline));
}

} // namespace ns3