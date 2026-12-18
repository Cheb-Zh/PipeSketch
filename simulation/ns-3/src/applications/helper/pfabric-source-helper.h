
/*
 * Chengbo Zhou 25.08.2025
 */

#ifndef PFABRIC_SOURCE_HELPER
#define PFABRIC_SOURCE_HELPER

#include "ns3/application-helper.h"

#include <cstdint>

namespace ns3
{
class PfabricSourceHelper : public ApplicationHelper
{
  public:
    PfabricSourceHelper(const std::string& protocol, const Address& address);
    void SetFlowInfo(const uint64_t flowId, const uint64_t flowCreationTs);
};
} // namespace ns3

#endif