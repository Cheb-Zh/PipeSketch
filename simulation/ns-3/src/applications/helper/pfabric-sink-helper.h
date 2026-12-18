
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

#ifndef PFABRIC_SINK_HELPER_H
#define PFABRIC_SINK_HELPER_H

#include "ns3/application-helper.h"

namespace ns3
{

/**
 * @ingroup packetsink
 * @brief A helper to make it easier to instantiate an ns3::PfabricSink
 * on a set of nodes.
 */
class PfabricSinkHelper : public ApplicationHelper
{
  public:
    /**
     * Create a PfabricSinkHelper to make it easier to work with PfabricSink
     *
     * @param protocol the name of the protocol to use to receive traffic
     *        This string identifies the socket factory type used to create
     *        sockets for the applications.  A typical value would be
     *        ns3::TcpSocketFactory.
     * @param address the address of the sink,
     *
     */
    PfabricSinkHelper(const std::string& protocol,
                      const Address& address,
                      const std::string outputDir,
                      const std::string outputFile);
};

} // namespace ns3

#endif /* PFABRIC_SINK_HELPER_H */
