
/*
 * Chengbo Zhou 14.08.2025
 */
#ifndef RANDOM_PRIORITY_APPLICATION_MULTI_PRIO_H
#define RANDOM_PRIORITY_APPLICATION_MULTI_PRIO_H

#include "source-application.h"

#include "ns3/data-rate.h"
#include "ns3/event-id.h"
#include "ns3/random-variable-stream.h"
#include "ns3/traced-callback.h"
#include "ns3/traced-value.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace ns3
{

class Socket;
class Packet;

/**
 * @brief Generate packet following Poisson process. Each packet carries a priority value
 * drawn from distributions changing every PrioRngSwitchStep pacekts across the distributions
 * initialized in InitPrioRngs().
 */

class RandomPriorityApplicationMultiPrio : public SourceApplication
{
  public:
    static TypeId GetTypeId();

    RandomPriorityApplicationMultiPrio();
    ~RandomPriorityApplicationMultiPrio() override;

    Ptr<Socket> GetSocket() const;
    int64_t AssignStreams(int64_t stream) override;

  protected:
    void DoDispose() override;

  private:
    void StartApplication() override;
    void StopApplication() override;

    /**
     * @brief Cancel all pending events
     */
    void CancelEvents();

    /**
     * @brief Schedule the next even for sending a pacekt.
     */
    void ScheduleNextTx();

    /**
     * @brief Generate a packet carrying a random priority value.
     */
    void SendPacket();

    /**
     * @brief Initialize the list of RNGs for packet priority generation
     */
    void InitPrioRngs();

    /**
     * @brief Get the packet priority drawn from the currently active distribution,
     */
    uint32_t GetPktPriority();

    Ptr<Socket> m_socket;                              // Associated socket
    TypeId m_SocketTid;                                // Type of socket used
    DataRate m_avgRate;                                // average rate for generating packets
    uint32_t m_pktSize;                                // Size of packet
    std::vector<Ptr<RandomVariableStream>> m_prioRngs; // rng list for packet priority
    uint32_t m_rngIndex;                               // index of the unsed rng
    bool m_bimodelState;                               // state to control the bimodel distribution
    Ptr<RandomVariableStream> m_uniformRng;
    Ptr<RandomVariableStream> m_normalRng;
    Ptr<RandomVariableStream> m_normalBimodelRng;
    Ptr<RandomVariableStream> m_exponRng;

    uint32_t m_prioRngSwitchStep; // step for switching the priority rng (unit: number of packets)

    Ptr<RandomVariableStream> m_rngIst; // rng for packet IST (Inter-send time)
    Ptr<Packet> m_unsentPacket;         // Unsent packet cached for future attempt
    uint32_t m_minPriority;             // minimum priority that a packte can carry
    uint32_t m_maxPriority;             // maximum priority that a packte can carry
    uint32_t m_numPktSent;              // number of packets sent
    EventId m_sendEvent;                //!< Event id of pending "send packet" event

    /// Traced Callback: transmitted packets.
    TracedCallback<Ptr<const Packet>> m_txTrace;

    /// Callbacks for tracing the packet Tx events, includes source and destination addresses
    TracedCallback<Ptr<const Packet>, const Address&, const Address&> m_txTraceWithAddresses;
};

} // namespace ns3

#endif