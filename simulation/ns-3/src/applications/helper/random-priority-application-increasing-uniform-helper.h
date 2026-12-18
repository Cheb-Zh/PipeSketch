
/*
 * Chengbo Zhou 2026.09.07
 */

#ifndef RANDOM_PRIORITY_APPLICATION_INCREASING_UNIFORM_HELPER_H
#define RANDOM_PRIORITY_APPLICATION_INCREASING_UNIFORM_HELPER_H

#include "ns3/application-helper.h"
#include "ns3/data-rate.h"

#include <stdint.h>

namespace ns3
{
class RandomPriorityApplicationIncreasingUniformHelper : public ApplicationHelper
{
  public:
    RandomPriorityApplicationIncreasingUniformHelper(const std::string& protocol,
                                                     const Address& address);

    void SetRndPrioAppConfig(std::string dataRate,
                             const std::string& IstDist,
                             uint32_t minPriorityFirst,
                             uint32_t maxPriorityFirst,
                             uint32_t minPrioritySecond,
                             uint32_t maxPrioritySecond,
                             Time TimeOffset,
                             Time SimDuration,
                             uint32_t packetSize = 512);
};
} // namespace ns3

#endif