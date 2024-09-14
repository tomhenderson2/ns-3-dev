/*
 * Copyright (c) 2024 Huazhong University of Science and Technology
 *
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "wifi-tx-stats-helper.h"

#include <ns3/frame-exchange-manager.h>
#include <ns3/log.h>
#include <ns3/net-device-container.h>
#include <ns3/node-container.h>
#include <ns3/nstime.h>
#include <ns3/wifi-mac-queue.h>
#include <ns3/wifi-net-device.h>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("WifiTxStatsHelper");

const std::list<AcIndex> AC_LIST = {AC_BE, AC_BK, AC_VI, AC_VO, AC_BE_NQOS};

WifiTxStatsHelper::WifiTxStatsHelper()
{
    NS_LOG_FUNCTION(this);
}

WifiTxStatsHelper::WifiTxStatsHelper(Time startTime, Time stopTime)
{
    NS_LOG_FUNCTION(this << startTime.As(Time::S) << stopTime.As(Time::S));
    NS_ASSERT_MSG(startTime <= stopTime,
                  "Invalid Start: " << startTime << " and Stop: " << stopTime << " Time");
    m_startTime = startTime;
    m_stopTime = stopTime;
}

void
WifiTxStatsHelper::Enable(const NodeContainer& nodes)
{
    NS_LOG_FUNCTION(this << nodes.GetN());
    NetDeviceContainer netDevices;
    for (uint32_t i = 0; i < nodes.GetN(); i++)
    {
        for (uint32_t j = 0; j < nodes.Get(i)->GetNDevices(); j++)
        {
            netDevices.Add(nodes.Get(i)->GetDevice(j));
        }
    }
    Enable(netDevices);
}

void
WifiTxStatsHelper::Enable(const NetDeviceContainer& devices)
{
    NS_LOG_FUNCTION(this << devices.GetN());

    for (uint32_t j = 0; j < devices.GetN(); j++)
    {
        auto device = DynamicCast<WifiNetDevice>(devices.Get(j));
        if (!device)
        {
            NS_LOG_DEBUG("Ignoring deviceId: " << devices.Get(j)->GetIfIndex() << " on nodeId: "
                                               << devices.Get(j)->GetNode()->GetId()
                                               << " because it is not of type WifiNetDevice");
            continue;
        }
        NS_LOG_INFO("Adding deviceId: " << devices.Get(j)->GetIfIndex()
                                        << " on nodeId: " << devices.Get(j)->GetNode()->GetId());
        auto context = std::to_string(devices.Get(j)->GetNode()->GetId()) + std::string(":") +
                       std::to_string(devices.Get(j)->GetIfIndex());
        for (auto& ac : AC_LIST)
        {
            if (device->GetMac()->GetTxopQueue(ac))
            {
                // Trace enqueue & dequeue for available ACs
                device->GetMac()->GetTxopQueue(ac)->TraceConnect(
                    "Enqueue",
                    context,
                    MakeCallback(&WifiTxStatsHelper::NotifyMacEnqueue, this));
                device->GetMac()->GetTxopQueue(ac)->TraceConnect(
                    "Dequeue",
                    context,
                    MakeCallback(&WifiTxStatsHelper::NotifyMacDequeue, this));
            }
            if (device->GetMac()->GetQosTxop(ac))
            {
                // Handle Block Ack for QoS ACs
                device->GetMac()->GetQosTxop(ac)->GetBaManager()->TraceConnect(
                    "AckedMpdu",
                    context,
                    MakeCallback(&WifiTxStatsHelper::NotifyAcked, this));
            }
        }
        for (int i = 0; i < device->GetNPhys(); i++)
        {
            // Handle regular acks
            device->GetMac()->GetFrameExchangeManager(i)->TraceConnect(
                "AckedMpdu",
                context,
                MakeCallback(&WifiTxStatsHelper::NotifyAcked, this));
            device->GetPhy(i)->TraceConnect("PhyTxBegin",
                                            context,
                                            MakeCallback(&WifiTxStatsHelper::NotifyTxStart, this));
        }
    }
}

WifiTxStatsHelper::TxStatistics
WifiTxStatsHelper::GetStatistics() const
{
    TxStatistics results;
    std::map<uint32_t /* Node ID */, uint64_t> numSuccessPerNode;
    // Iterate through success map
    for (const auto& [nodeId, deviceMap] : m_successMap)
    {
        for (const auto& [deviceId, linkMap] : deviceMap)
        {
            for (const auto& [linkId, recordVec] : linkMap)
            {
                for (const auto& record : recordVec)
                {
                    results.m_numSuccessPerNodeDeviceLink[nodeId][deviceId][linkId]++;
                    numSuccessPerNode[nodeId]++;
                    if (record.m_retransmissions > 0)
                    {
                        results.m_numRetransmittedPerNodeDevice[nodeId][deviceId]++;
                    }
                }
            }
        }
    }

    // Iterate through failure map
    for (const auto& [nodeId, deviceMap] : m_failureMap)
    {
        for (const auto& [deviceId, recordVec] : deviceMap)
        {
            results.m_numFailedPerNodeDevice[nodeId][deviceId] += recordVec.size();
        }
    }
    // Get total results
    for (const auto& [nodeId, deviceMap] : results.m_numSuccessPerNodeDeviceLink)
    {
        for (const auto& [deviceId, linkMap] : deviceMap)
        {
            for (const auto& [linkId, pktNum] : linkMap)
            {
                results.m_numSuccess += pktNum;
            }
        }
    }
    for (const auto& [nodeId, deviceMap] : results.m_numRetransmittedPerNodeDevice)
    {
        for (const auto& [deviceId, num] : deviceMap)
        {
            results.m_numRetransmitted += num;
        }
    }
    for (const auto& [nodeId, deviceMap] : results.m_numFailedPerNodeDevice)
    {
        for (const auto& [deviceId, num] : deviceMap)
        {
            results.m_numFailed += num;
        }
    }
    return results;
}

