
/*
 * Chengbo Zhou 29.06.2025
 */

#include "random-priority-application-multi-prio-helper.h"

#include "ns3/random-priority-application-multi-prio.h"
#include "ns3/string.h"
#include "ns3/uinteger.h"

namespace ns3
{

RandomPriorityApplicationMultiPrioHelper::RandomPriorityApplicationMultiPrioHelper(
    const std::string& protocol,
    const Address& address)
    : ApplicationHelper("ns3::RandomPriorityApplicationMultiPrio")
{
    m_factory.Set("Protocol", StringValue(protocol));
    m_factory.Set("Remote", AddressValue(address));
}

void
RandomPriorityApplicationMultiPrioHelper::SetRndPrioAppConfig(std::string dataRate,
                                                              const std::string& IstDist,
                                                              uint32_t prioRngSwitchStep,
                                                              uint32_t minPriority,
                                                              uint32_t maxPriority,
                                                              uint32_t packetSize)
{
    m_factory.Set("DataRate", DataRateValue(DataRate(dataRate)));
    m_factory.Set("PrioRngSwitchStep", UintegerValue(prioRngSwitchStep));
    m_factory.Set("IstDistribution", StringValue(IstDist));
    m_factory.Set("MinPriority", UintegerValue(minPriority));
    m_factory.Set("MaxPriority", UintegerValue(maxPriority));
    m_factory.Set("PacketSize", UintegerValue(packetSize));
}

} // namespace ns3