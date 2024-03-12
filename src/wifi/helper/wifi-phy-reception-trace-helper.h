/*
 * Copyright (c) 2023 University of Washington
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#ifndef WIFI_PHY_RECEPTION_TRACE_HELPER_H
#define WIFI_PHY_RECEPTION_TRACE_HELPER_H

#include "ns3/node.h"
#include "ns3/nstime.h"
#include "ns3/object.h"
#include "ns3/ptr.h"
#include "ns3/type-id.h"
#include "ns3/wifi-mac-header.h"
#include "ns3/wifi-mac.h"
#include "ns3/wifi-phy-common.h"
#include "ns3/wifi-phy-state.h"
#include "ns3/wifi-ppdu.h"
#include "ns3/wifi-spectrum-signal-parameters.h"

#include <iosfwd>
#include <optional>
#include <stdint.h>
#include <string>

namespace ns3
{

/**
 * @struct WifiPhyTraceStatistics
 * @brief Keeps track of PHY layer trace statistics.
 *
 * This structure stores various statistics related to the Physical Layer (PHY) of the Wi-Fi
 * communication, including the number of successful and failed PPDU and MPDU receptions.
 */
struct WifiPhyTraceStatistics
{
    uint64_t m_numOverlappingPpdu{
        0}; ///< Number of PPDUs that overlapped in time with at least one other PPDU.
    uint64_t m_numNonOverlappingPpdu{
        0}; ///< Number of PPDUs that did not overlap in time with any other PPDU.
    uint64_t m_numPpduFailed{0};  ///< Number of failed PPDU receptions.
    uint64_t m_numPpduSuccess{0}; ///< Number of successfully received PPDUs.
    uint64_t m_numMpduSuccess{0}; ///< Number of successfully received MPDUs.
    uint64_t m_numMpduFailed{0};  ///< Number of failed MPDU receptions.
    std::map<WifiPhyRxfailureReason, uint64_t> m_ppduDropReasons; ///< Counts of the drop reasons
};

/**
 * @struct WifiPpduReceptionRecord
 * @brief Structure representing a received PPDU (Physical Protocol Data Unit) in a Wi-Fi network.
 *
 * This structure contains various details about the received PPDU, such as signal strength,
 * identifiers for the sender and receiver, timing information, and reception status.
 */
struct WifiPpduReceptionRecord
{
    Ptr<const WifiPpdu> m_ppdu{nullptr}; ///< Pointer to the received PPDU.
    double m_rssi{0};                    ///< Received Signal Strength Indicator (RSSI) in dBm.
    uint64_t m_rxTag{0};                 ///< Unique tag for the reception of this PPDU.
    uint32_t m_receiverId{0};            ///< Node ID of the receiver.
    uint32_t m_senderId{0};              ///< Node ID of the sender.
    Time m_startTime;                    ///< Start time of the PPDU reception.
    Time m_endTime;                      ///< End time of the PPDU reception.
    WifiPhyRxfailureReason m_reason{
        WifiPhyRxfailureReason::UNKNOWN}; ///< Reason for reception failure, if any.
    std::vector<WifiPpduReceptionRecord>
        m_overlappingPpdu; ///< List of PPDUs that overlapped in time with this reception.
    std::vector<bool> m_statusPerMpdu; ///< Reception status for each MPDU within the PPDU.
    int m_linkId;                      ///< The linkID belonging to this record
    int m_senderDeviceId;              ///< DeviceID of Sender
};

class NetDevice;
class NodeContainer;
class NetDeviceContainer;
class Packet;
class Mac48Address;
class WifiMode;

// Forward declaration
class WifiPhyReceptionTraceSink;