const WifiTxStatsHelper::SuccessRecords&
WifiTxStatsHelper::GetSuccessRecords() const
{
    return m_successMap;
}

const WifiTxStatsHelper::FailureRecords&
WifiTxStatsHelper::GetFailureRecords() const
{
    return m_failureMap;
}

void
WifiTxStatsHelper::Start(const Time& startTime)
{
    NS_LOG_FUNCTION(this << startTime.As(Time::S));
    NS_ASSERT_MSG(startTime <= m_stopTime,
                  "Invalid Start: " << startTime << " and Stop: " << m_stopTime << " Time");
    m_startTime = startTime;
}

void
WifiTxStatsHelper::Stop(const Time& stopTime)
{
    NS_LOG_FUNCTION(this << stopTime.As(Time::S));
    NS_ASSERT_MSG(m_startTime <= stopTime,
                  "Invalid Start: " << m_startTime << " and Stop: " << stopTime << " Time");
    m_stopTime = stopTime;
}

void
WifiTxStatsHelper::Reset()
{
    NS_LOG_FUNCTION(this);
    m_successMap.clear();
    m_failureMap.clear();
}

void
WifiTxStatsHelper::NotifyMacEnqueue(std::string context, Ptr<const WifiMpdu> mpdu)
{
    NS_LOG_FUNCTION(this << context << mpdu);
    if (mpdu->GetHeader().IsData())
    {
        if (mpdu->GetPacketSize() == 0)
        {
            // exclude Null frames
            return;
        }
        MpduRecord record;
        record.m_nodeId = ContextToNodeId(context);
        record.m_deviceId = ContextToDeviceId(context);
        record.m_enqueueTime = Simulator::Now();
        record.m_tid = mpdu->GetHeader().IsQosData() ? mpdu->GetHeader().GetQosTid() : 0;
        NS_LOG_INFO("Creating inflight record for packet UID " << mpdu->GetPacket()->GetUid()
                                                               << " context " << context << " tid "
                                                               << +record.m_tid);
        m_inflightMap[mpdu->GetPacket()->GetUid()] = record;
    }
}

