
/*
 * Chengbo Zhou 02.07.2025
 */

#ifndef RANDOM_PRIORITY_SINK_H
#define RANDOM_PRIORITY_SINK_H

#include "sink-application.h"

#include <cstdint>
#include <filesystem>
#include <sstream>

namespace fs = std::filesystem;

namespace ns3
{

class Socket;
class Packet;

class RandomPrioritySink : public SinkApplication
{
  public:
    static TypeId GetTypeId();
    RandomPrioritySink();
    RandomPrioritySink(std::string outputDir, std::string outputFile);

    ~RandomPrioritySink() override;

    /**
     * @return pointer to listening socket
     */
    Ptr<Socket> GetListeningSocket() const;

    /**
     * @return list of pointers to accepted sockets
     */
    std::list<Ptr<Socket>> GetAcceptedSockets() const;

  protected:
    void DoDispose() override;
    void DoInitialize() override;

  private:
    void StartApplication() override;
    void StopApplication() override;

    void InitializeOutputFile();

    /**
     * @brief Handle a packet received by the application
     * @param socket the receiving socket
     */
    void HandleRead(Ptr<Socket> socket);
    /**
     * @brief Handle an incoming connection
     * @param socket the incoming connection socket
     * @param from the address the connection is from
     */
    void HandleAccept(Ptr<Socket> socket, const Address& from);
    /**
     * @brief Handle an connection close
     * @param socket the connected socket
     */
    void HandlePeerClose(Ptr<Socket> socket);
    /**
     * @brief Handle an connection error
     * @param socket the connected socket
     */
    void HandlePeerError(Ptr<Socket> socket);

    /**
     * @brief Packet received: assemble byte stream to extract SeqTsSizeHeader
     * @param p received packet
     * @param from from address
     * @param localAddress local address
     *
     * The method assembles a received byte stream and extracts SeqTsSizeHeader
     * instances from the stream to export in a trace source.
     */
    void PacketReceived(const Ptr<Packet>& p, const Address& from, const Address& localAddress);

    /********************* Chengbo Functions *********************/

    /*
     * Store the CSV results.
     */
    bool StoreResults(const std::string& str, bool appendMode);

    Ptr<Socket> m_socket;  //!< Socket
    Ptr<Socket> m_socket6; //!< IPv6 Socket (used if only port is specified)

    // In the case of TCP, each socket accept returns a new socket, so the
    // listening socket is stored separately from the accepted sockets
    std::list<Ptr<Socket>> m_socketList; //!< the accepted sockets

    TypeId m_tid; //!< Protocol TypeId

    std::string m_outputDir;  // the output directory
    std::string m_outputFile; // the output file name
    fs::path m_outputPath;    // the output file path

    uint32_t m_batchSize; // number of packets in a batch for storing results intermediately
    uint32_t m_nPktBatch; // number of packets received in a batch

    std::ostringstream m_outputStr; // output string for storing all packet metadata
    bool m_outputTrue;
};
} // namespace ns3

#endif