/**
 * @class WifiPhyReceptionTraceHelper
 * @brief Assists in tracing and analyzing Wi-Fi Physical Layer (PHY) receptions.
 *
 * The WifiPhyReceptionTraceHelper class can be used to instrument Wi-Fi nodes (or devices, or
 * links) to keep track of the reception of Wi-Fi signals, and in particular, whether they overlap
 * (collide) with one another.  The implementation maintains reception records within internal
 * data structures, and statistics or full reception records can be queried.
 *
 * The class provides functionality to connect traces to all nodes and WifiNetDevices within scope,
 * enabling the capture of all Physical Protocol Data Units (PPDUs) received. It also
 * allows for the collection and retrieval of statistics related to successful and failed receptions
 * of PPDUs and MAC Protocol Data Units (MPDUs).
 *
 * Key features include:
 * - Enabling trace connections to capture reception data.
 * - Starting and stopping the collection of statistics at specified times.
 * - Resetting the collected data for fresh starts in data collection.
 * - Accessing detailed reception records for further analysis.
 *
 * Usage involves connecting to desired nodes or devices, (optionally) managing the
 * collection period with start, stop, and reset methods, and finally, accessing the collected
 * statistics or reception records.
 */
class WifiPhyReceptionTraceHelper
{
  public:
    /**
     * Constructor.
     */
    WifiPhyReceptionTraceHelper();

    /**
     * Enables trace collection for all nodes and WifiNetDevices in the specified NodeContainer.
     * @param nodes The NodeContainer to which traces are to be connected.
     * @param MacToNodeMap (optional) A mapping from MAC address to node ID. If not provided, a
     * mapping is built automatically.
     */
    void Enable(NodeContainer nodes, const std::map<Mac48Address, uint32_t>& MacToNodeMap = {});

    /**
     * Retrieves current statistics of successful and failed PPDUs and MPDUs receptions,
     * for all nodes, devices, and links that have been enabled.
     *
     * Statistics are compiled for the current observation window, which extends to the
     * trace helper start time or last reset time (whichever is later) until the last
     * stop time or the current time (whichever is earlier).
     *
     * @return A WifiPhyTraceStatistics object containing current reception statistics.
     */
    WifiPhyTraceStatistics GetStatistics();

    /**
     * Retrieves reception statistics for a given node, device, and link.
     * @param node Ptr to Node.
     * @param deviceId Device identifier (optional, defaults to 0).
     * @param linkId Link identifier (optional, defaults to 0).
     * @return WifiPhyTraceStatistics object with current reception stats.
     */
    WifiPhyTraceStatistics GetStatistics(Ptr<Node> node, uint32_t deviceId = 0, int linkId = 0);

    /**
     * Retrieves reception statistics for a given node, device, and link.
     * @param nodeId Node identifier.
     * @param deviceId Device identifier (optional, defaults to 0).
     * @param linkId Link identifier (optional, defaults to 0).
     * @return WifiPhyTraceStatistics object with current reception stats.
     */
    WifiPhyTraceStatistics GetStatistics(uint32_t nodeId, uint32_t deviceId = 0, int linkId = 0);

    /**
     * Starts the collection of statistics from a specified start time.
     * @param startTime The time to start collecting statistics.
     */
    void Start(Time startTime);

    /**
     * Stops the collection of statistics at a specified time.
     * @param stopTime The time to stop collecting statistics.
     */
    void Stop(Time stopTime);

    /**
     * Resets the current statistics, clearing all counts and PPDU records.
     */
    void Reset();

    /**
     * Accesses a vector of saved and completed PPDU reception records.
     * @return A constant reference to a vector of WifiPpduReceptionRecord instances.
     */
    const std::vector<WifiPpduReceptionRecord>& GetPpduReceptionRecords() const;

    /**
     * Accesses PPDU reception records for a specific node, device, and link.
     * @param nodeId The ID of the node.
     * @param deviceId The ID of the WifiNetDevice (optional, defaults to 0).
     * @param linkId The ID of the link (optional, defaults to 0).
     * @return A reference to a vector of WifiPpduReceptionRecord instances.
     */
    const std::vector<WifiPpduReceptionRecord>& GetPpduReceptionRecords(uint32_t nodeId,
                                                                        uint32_t deviceId = 0,
                                                                        int linkId = 0) const;

    /**
     * Print statistics for all nodes, devices, and links during the collection period.
     */
    void PrintStatistics();

    /**
     * Prints statistics collected in the period for a specific node, device, and link.
     * @param node Ptr to Node.
     * @param deviceId Device identifier (optional, defaults to 0).
     * @param linkId Link identifier (optional, defaults to 0).
     */
    void PrintStatistics(Ptr<Node> node, uint32_t deviceId = 0, int linkId = 0);

