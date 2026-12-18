/*
 * Author: Chengbo Zhou
 * Data: 2026.06.22
 */

#include "random-priority-random-distribution-source-helper.h"

#include "ns3/random-priority-random-distribution-source.h"
#include "ns3/string.h"
#include "ns3/uinteger.h"

namespace ns3
{

RandomPriorityRandomDistributionSourceHelper::RandomPriorityRandomDistributionSourceHelper(
    const std::string& protocol,
    const Address& address)
    : ApplicationHelper("ns3::RandomPriorityRandomDistributionSource")
{
    m_factory.Set("Protocol", StringValue(protocol));
    m_factory.Set("Remote", AddressValue(address));
}

void
RandomPriorityRandomDistributionSourceHelper::SetAppConfig(std::string dataRate,
                                                           uint32_t minPriority,
                                                           uint32_t maxPriority,
                                                           uint32_t packetSize,
                                                           const std::string& IstDist,
                                                           double prioRngSwitchProb,
                                                           int64_t streamBaseId)
{
    m_factory.Set("DataRate", DataRateValue(DataRate(dataRate)));
    m_factory.Set("MinPriority", UintegerValue(minPriority));
    m_factory.Set("MaxPriority", UintegerValue(maxPriority));
    m_factory.Set("PacketSize", UintegerValue(packetSize));
    m_factory.Set("IstDistribution", StringValue(IstDist));
    m_factory.Set("PrioRngSwitchProb", DoubleValue(prioRngSwitchProb));
    m_factory.Set("StreamBaseId", IntegerValue(streamBaseId));
}

} // namespace ns3