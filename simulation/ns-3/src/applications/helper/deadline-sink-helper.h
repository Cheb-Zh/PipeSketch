/**
 * Author: Chengbo Zhou
 * Data: 2026.07.18
 */

#ifndef DEADLINE_SINK_HELPER_H
#define DEADLINE_SINK_HELPER_H

#include "ns3/application-helper.h"

namespace ns3
{

/**
 * @ingroup packetsink
 * @brief A helper to make it easier to instantiate an ns3::DeadlineSink
 * on a set of nodes.
 */
class DeadlineSinkHelper : public ApplicationHelper
{
  public:
    /**
     * Create a DeadlineSinkHelper to make it easier to work with DeadlineSink
     *
     * @param protocol the name of the protocol to use to receive traffic
     *        This string identifies the socket factory type used to create
     *        sockets for the applications.  A typical value would be
     *        ns3::TcpSocketFactory.
     * @param address the address of the sink,
     *
     */
    DeadlineSinkHelper(const std::string& protocol,
                       const Address& address,
                       const std::string outputDir,
                       const std::string outputFile);
};

} // namespace ns3

#endif /* DEADLINE_SINK_HELPER_H */