    /**
     * Prints statistics collected in the period for a specific node, device, and link.
     * @param nodeId Node identifier.
     * @param deviceId Device identifier (optional, defaults to 0).
     * @param linkId Link identifier (optional, defaults to 0).
     */
    void PrintStatistics(uint32_t nodeId, uint32_t deviceId = 0, int linkId = 0);

  private:
    Ptr<WifiPhyReceptionTraceSink> m_traceSink; ///< Pointer to the current trace sink object.
};

/**
 * @class WifiPhyReceptionTraceSink
 * @brief Sink class for capturing and analyzing PHY layer reception events in Wi-Fi networks.
 *
 * The WifiPhyReceptionTraceSink class acts as a comprehensive sink for events related to the
 * reception of signals at the Physical Layer (PHY) of Wi-Fi networks. It is designed to facilitate
 * the detailed analysis and tracing of reception activities, and the management of reception data
 * across nodes, devices, and links. This class supports the capture and analysis of detailed
 * reception records, including successful and failed receptions, and offers capabilities to
 * manage the collection of reception statistics.
 *
 * Features include:
 * - Unique tag generation for tracking individual reception events.
 * - Access to detailed PPDU reception records for analysis.
 * - Management of reception statistics collection through start, stop, and reset operations.
 * - Mapping of MAC addresses to node IDs for network element identification.
 * - Handling of PHY signal transmission and reception events for detailed outcome logging.
 * - Tracking and analysis of overlapping reception events for interference assessment.
 */
class WifiPhyReceptionTraceSink : public Object
{
  public:
    /**
     * Constructor.
     */
    WifiPhyReceptionTraceSink();

    /**
     * Retrieves the TypeId of the class.
     * @return The TypeId of the WifiPhyReceptionTraceSink class.
     */
    static TypeId GetTypeId();

    /**
     * @brief Nested class for generating unique tags for received frames.
     *
     * This auxiliary class is responsible for generating unique identifiers for each received
     * frame, ensuring that each reception event can be distinguished. The unique
     * tags facilitate the association of reception records with specific reception events,
     * enhancing the ability to perform detailed analysis of the PHY layer's performance.
     */
    class UniqueTagGenerator
    {
      public:
        /**
         * Constructor.
         */
        UniqueTagGenerator();

        /**
         * Generates a unique tag for a received frame. Uses an internal counter and a set of
         * previously used tags to ensure that each generated tag is unique, allowing accurate
         * tracking of received frames.
         * @param number The PID to generate a unique tag for.
         * @return uint64_t The generated unique tag.
         */
        uint64_t generateUniqueTag(uint64_t number);

      private:
        uint64_t counter;            ///< Counter to help generate unique tags.
        std::set<uint64_t> usedTags; ///< Set of already used tags.
    };

    UniqueTagGenerator m_tagGenerator; ///< Instance of UniqueTagGenerator used for generating
                                       ///< unique reception tags.

    /**
     * Provides access to all saved and completed PPDU reception records across all nodes,
     * WifiNetDevices, and links.
     * @return A constant reference to a vector of WifiPpduReceptionRecord instances.
     */
    const std::vector<WifiPpduReceptionRecord>& DoGetPpduReceptionRecords() const;

    /**
     * Provides access to PPDU reception records for a specific node, device, and link.
     * @param nodeId The ID of the node.
     * @param deviceId The ID of the WifiNetDevice (optional, defaults to 0).
     * @param linkId The ID of the link (optional, defaults to 0).
     * @return A constant reference to a vector of WifiPpduReceptionRecord instances.
     */
    const std::vector<WifiPpduReceptionRecord>& DoGetPpduReceptionRecords(uint32_t nodeId,
                                                                          uint32_t deviceId = 0,
                                                                          int linkId = 0) const;

    /**
     * Creates a vector with all completed WiFi reception records to be returned by the
     * DoGetPpduReceptionRecords(). This is only called if no specific node, device or link is
     * provided.
     */
    void CreateVectorFromRecords();

