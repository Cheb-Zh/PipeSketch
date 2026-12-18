/**
 * Author: Chengbo Zhou
 * Data: 2026.07.18
 */

#include "deadline-sink-helper.h"

#include "ns3/string.h"

namespace ns3
{

DeadlineSinkHelper::DeadlineSinkHelper(const std::string& protocol,
                                       const Address& address,
                                       const std::string outputDir,
                                       const std::string outputFile)
    : ApplicationHelper("ns3::DeadlineSink")
{
    m_factory.Set("Protocol", StringValue(protocol));
    m_factory.Set("Local", AddressValue(address));
    m_factory.Set("OutputDir", StringValue(outputDir));
    m_factory.Set("OutputFile", StringValue(outputFile));
}

} // namespace ns3
