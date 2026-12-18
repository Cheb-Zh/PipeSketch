
/*
 * Chengbo Zhou 2026.09.07
 */

#include "random-priority-application-increasing-uniform-helper.h"

#include "ns3/random-priority-application-increasing-uniform.h"
#include "ns3/string.h"
#include "ns3/uinteger.h"

namespace ns3
{

RandomPriorityApplicationIncreasingUniformHelper::RandomPriorityApplicationIncreasingUniformHelper(
    const std::string& protocol,
    const Address& address)
    : ApplicationHelper("ns3::RandomPriorityApplicationIncreasingUniform")
{
    m_factory.Set("Protocol", StringValue(protocol));
    m_factory.Set("Remote", AddressValue(address));
}

void
RandomPriorityApplicationIncreasingUniformHelper::SetRndPrioAppConfig(std::string dataRate,
                                                                      const std::string& IstDist,
                                                                      uint32_t minPriorityFirst,
                                                                      uint32_t maxPriorityFirst,
                                                                      uint32_t minPrioritySecond,
                                                                      uint32_t maxPrioritySecond,
                                                                      Time TimeOffset,
                                                                      Time SimDuration,
                                                                      uint32_t packetSize)
{
    m_factory.Set("DataRate", DataRateValue(DataRate(dataRate)));
    m_factory.Set("IstDistribution", StringValue(IstDist));
    m_factory.Set("MinPriorityFirst", UintegerValue(minPriorityFirst));
    m_factory.Set("MaxPriorityFirst", UintegerValue(maxPriorityFirst));
    m_factory.Set("MinPrioritySecond", UintegerValue(minPrioritySecond));
    m_factory.Set("MaxPrioritySecond", UintegerValue(maxPrioritySecond));
    m_factory.Set("TimeOffset", TimeValue(TimeOffset));
    m_factory.Set("SimDuration", TimeValue(SimDuration));
    m_factory.Set("PacketSize", UintegerValue(packetSize));
}

} // namespace ns3