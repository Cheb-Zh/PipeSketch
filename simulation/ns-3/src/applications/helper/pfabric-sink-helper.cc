
/*
 * Chengbo Zhou 02.09.2025
 */

/*
 * Copyright (c) 2008 INRIA
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Author: Mathieu Lacage <mathieu.lacage@sophia.inria.fr>
 */

#include "pfabric-sink-helper.h"

#include "ns3/string.h"

namespace ns3
{

PfabricSinkHelper::PfabricSinkHelper(const std::string& protocol,
                                     const Address& address,
                                     const std::string outputDir,
                                     const std::string outputFile)
    : ApplicationHelper("ns3::PfabricSink")
{
    m_factory.Set("Protocol", StringValue(protocol));
    m_factory.Set("Local", AddressValue(address));
    m_factory.Set("OutputDir", StringValue(outputDir));
    m_factory.Set("OutputFile", StringValue(outputFile));
}

} // namespace ns3