void
WifiTxStatsHelper::NotifyTxStart(std::string context, Ptr<const Packet> pkt, Watt_u txPower)
{
    NS_LOG_FUNCTION(this << context << pkt << txPower);
    if (const auto mapIt = m_inflightMap.find(pkt->GetUid()); mapIt != m_inflightMap.end())
    {
        if (mapIt->second.m_txStartTime.IsZero())
        {
            NS_LOG_INFO("TxStart called (first transmission) for inflight packet UID "
                        << pkt->GetUid());
            mapIt->second.m_txStartTime = Simulator::Now();
        }
        else
        {
            NS_LOG_INFO("TxStart called (retransmission) for inflight packet UID "
                        << pkt->GetUid());
            mapIt->second.m_retransmissions++;
        }
    }
}

void
WifiTxStatsHelper::NotifyAcked(std::string context, Ptr<const WifiMpdu> mpdu, const uint8_t linkId)
{
    NS_LOG_FUNCTION(this << context << mpdu << linkId);
    if (const auto mapIt = m_inflightMap.find(mpdu->GetPacket()->GetUid());
        mapIt != m_inflightMap.end())
    {
        NS_LOG_INFO("Packet UID " << mpdu->GetPacket()->GetUid() << " acked on linkId " << +linkId);
        mapIt->second.m_ackTime = Simulator::Now();
        mapIt->second.m_successLinkId = linkId;
    }
}

void
WifiTxStatsHelper::NotifyMacDequeue(std::string context, Ptr<const WifiMpdu> mpdu)
{
    NS_LOG_FUNCTION(this << context << mpdu);
    if (const auto mapIt = m_inflightMap.find(mpdu->GetPacket()->GetUid());
        mapIt != m_inflightMap.end())
    {
        mapIt->second.m_dequeueTime = Simulator::Now();
        mapIt->second.m_mpduSeqNum = mpdu->GetHeader().GetSequenceNumber();
        auto nodeId = ContextToNodeId(context);
        auto deviceId = ContextToDeviceId(context);

        if (Now() >= m_startTime && Now() <= m_stopTime)
        {
            if (mapIt->second.m_ackTime.IsStrictlyPositive())
            {
                // Store record in success map and remove it below from inflight map
                NS_LOG_INFO("Successful transmission logged of packet UID "
                            << mpdu->GetPacket()->GetUid());
                m_successMap[nodeId][deviceId][mapIt->second.m_successLinkId].emplace_back(
                    mapIt->second);
            }
            else
            {
                NS_LOG_INFO("Failed transmission logged of packet UID "
                            << mpdu->GetPacket()->GetUid());
                // Store record in failure map and remove it below from inflight map
                m_failureMap[nodeId][deviceId].emplace_back(mapIt->second);
            }
        }
        NS_LOG_INFO("Erasing packet UID " << mpdu->GetPacket()->GetUid() << " from inflight map");
        m_inflightMap.erase(mapIt);
    }
}

uint32_t
WifiTxStatsHelper::ContextToNodeId(const std::string& context) const
{
    std::string substr;
    auto npos = context.find(':');
    NS_ASSERT_MSG(npos != std::string::npos, "Delimiter not found");
    return std::stoi(context.substr(0, npos));
}

uint32_t
WifiTxStatsHelper::ContextToDeviceId(const std::string& context) const
{
    std::string substr;
    auto npos = context.find(':');
    NS_ASSERT_MSG(npos != std::string::npos, "Delimiter not found");
    substr = context.substr(npos + 1);
    NS_ASSERT_MSG(!substr.empty(), "Device ID not found");
    return std::stoi(substr);
}

} // namespace ns3
