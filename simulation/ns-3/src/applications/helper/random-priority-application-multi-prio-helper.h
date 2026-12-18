
/*
 * Chengbo Zhou 29.06.2025
 */

#ifndef RANDOM_PRIORITY_APPLICATION_MULTI_PRIO_HELPER_H
#define RANDOM_PRIORITY_APPLICATION_MULTI_PRIO_HELPER_H

#include "ns3/application-helper.h"
#include "ns3/data-rate.h"

#include <stdint.h>

namespace ns3
{
class RandomPriorityApplicationMultiPrioHelper : public ApplicationHelper
{
  public:
    RandomPriorityApplicationMultiPrioHelper(const std::string& protocol, const Address& address);

    void SetRndPrioAppConfig(std::string dataRate,
                             const std::string& IstDist,
                             uint32_t prioRngSwitchStep,
                             uint32_t minPriority,
                             uint32_t maxPriority,
                             uint32_t packetSize = 512);
};
} // namespace ns3

#endif