    /**
     * Retrieves the frequency and channel number used by a specific link.
     * @param node The node ID.
     * @param deviceID The device ID of the WifiNetDevice.
     * @param link The link ID.
     * @return A pair containing the channel number (uint8_t) and frequency (uint16_t).
     */
    std::pair<uint8_t, uint16_t> GetChannelInfo(uint32_t node, uint32_t deviceID, int link);

    /**
     * Provides a custom mapping of MAC addresses to intended receiver node IDs. This mapping is
     * crucial for identifying the nodes involved in reception events based on their MAC addresses,
     * facilitating the analysis of network dynamics at the PHY layer.
     * @param MacAddressToNodeIdMap A mapping from MAC addresses to node IDs.
     */
    void SetMapMacAddressToNodeId(std::map<Mac48Address, uint32_t> MacAddressToNodeIdMap);

    /**
     * Starts the statistics collection period from a specified start time. Ongoing PPDUs when this
     * method is called will be counted towards this statistics collection period.
     */
    void DoStart();

    /**
     * Stops the statistics collection period at a specified time. This method ensures that
     * incomplete PPDUs at the end of the collection period are not included in the current
     * statistics count.
     */
    void DoStop();

    /**
     * Resets the statistics collection, clearing all counts and discarding all fully completed PPDU
     * records. This allows for a fresh start in data collection and analysis.
     */
    void DoReset();

    /**
     * Translates a context string to a link ID, facilitating the association of events with
     * specific links in the network.
     * @param context The context string.
     * @return The link ID associated with the context.
     */
    int ContextToLinkId(std::string context);

    /**
     * Translates a context string to a device ID, enabling the identification of devices involved
     * in reception events based on context information.
     * @param context The context string.
     * @return The device ID associated with the context.
     */
    int ContextToDeviceId(std::string context);

    /**
     * Translates a context string to a node ID.
     * @param context The context string to translate.
     * @return The corresponding node ID, facilitating the identification of the node involved in a
     * reception event.
     */
    uint32_t ContextToNodeId(std::string context);

    /**
     * Populates the mapping of MAC addresses to node IDs for a given set of nodes.
     * @param nodes The container of nodes for which to populate the MAC address to node ID mapping.
     */
    void MapMacAddressesToNodeIds(NodeContainer nodes);

    /**
     * Handles the event of a PHY signal transmission.
     * @param context The context string, providing situational information about the transmission.
     * @param ppdu The Wi-Fi PPDU being transmitted.
     * @param txVector The transmission vector, detailing the parameters of the transmission.
     */
    void PhySignalTransmission(std::string context,
                               Ptr<const WifiPpdu> ppdu,
                               WifiTxVector txVector);

    /**
     * Handles the event of a PHY signal arrival.
     * @param context The context string, offering contextual information about the signal
     * reception.
     * @param signal The received signal parameters, detailing the characteristics of the arriving
     * signal.
     * @param signalType The type of the signal, distinguishing between different signal categories.
     * @param senderNodeId The ID of the node sending the signal, providing insight into the source
     * of the signal.
     * @param rxPower The power level at which the signal was received, indicating the signal's
     * strength.
     * @param duration The duration of the signal, offering temporal information about the reception
     * event.
     */
    void SpectrumPhySignalArrival(std::string context,
                                  Ptr<const SpectrumSignalParameters> signal,
                                  bool signalType,
                                  uint32_t senderNodeId,
                                  double rxPower,
                                  Time duration);

    /**
     * Handles the event of a PHY signal arrival.
     * @param context The context string, offering contextual information about the signal
     * reception.
     * @param ppdu The received PPDU.
     * @param rxPower The power level at which the signal was received, indicating the signal's
     * strength.
     * @param duration The duration of the signal, offering temporal information about the reception
     * event.
     */
    void YansPhySignalArrival(std::string context,
                              Ptr<const WifiPpdu> ppdu,
                              double rxPower,
                              Time duration);

    /**
     * Maps nodes to links and channels, creating a structured association between network
     * elements and their communication channels. This mapping is essential for understanding
     * what frequency and channel number is used for a given link.
     * @param nodes NodeContainer of all nodes whose MAC address is going to be link to their
     * NodeID.
     */
    void MapNodeToLinkToChannel(NodeContainer nodes);

