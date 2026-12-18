/**
 * Author: Chengbo Zhou
 * Data: 2026.07.18
 */

#ifndef DEADLINE_SOURCE_HELPER
#define DEADLINE_SOURCE_HELPER

#include "ns3/application-helper.h"

#include <cstdint>

namespace ns3
{
class DeadlineSourceHelper : public ApplicationHelper
{
  public:
    DeadlineSourceHelper(const std::string& protocol, const Address& address);
    void SetFlowInfo(uint64_t flowId, uint64_t flowCreationTs, uint32_t flowDeadline);
};
} // namespace ns3

#endif