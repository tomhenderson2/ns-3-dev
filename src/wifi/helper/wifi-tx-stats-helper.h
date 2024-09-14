/*
 * Copyright (c) 2024 Huazhong University of Science and Technology
 *
 * SPDX-License-Identifier: GPL-2.0-only
 */

#ifndef WIFI_TX_STATS_HELPER_H
#define WIFI_TX_STATS_HELPER_H

#include <ns3/nstime.h>
#include <ns3/object.h>
#include <ns3/qos-utils.h>
#include <ns3/type-id.h>
#include <ns3/wifi-types.h>

#include <cstdint>
#include <map>
#include <ranges>
#include <string>
#include <vector>

namespace ns3
{

class NetDeviceContainer;
class NodeContainer;
class Time;
class Packet;
class WifiMpdu;

class WifiTxStatsHelper
{
  public:
    struct TxStatistics
    {
        std::map<uint32_t /* Node ID */,
                 std::map<uint32_t /* DeviceId */, std::map<uint8_t /* Link ID */, uint64_t>>>
            m_numSuccessPerNodeDeviceLink; // # successful MPDUs
        std::map<uint32_t /* Node ID */, std::map<uint32_t /* DeviceId */, uint64_t>>
            m_numRetransmittedPerNodeDevice; // # retransmissions for eventually successful MPDUs
        std::map<uint32_t /* Node ID */, std::map<uint32_t /* Device ID */, uint64_t>>
            m_numFailedPerNodeDevice;   // # failed MPDUs
        uint64_t m_numSuccess{0};       //!< Aggregate across all nodes, devices, links
        uint64_t m_numRetransmitted{0}; //!< Aggregate across all nodes, devices, links
        uint64_t m_numFailed{0};        //!< Aggregate across all nodes, devices, links
    };

    // Per-MPDU record, created when enqueued at MAC layer
    struct MpduRecord
    {
        uint32_t m_nodeId{std::numeric_limits<uint32_t>::max()};
        uint32_t m_deviceId{std::numeric_limits<uint32_t>::max()};
        Time m_enqueueTime;
        Time m_txStartTime;
        Time m_dequeueTime;
        Time m_ackTime;
        uint64_t m_mpduSeqNum{0};
        uint32_t m_retransmissions{0};
        uint8_t m_tid{0xff};
        uint8_t m_successLinkId{0};
    };

    typedef std::map<
        uint32_t /* Node ID */,
        std::map<uint32_t /* Device ID*/, std::map<uint8_t /* Link ID */, std::vector<MpduRecord>>>>
        SuccessRecords;
    typedef std::map<uint32_t /* Node ID */,
                     std::map<uint32_t /* Device ID */, std::vector<MpduRecord>>>
        FailureRecords;

    /**
     *  Default constructor; start time initialized to zero and stop time to Time::Max()
     */
    WifiTxStatsHelper();
    /**
     * Construct a helper with start and stop times [startTime, stopTime]
     *
     * @param startTime The measurement start time
     * @param stopTime The measurement stop time
     */
    WifiTxStatsHelper(Time startTime, Time stopTime);

    /**
     * Enables trace collection for all nodes and WifiNetDevices in the specified NodeContainer.
     * @param nodes The NodeContainer to which traces are to be connected.
     */
    void Enable(const NodeContainer& nodes);
    /**
     * Enables trace collection for all WifiNetDevices in the specified NetDeviceContainer.
     * @param devices The NetDeviceContainer to which traces are to be connected.
     */
    void Enable(const NetDeviceContainer& devices);
    TxStatistics GetStatistics() const;
    const SuccessRecords& GetSuccessRecords() const;
    const FailureRecords& GetFailureRecords() const;
    void Start(const Time& startTime);
    void Stop(const Time& stopTime);
    void Reset();

  private:
    void NotifyMacEnqueue(std::string context, Ptr<const WifiMpdu> mpdu);
    void NotifyTxStart(std::string context, Ptr<const Packet> pkt, Watt_u txPower);
    void NotifyAcked(std::string context, Ptr<const WifiMpdu> mpdu, uint8_t linkId);
    void NotifyMacDequeue(std::string context, Ptr<const WifiMpdu> mpdu);
    uint32_t ContextToNodeId(const std::string& context) const;
    uint32_t ContextToDeviceId(const std::string& context) const;

    SuccessRecords m_successMap;
    FailureRecords m_failureMap;
    std::map<uint64_t, MpduRecord> m_inflightMap;
    Time m_startTime;
    Time m_stopTime{Time::Max()};
};

} // namespace ns3

#endif // WIFI_TX_STATS_HELPER_H