    /**
     * Returns statistics on the count of successful and failed PPDUs and MPDUs across all nodes,
     * devices, and links.
     * @return A WifiPhyTraceStatistics object containing the current statistics. This method does
     * not reset the collected statistics, allowing for continuous accumulation of data over time.
     */
    WifiPhyTraceStatistics DoGetAllStatistics();

    /**
     * Returns statistics on the count of successful and failed PPDUs and MPDUs across all nodes,
     * devices, and links.
     * @param nodeId The node ID from which to get the statistics.
     * @param deviceId The device ID from which to get the statistics.
     * @param linkId The link ID from which to get the statistics.
     * @return A WifiPhyTraceStatistics object containing the current statistics. This method does
     * not reset the collected statistics, allowing for continuous accumulation of data over time.
     */
    WifiPhyTraceStatistics DoGetStatistics(uint32_t nodeId, uint32_t deviceId, int linkId);

    /**
     * Updates the information for signals currently being received by a node.
     * @param nodeId The node ID for which to update the reception information.
     * @param deviceId The device ID on the node for which to update the information.
     * @param linkId The link ID associated with the ongoing reception.
     */
    void UpdateCurrentlyReceivedSignal(uint32_t nodeId, uint32_t deviceId, int linkId);

    /**
     * Records the outcome of a PPDU transmission, including the signal info, and the success or
     * failure status of each MPDU within the PPDU.
     * @param context Descriptive context for the PPDU outcome.
     * @param ppdu Pointer to the PPDU whose outcome is being recorded.
     * @param signal Information about the received signal.
     * @param txVector The transmission vector used for the PPDU.
     * @param statusPerMpdu A vector indicating the success (true) or failure (false) of each MPDU.
     */
    void PpduOutcome(std::string context,
                     Ptr<const WifiPpdu> ppdu,
                     RxSignalInfo signal,
                     WifiTxVector txVector,
                     std::vector<bool> statusPerMpdu);

    /**
     * Logs the drop of a PPDU at the PHY layer, detailing the context and reason for the drop.
     * @param context Descriptive context for the PPDU drop.
     * @param ppdu Pointer to the PPDU that was dropped.
     * @param reas The reason for the PPDU drop, represented as a WifiPhyRxfailureReason.
     */
    void PhyPpduDrop(std::string context, Ptr<const WifiPpdu> ppdu, WifiPhyRxfailureReason reas);

    /**
     * Handles the end of a PHY reception event, logging the conclusion of a reception and its
     * associated details.
     * @param nodeId The node ID where the reception ended.
     * @param deviceId The device ID on the node where the reception took place.
     * @param rxTag The unique reception tag associated with the reception event.
     * @param PID The packet ID of the received packet.
     */
    void PhyRxEnd(uint32_t nodeId, uint32_t deviceId, uint64_t rxTag, int PID);

    /**
     * Handles the conclusion of a transmission event, facilitating the logging of transmission
     * outcomes.
     * @param nodeId The node ID from which the transmission originated.
     * @param deviceId The device ID on the node that performed the transmission.
     * @param airP The WifiPpduReceptionRecord representing the concluded transmission.
     */
    void EndTx(uint32_t nodeId, uint32_t deviceId, WifiPpduReceptionRecord airP);

    /**
     * Counts and aggregates PHY layer statistics including receptions, transmissions, and
     * performance metrics (Success, Failure, Overlap) of PPDUs and MPDUs across all nodes.
     * @return WifiPhyTraceStatistics object containing aggregated statistics for all nodes.
     */
    WifiPhyTraceStatistics CountAllStatistics();

    /**
     * Counts statistics related to PHY layer receptions, transmissions, and performance metrics
     * such as Success, Failure or Overlap of a PPDU and the MPDUs within for the specific node,
     * device and link.
     * @param nodeId Node identifier.
     * @param deviceId Device identifier.
     * @param linkId Link identifier.
     * @return WifiPhyTraceStatistics object with current reception stats.
     */
    WifiPhyTraceStatistics CountStatistics(uint32_t nodeId, uint32_t deviceId, int linkId);

    /**
     * Counts statistics related to PHY layer receptions, transmissions, and performance metrics
     * such as Success, Failure or Overlap of a PPDU and the MPDUs within.
     */
    void CountStatistics();

