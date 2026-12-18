
/*
 * Chengbo Zhou 29.06.2025
 */
#ifndef RANDOM_PRIORITY_APPLICATION_H
#define RANDOM_PRIORITY_APPLICATION_H

#include "source-application.h"

#include "ns3/data-rate.h"
#include "ns3/event-id.h"
#include "ns3/random-variable-stream.h"
#include "ns3/traced-callback.h"
#include "ns3/traced-value.h"

#include <cstdint>

namespace ns3
{

class Socket;
class Packet;

class RandomPriorityApplication : public SourceApplication
{
  public:
    static TypeId GetTypeId();

    RandomPriorityApplication();
    ~RandomPriorityApplication() override;

    Ptr<Socket> GetSocket() const;
    int64_t AssignStreams(int64_t stream) override;

  protected:
    void DoDispose() override;

  private:
    void StartApplication() override;
    void StopApplication() override;

    // Cancel all pending events
    void CancelEvents();

    void ScheduleNextTx();
    void SendPacket();

    Ptr<Socket> m_socket;                    // Associated socket
    TypeId m_SocketTid;                      // Type of socket used
    DataRate m_avgRate;                      // average rate for generating packets
    uint32_t m_pktSize;                      // Size of packet
    Ptr<RandomVariableStream> m_rngPriority; // rng for packet priority
    int64_t m_rngPriorityStreamNum;          // stream number of rng for packet priority
    Ptr<RandomVariableStream> m_rngIst;      // rng for packet IST (Inter-send time)
    Ptr<Packet> m_unsentPacket;              // Unsent packet cached for future attempt
    uint32_t m_minPriority;                  // minimum priority that a packte can carry
    uint32_t m_maxPriority;                  // maximum priority that a packte can carry
    uint32_t m_numPktSent;                   // number of packets sent
    EventId m_sendEvent;                     //!< Event id of pending "send packet" event

    /// Traced Callback: transmitted packets.
    TracedCallback<Ptr<const Packet>> m_txTrace;

    /// Callbacks for tracing the packet Tx events, includes source and destination addresses
    TracedCallback<Ptr<const Packet>, const Address&, const Address&> m_txTraceWithAddresses;
};

} // namespace ns3

#endif