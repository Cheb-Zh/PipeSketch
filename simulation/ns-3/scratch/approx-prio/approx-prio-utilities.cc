/*
 * Author: Chengbo Zhou
 * Data: 2026.06.07
 */

#include "approx-prio-utilities.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace ns3
{
/***************************** Utilities *****************************/
/*********************************************************************/
void
LowercaseString(std::string& str)
{
    std::transform(str.begin(), str.end(), str.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
}

double
GetExponentialBound(double mean, double prob)
{
    double bound = 0;
    if ((prob > 0) || (prob < 1))
    {
        bound = -mean * std::log(1 - prob);
    }
    return bound;
}

/************************** Trace Callbacks PointToPointNetDevice **************************/
/*******************************************************************************************/

/************************** PointToPointNetDevice Common **************************/
void
PointToPointNetDeviceMacTxCallback(Ptr<const Packet> packet)
{
    std::cout << Simulator::Now() << " " << packet << " arrived at MAC" << std::endl;
}

void
PointToPointNetDevicePhyTxBeginCallback(Ptr<const Packet> packet)
{
    std::cout << Simulator::Now() << "Packet size = " << packet->GetSize() << std::endl;
}

void
PointToPointNetDevicePhyTxEndCallback(Ptr<const Packet> packet)
{
    std::cout << Simulator::Now() << " " << packet << " has been sent at PHY" << std::endl;
}

void
PointToPointNetDevicePhyTxDropCallback(Ptr<const Packet> packet)
{
    std::cout << Simulator::Now() << "Packet size = " << packet->GetSize() << std::endl;
}

void
PointToPointNetDevicePhyTxEndCallbackPktCount(uint64_t& pktCount, Ptr<const Packet> packet)
{
    pktCount++;
    // std::cout << "Pkt count: " << pktCount << std::endl;
}

} // namespace ns3