    /**
     * Prints a summary of the statistics collected, offering a concise overview of PHY layer
     * performance and reception outcomes for all nodes, devices and links.
     */
    void PrintAllStatistics();

    /**
     * Prints statistics collected in the period for a node, device, and link.
     * @param nodeId Node identifier.
     * @param deviceId Device identifier.
     * @param linkId Link identifier.
     */
    void PrintStatistics(uint32_t nodeId, uint32_t deviceId, int linkId);

    /**
     * @brief Returns whether the collection period is active
     * @return Whether the collection period is active
     */
    bool IsCollectionPeriodActive() const;

    /**
     * @brief Maps a reception tag to the corresponding WifiPpduReceptionRecord.
     *
     * This map links each unique reception tag generated upon receiving a
     * frame to the corresponding detailed reception record (WifiPpduReceptionRecord). It is
     * refreshed every time a new reception record is created.
     */
    std::map<uint64_t, WifiPpduReceptionRecord> m_rxTagToAirPacket;

    /**
     * @brief Stores records of PPDUs that have completed reception, organized by node, device, and
     * link.
     *
     * This nested map structure is updated each time a WifiPpduReceptionRecord is finalized,
     * keeping a history of all completed packet receptions across different nodes,
     * devices, and links.
     */
    std::map<uint32_t, std::map<uint32_t, std::map<int, std::vector<WifiPpduReceptionRecord>>>>
        m_completedReceptionRecords;

    /**
     * @brief Stores a flat vector of all records of PPDUs that have completed reception.
     *
     * This vector is updated upon the request of GetPpduReceptionRecords(),
     * maintaining all packet receptions.
     */
    std::vector<WifiPpduReceptionRecord> m_records;

    /**
     * @brief Tracks ongoing frames being transmitted or received per node, device, and link.
     *
     * This map associates each node (by its ID) with nested maps keyed by device and link IDs, each
     * containing vectors of WifiPpduReceptionRecords. It enables the tracking of current packet
     * transmissions and receptions.
     */
    std::map<uint32_t, std::map<uint32_t, std::map<uint32_t, std::vector<WifiPpduReceptionRecord>>>>
        m_nodeDeviceLinkRxRecords;

    /**
     * @brief Maps each reception tag to a list of overlapping WifiPpduReceptionRecords.
     *
     * For each unique reception tag, this map stores a vector of WifiPpduReceptionRecords that
     * overlap with the record corresponding to the tag.
     */
    std::map<uint64_t, std::vector<WifiPpduReceptionRecord>> m_rxTagToListOfOverlappingAirPackets;

    /**
     * @brief Aids in correlating PHY reception drops and outcomes with specific reception tags.
     *
     * This complex map structure is used to navigate from node and device IDs, and link and packet
     * IDs (PIDs), to the corresponding reception tag.
     */
    std::map<uint64_t, std::map<uint64_t, std::map<uint64_t, std::map<uint64_t, uint64_t>>>>
        m_nodeDeviceLinkPidToRxId;

    /**
     * @brief Maps packet IDs (PIDs) to reception tags.
     *
     * This map provides a direct correlation between packet IDs and their associated reception
     * tags, simplifying the process of identifying specific reception events based on packet
     * identifiers. It enhances the ability to track and analyze reception events and their outcomes
     * within the network's PHY layer.
     */
    std::map<uint64_t, uint64_t> m_pidToRxTag;

    /**
     * @brief Maps MAC addresses to node IDs.
     *
     * This mapping facilitates the identification of nodes within the network based on the MAC
     * addresses observed in reception events. By translating MAC addresses to node IDs, this map
     * enables the association of reception data with specific network nodes.
     */
    std::map<Mac48Address, uint32_t> m_macAddressToNodeId;

    /**
     * Maps node IDs to device IDs and further to link IDs, associating each with a pair consisting
     * of the channel number and frequency. This structure is vital for understanding the channel
     * and frequency utilization across different links.
     */
    std::map<uint32_t, std::map<uint32_t, std::map<int, std::pair<uint8_t, uint16_t>>>>
        m_nodeToDeviceToLinkToChannelInfo;

