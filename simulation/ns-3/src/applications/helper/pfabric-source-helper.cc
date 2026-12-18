
/*
 * Chengbo Zhou 25.08.2025
 */

#include "pfabric-source-helper.h"

#include "ns3/pfabric-source.h"
#include "ns3/string.h"
#include "ns3/uinteger.h"

namespace ns3
{

PfabricSourceHelper::PfabricSourceHelper(const std::string& protocol, const Address& address)
    : ApplicationHelper("ns3::PfabricSource")
{
    m_factory.Set("Protocol", StringValue(protocol));
    m_factory.Set("Remote", AddressValue(address));
}

void
PfabricSourceHelper::SetFlowInfo(const uint64_t flowId, const uint64_t flowCreationTs)
{
    m_factory.Set("FlowId", UintegerValue(flowId));
    m_factory.Set("FlowCreationTs", UintegerValue(flowCreationTs));
}

} // namespace ns3