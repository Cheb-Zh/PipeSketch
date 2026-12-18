
/*
 * Chengbo Zhou 01.07.2025
 */

#ifndef PACKET_METADATA_TAG_H
#define PACKET_METADATA_TAG_H

#include "tag.h"

#include <any>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

namespace ns3
{
class PacketMetadataTag : public Tag
{
  public:
    static TypeId GetTypeId();

    PacketMetadataTag();
    ~PacketMetadataTag() override;

    std::vector<std::pair<std::string, std::function<std::any()>>> GetFuncs() const;

    /*
     * Get the metadata string for an entry in CSV file
     */
    void AppendCsvEntry(std::ostringstream& oss) const;

    // compo setter for creation, enqueue, dequeue, update
    void SetCreationMetadata(uint64_t creationTimestamp,
                             uint64_t creationPriority,
                             uint64_t creationPktIndex);

    void SetEnqueueMetadata(uint64_t enqTimestamp,
                            uint32_t enqQueueId,
                            uint32_t enqQueueDepth,
                            uint32_t enqNPktDrop,
                            uint32_t enqQueueBound,
                            uint32_t enqQueueBoundNext);
    void SetDequeueMetadata(uint64_t deqTimestamp,
                            uint32_t deqQueueDepth,
                            uint32_t deqNInversion,
                            uint64_t deqInversions);

    void SetUpdateMetadata(uint32_t updateIndexPort,
                           uint32_t updateIndexThis,
                           uint32_t updateIndexNext);

    // Setter and Getter for creation metadata
    void SetCreationTimestamp(uint64_t creationTimestamp);
    void SetCreationPriority(uint32_t creationPriority);
    void SetCreationPktIndex(uint64_t creationPktIndex);

    uint64_t GetCreationTimestamp() const;
    uint32_t GetCreationPriority() const;
    uint64_t GetCreationPktIndex() const;

    // Setter and Getter for enqueue metadata
    void SetEnqTimestamp(uint64_t enqTimestamp);
    void SetEnqQueueId(uint32_t enqQueueId);
    void SetEnqQueueDepth(uint32_t enqQueueDepth);
    void SetEnqNPktDrop(uint32_t enqNPktDrop);
    void SetEnqQueueBound(uint32_t enqQueueBound);

    uint64_t GetEnqTimestamp() const;
    uint32_t GetEnqQueueId() const;
    uint32_t GetEnqQueueDepth() const;
    uint32_t GetEnqNPktDrop() const;
    uint32_t GetEnqQueueBound() const;

    // Setter and Getter for dequeue metadata
    void SetDeqTimestamp(uint64_t deqTimestamp);
    void SetDeqQueueDepth(uint32_t deqQueueDepth);

    uint64_t GetDeqTimestamp() const;
    uint32_t GetDeqQueueDepth() const;

    // Setter and Getter for update metadata
    // void SetUpdateInversion(double updateInversion);
    // void SetUpdateThreshold(uint32_t updateThreshold);
    // void SetUpdateTrue(uint16_t updateTrue);
    void SetUpdateIndexPort(uint32_t updateIndexPort);
    void SetUpdateIndexThis(uint32_t updateIndexThis);
    void SetUpdateIndexNext(uint32_t updateIndexNext);

    // double GetUpdateInversion() const;
    // uint32_t GetUpdateThreshold() const;
    // uint16_t GetUpdateTrue() const;
    uint32_t GetUpdateIndexPort() const;
    uint32_t GetUpdateIndexThis() const;
    uint32_t GetUpdateIndexNext() const;

    // override functions
    TypeId GetInstanceTypeId() const override;
    uint32_t GetSerializedSize() const override;
    void Serialize(TagBuffer i) const override;
    void Deserialize(TagBuffer i) override;
    void Print(std::ostream& os) const override;

    inline static std::string CSV_HEADER =
        "CreationTimestamp,CreationPriority,CreationPktIndex,"
        "EnqTimestamp,EnqQueueId,EnqQueueDepth,EnqNPktDrop,EnqQueueBound,EnqQueueBoundNext,"
        "DeqTimestamp,DeqQueueDepth,DeqNInversion,DeqInversions,"
        "UpdateIndexPort,UpdateIndexThis,UpdateIndexNext\n";

  private:
    /*
     * Register all getter functions. It is called during reading all values of this tag.
     */
    // void RegisterGetterFuncs();

    std::vector<std::pair<std::string, std::function<std::any()>>> m_getterFuncs;

    /*
     * Packet metadata. Please following the steps below to add a new metadta field.
     * - Add the class member variable
     * - Add the corresponding setter and getter function
     * - Append it in the corresponding compo setter function
     * - Append it in Constructer in .cc file
     * - Append it in RegisterGetterFuncs function
     * - Append it in Print function
     * - Append it in GetSerializedSize, Serialize, and Deserialize functions
     * - Append it in AppendCsvEntry function
     * - Append it in CSV_HEADER member variable
     */

    // creation metadata
    uint64_t m_creationTimestamp; // in nanosecond
    uint32_t m_creationPriority;
    uint64_t m_creationPktIndex; // packt index

    // enqueue metadata
    uint64_t m_enqTimestamp;      // in nanosecond
    uint32_t m_enqQueueId;        // queue id for enqueuing
    uint32_t m_enqQueueDepth;     // queue depth in packets of the queue used for enqueuing
    uint32_t m_enqNPktDrop;       // number of packet dropped in the entire egress port
    uint32_t m_enqQueueBound;     // bound of the used queue
    uint32_t m_enqQueueBoundNext; // bound of the next lower-priority queue

    // dequeue metadata
    uint64_t m_deqTimestamp;  // in nanosecond
    uint32_t m_deqQueueDepth; // queue depth in packets while dequeuing
    uint32_t m_deqNInversion; // number of inversions while dequeuing
    uint64_t m_deqInversions; // inversions while dequeuing

    // queue bound update metadata
    // double m_updateInversion;   // the current inversion in the used queue
    // uint32_t m_updateThreshold; // inversion threshold of the used queue
    // uint16_t m_updateTrue;      // 0 if the queue bound does not need to be updated, otherwise 1
    uint32_t m_updateIndexPort; // update index for all queues
    uint32_t m_updateIndexThis; // update index for the used queue
    uint32_t m_updateIndexNext; // update index for the next lower-priority queue
};

} // namespace ns3

#endif