  private:
    /**
     * Flag indicating whether to keep a record of certain statistics or events for analysis. This
     * boolean flag can be toggled to control the granularity and scope of data collection, enabling
     * customization of the analysis to focus on specific times of interest.
     */
    bool m_statisticsCollectionPeriodStarted;

}; // class WifiPhyReceptionTraceSink

// Non-member function declarations

/**
 * @brief Checks if two WifiPpduReceptionRecord objects are equal.
 *
 * Compares two WifiPpduReceptionRecord objects to determine if they are equal. Two objects
 * are considered equal if all their corresponding properties have the same values.
 *
 * @param lhs The left-hand side WifiPpduReceptionRecord object in the comparison.
 * @param rhs The right-hand side WifiPpduReceptionRecord object in the comparison.
 * @return true if the objects are equal, false otherwise.
 */
bool operator==(const WifiPpduReceptionRecord& lhs, const WifiPpduReceptionRecord& rhs);

/**
 * @brief Checks if two WifiPpduReceptionRecord objects are not equal.
 *
 * Compares two WifiPpduReceptionRecord objects to determine if they are not equal. Two objects
 * are considered not equal if at least one of their corresponding properties have different values.
 *
 * @param lhs The left-hand side WifiPpduReceptionRecord object in the comparison.
 * @param rhs The right-hand side WifiPpduReceptionRecord object in the comparison.
 * @return true if the objects are not equal, false otherwise.
 */
bool operator!=(const WifiPpduReceptionRecord& lhs, const WifiPpduReceptionRecord& rhs);

/**
 * @brief Determines if one WifiPpduReceptionRecord object is less than another.
 *
 * Compares two WifiPpduReceptionRecord objects to determine if the left-hand side object is
 * considered less than the right-hand side object based on a specific criteria of comparison,
 * such as a key property value.
 *
 * @note The specific criteria for comparison should be defined and consistent.
 *
 * @param lhs The left-hand side WifiPpduReceptionRecord object in the comparison.
 * @param rhs The right-hand side WifiPpduReceptionRecord object in the comparison.
 * @return true if lhs is considered less than rhs, false otherwise.
 */
bool operator<(const WifiPpduReceptionRecord& lhs, const WifiPpduReceptionRecord& rhs);

/**
 * @brief Checks if two WifiPhyTraceStatistics objects are equal.
 *
 * Determines if two WifiPhyTraceStatistics objects are equal by comparing their properties.
 * Equality is based on the values of all relevant statistical properties being identical.
 *
 * @param lhs The left-hand side WifiPhyTraceStatistics object in the comparison.
 * @param rhs The right-hand side WifiPhyTraceStatistics object in the comparison.
 * @return true if all properties are equal, false otherwise.
 */
bool operator==(const WifiPhyTraceStatistics& lhs, const WifiPhyTraceStatistics& rhs);

/**
 * @brief Checks if two WifiPhyTraceStatistics objects are not equal.
 *
 * Determines if two WifiPhyTraceStatistics objects are not equal by comparing their properties.
 * Non-equality is based on any of the relevant statistical properties having different values.
 *
 * @param lhs The left-hand side WifiPhyTraceStatistics object in the comparison.
 * @param rhs The right-hand side WifiPhyTraceStatistics object in the comparison.
 * @return true if any property is different, false otherwise.
 */
bool operator!=(const WifiPhyTraceStatistics& lhs, const WifiPhyTraceStatistics& rhs);

/**
 * @brief Adds two WifiPhyTraceStatistics objects.
 *
 * Combines two WifiPhyTraceStatistics objects by summing their statistical properties.
 * This can be useful for aggregating statistics from multiple sources or time periods.
 *
 * @param lhs The left-hand side WifiPhyTraceStatistics object to be added.
 * @param rhs The right-hand side WifiPhyTraceStatistics object to be added.
 * @return A new WifiPhyTraceStatistics object that is the result of the addition.
 */
WifiPhyTraceStatistics operator+(const WifiPhyTraceStatistics& lhs,
                                 const WifiPhyTraceStatistics& rhs);

} // namespace ns3

#endif /* WIFI_PHY_RECEPTION_TRACE_HELPER_H */
