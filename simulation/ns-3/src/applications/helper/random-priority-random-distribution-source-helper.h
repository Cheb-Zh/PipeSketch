/*
 * Author: Chengbo Zhou
 * Data: 2026.06.22
 */

#ifndef RANDOM_PRIORITY_RANDOM_DISTRIBUTION_SOURCE_HELPER_H
#define RANDOM_PRIORITY_RANDOM_DISTRIBUTION_SOURCE_HELPER_H

#include "ns3/application-helper.h"
#include "ns3/data-rate.h"

#include <stdint.h>

namespace ns3
{
class RandomPriorityRandomDistributionSourceHelper : public ApplicationHelper
{
  public:
    RandomPriorityRandomDistributionSourceHelper(const std::string& protocol,
                                                 const Address& address);

    void SetAppConfig(std::string dataRate,
                      uint32_t minPriority,
                      uint32_t maxPriority,
                      uint32_t packetSize,
                      const std::string& IstDist,
                      double prioRngSwitchProb,
                      int64_t streamBaseId);
};
} // namespace ns3

#endif