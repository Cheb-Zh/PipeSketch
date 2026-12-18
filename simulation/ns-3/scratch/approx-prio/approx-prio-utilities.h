/*
 * Author: Chengbo Zhou
 * Data: 2026.06.07
 */

#ifndef APPROX_PRIO_UTILITIES_H
#define APPROX_PRIO_UTILITIES_H

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/internet-module.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/traffic-control-module.h"

#include <string>

namespace ns3
{

/***************************** Utilities *****************************/
/*********************************************************************/
/**
 * @brief Lowercase a given string.
 *
 */
void LowercaseString(std::string& str);

/**
 * @brief Compute the maximum value for the given mean and probability mass under an exponential
 * distribution.
 *
 * @return the maximum value or the bound used in ns3 for a random variable following exponential
 * distribution.
 */
double GetExponentialBound(double mean, double prob);

/************************** Trace Callbacks PointToPointNetDevice **************************/
/*******************************************************************************************/

/************************** PointToPointNetDevice Common **************************/

/*
 * Trace callback function of PointToPointNetDevice->MacTx
 * Target: all
 */
void PointToPointNetDeviceMacTxCallback(Ptr<const Packet> packet);

/*
 * Trace callback function of PointToPointNetDevice->PhyTxBegin
 * Target: all
 */
void PointToPointNetDevicePhyTxBeginCallback(Ptr<const Packet> packet);

/*
 * Trace callback function of PointToPointNetDevice->PhyTxEnd
 * Target: all
 */
void PointToPointNetDevicePhyTxEndCallback(Ptr<const Packet> packet);

/*
 * Trace callback function of PointToPointNetDevice->PhyTxDrop
 * Target: all
 */
void PointToPointNetDevicePhyTxDropCallback(Ptr<const Packet> packet);

/*
 * Bound trace callback function of PointToPointNetDevice->PhyTxDrop with extra parameter pktCount
 * used to count the number of packets sent out by PHY
 * Target: all
 */
void PointToPointNetDevicePhyTxEndCallbackPktCount(uint64_t& pktCount, Ptr<const Packet> packet);

} // namespace ns3

#endif
