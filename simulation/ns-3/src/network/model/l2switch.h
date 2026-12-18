#ifndef L2SWITCH_H
#define L2SWITCH_H

#include "ns3/core-module.h"
#include "ns3/object.h"

namespace ns3
{
class L2Switch : public Object
{
  public:
    static TypeId GetTypeId();
};
} // namespace ns3
#endif /* L2SWITCH_H */
