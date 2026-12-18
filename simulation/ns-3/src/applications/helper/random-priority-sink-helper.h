/*
 * Chengbo Zhou 02.07.2025
 */

#ifndef RANDOM_PRIORITY_SINK_HELPER_H
#define RANDOM_PRIORITY_SINK_HELPER_H

#include "ns3/application-helper.h"

namespace ns3
{

class RandomPrioritySinkHelper : public ApplicationHelper
{
  public:
    /**
     * Create a RandomPrioritySinkHelper to make it easier to work with RandomPrioritySink
     *
     * @param protocol the name of the protocol to use to receive traffic
     *        This string identifies the socket factory type used to create
     *        sockets for the applications.  A typical value would be
     *        ns3::TcpSocketFactory.
     * @param address the address of the sink,
     *
     */
    RandomPrioritySinkHelper(const std::string& protocol,
                             const Address& address,
                             const std::string outputDir,
                             const std::string outputFile);
};

} // namespace ns3

#endif /* RANDOM_PRIORITY_SINK_HELPER_H */