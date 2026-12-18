/**
 * Author: Chengbo Zhou
 * Data: 2026.07.18
 */

#ifndef DEADLINE_SINK_H
#define DEADLINE_SINK_H

#include "sink-application.h"

#include <cstdint>
#include <filesystem>
#include <map>
#include <sstream>

namespace fs = std::filesystem;

#define MLOG(msg) std::cout << msg << std::endl

namespace ns3
{

class Socket;
class Packet;

class DeadlineSink : public SinkApplication
{
    // store the flow information
    struct FlowInfo
    {
        uint64_t flowId{0};
        uint32_t flowDeadline{0};
        uint64_t CreationTs{0};
        uint64_t startTs{0};
        uint64_t endTs{0};
        uint64_t flowSize{0};
        uint64_t recFlowSize{0}; // flow size received so far
        bool firstPktSeen{false};
        bool completed{false};
    };

  public:
    static TypeId GetTypeId();
    DeadlineSink();
    DeadlineSink(std::string outputDir, std::string outputFile);

    ~DeadlineSink() override;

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

    /********************* Chengbo Functions *********************/

    /**
     * @brief Update the output string by the given flow info.
     *
     * @param flowInfo The flow information stored in m_flowInfos.
     */
    void UpdateOutputStr(FlowInfo& flowInfo);

    /**
     * @brief Store the flow information results into the output file if the batch size is reached.
     *
     */
    void CheckStoreResults();

    /**
     * @brief Store the CSV results.
     *
     * @param str The string to write into the output file.
     * @param appendMode True if requires Append mode for writing.
     */
    bool StoreResults(const std::string& str, bool appendMode);

    /**
     * @brief Print flow information
     */
    void PrintFlowInfo(FlowInfo& flowInfo);

    inline static std::string CSV_HEADER =
        "FlowId,FlowDeadline,CreationTsNs,StartTsNs,EndTsNs,FlowSize,RemainingFlowSize\n";

    Ptr<Socket> m_socket;  //!< Socket
    Ptr<Socket> m_socket6; //!< IPv6 Socket (used if only port is specified)

    // In the case of TCP, each socket accept returns a new socket, so the
    // listening socket is stored separately from the accepted sockets
    std::list<Ptr<Socket>> m_socketList; //!< the accepted sockets

    TypeId m_tid; //!< Protocol TypeId

    std::string m_outputDir;  //!< the output directory
    std::string m_outputFile; //!< the output file name
    fs::path m_outputPath;    //!< the output file path

    uint32_t m_batchSize;  //!< number of flows in a batch for storing results intermediately
    uint32_t m_nFlowBatch; //!< current number of flows received in a batch

    std::ostringstream m_outputStr; //!< output string for storing all packet metadata

    std::map<Ptr<Socket>, FlowInfo> m_flowInfos; //!< flow statistics
};
} // namespace ns3

#endif