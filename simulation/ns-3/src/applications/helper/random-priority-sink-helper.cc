/*
 * Chengbo Zhou 02.07.2025
 */

#include "random-priority-sink-helper.h"

#include "ns3/string.h"

namespace ns3
{

RandomPrioritySinkHelper::RandomPrioritySinkHelper(const std::string& protocol,
                                                   const Address& address,
                                                   const std::string outputDir,
                                                   const std::string outputFile)
    : ApplicationHelper("ns3::RandomPrioritySink")
{
    m_factory.Set("Protocol", StringValue(protocol));
    m_factory.Set("Local", AddressValue(address));
    m_factory.Set("OutputDir", StringValue(outputDir));
    m_factory.Set("OutputFile", StringValue(outputFile));
}

} // namespace ns3
