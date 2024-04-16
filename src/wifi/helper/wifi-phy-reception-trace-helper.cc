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
#include "wifi-phy-reception-trace-helper.h"

#include "spectrum-wifi-helper.h"

#include "ns3/ampdu-subframe-header.h"
#include "ns3/ap-wifi-mac.h"
#include "ns3/application-container.h"
#include "ns3/boolean.h"
#include "ns3/buildings-helper.h"
#include "ns3/buildings-module.h"
#include "ns3/command-line.h"
#include "ns3/config.h"
#include "ns3/core-module.h"
#include "ns3/ctrl-headers.h"
#include "ns3/double.h"
#include "ns3/enum.h"
#include "ns3/flow-monitor-helper.h"
#include "ns3/frame-capture-model.h"
#include "ns3/frame-exchange-manager.h"
#include "ns3/he-configuration.h"
#include "ns3/he-phy.h"
#include "ns3/ht-phy.h"
#include "ns3/ideal-wifi-manager.h"
#include "ns3/integer.h"
#include "ns3/internet-stack-helper.h"
#include "ns3/ipv4-address-helper.h"
#include "ns3/ipv4-flow-classifier.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/log.h"
#include "ns3/mobility-helper.h"
#include "ns3/mobility-module.h"
#include "ns3/mpdu-aggregator.h"
#include "ns3/msdu-aggregator.h"
#include "ns3/multi-model-spectrum-channel.h"
#include "ns3/net-device-container.h"
#include "ns3/node-container.h"
#include "ns3/node-list.h"
#include "ns3/on-off-helper.h"
#include "ns3/packet-sink-helper.h"
#include "ns3/packet-sink.h"
#include "ns3/packet-socket-client.h"
#include "ns3/packet-socket-helper.h"
#include "ns3/packet-socket-server.h"
#include "ns3/pointer.h"
#include "ns3/propagation-delay-model.h"
#include "ns3/propagation-loss-model.h"
#include "ns3/qos-txop.h"
#include "ns3/queue-item.h"
#include "ns3/queue-size.h"
#include "ns3/rng-seed-manager.h"
#include "ns3/simple-frame-capture-model.h"
#include "ns3/simulator.h"
#include "ns3/spectrum-wifi-phy.h"
#include "ns3/ssid.h"
#include "ns3/sta-wifi-mac.h"
#include "ns3/string.h"
#include "ns3/table-based-error-rate-model.h"
#include "ns3/threshold-preamble-detection-model.h"
#include "ns3/traffic-control-helper.h"
#include "ns3/traffic-control-layer.h"
#include "ns3/udp-client-server-helper.h"
#include "ns3/uinteger.h"
#include "ns3/vht-configuration.h"
#include "ns3/wifi-acknowledgment.h"
#include "ns3/wifi-mac-header.h"
#include "ns3/wifi-mac-queue.h"
#include "ns3/wifi-mac.h"
#include "ns3/wifi-mode.h"
#include "ns3/wifi-net-device.h"
#include "ns3/wifi-phy-common.h"
#include "ns3/wifi-phy-state.h"
#include "ns3/wifi-ppdu.h"
#include "ns3/wifi-psdu.h"
#include "ns3/wifi-spectrum-signal-parameters.h"
#include "ns3/yans-wifi-phy.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("WifiPhyReceptionTraceHelper");

WifiPhyReceptionTraceHelper::WifiPhyReceptionTraceHelper()
{
}

void
WifiPhyReceptionTraceHelper::Enable(NodeContainer nodes,
                                    const std::map<Mac48Address, uint32_t>& macToNodeMap)
{
    NS_LOG_FUNCTION(this << nodes.GetN());
    NS_ABORT_MSG_IF(m_traceSink, "A trace sink is already configured for this helper");
    m_traceSink = CreateObject<WifiPhyReceptionTraceSink>();

    Ptr<WifiNetDevice> wifiDevice = DynamicCast<WifiNetDevice>(nodes.Get(0)->GetDevice(0));
    if (wifiDevice)
    {
        // We have a Wi-Fi device, now check its PHY type
        Ptr<WifiPhy> phy = wifiDevice->GetPhy();
        if (DynamicCast<YansWifiPhy>(phy))
        {
            // Trace PHY Rx start events
            Config::Connect(
                "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phys/*/"
                "$ns3::YansWifiPhy/SignalArrival",
                MakeCallback(&WifiPhyReceptionTraceSink::YansPhySignalArrival, m_traceSink));

            // Trace PHY Tx start events
            Config::Connect(
                "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phys/*/"
                "$ns3::WifiPhy/SignalTransmission",
                MakeCallback(&WifiPhyReceptionTraceSink::PhySignalTransmission, m_traceSink));
        }
        else if (DynamicCast<SpectrumWifiPhy>(phy))
        {
            // Trace PHY Rx start events
            Config::Connect(
                "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phys/*/"
                "$ns3::SpectrumWifiPhy/SignalArrival",
                MakeCallback(&WifiPhyReceptionTraceSink::SpectrumPhySignalArrival, m_traceSink));

            // Trace PHY Tx start events
            Config::Connect(
                "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phys/*/"
                "$ns3::WifiPhy/SignalTransmission",
                MakeCallback(&WifiPhyReceptionTraceSink::PhySignalTransmission, m_traceSink));
        }
    }

    // Log packet drops
    Config::Connect(
        "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phys/*/$ns3::WifiPhy/PhyRxPpduDrop",
        MakeCallback(&WifiPhyReceptionTraceSink::PhyPpduDrop, m_traceSink));

    // Trace PHY Outcome events
    Config::Connect(
        "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phys/*/$ns3::WifiPhy/State/RxOutcome",
        MakeCallback(&WifiPhyReceptionTraceSink::PpduOutcome, m_traceSink));

    // If a map is provided use map if not populate it yourself
    if (macToNodeMap.empty())
    {
        Simulator::ScheduleNow(&WifiPhyReceptionTraceSink::MapMacAddressesToNodeIds,
                               m_traceSink,
                               nodes);
    }
    else
    {
        m_traceSink->SetMapMacAddressToNodeId(macToNodeMap);
    }
    // A linkID in one device might not be the same link on another device, need to create a mapping
    // from node to link
    Simulator::ScheduleNow(&WifiPhyReceptionTraceSink::MapNodeToLinkToChannel, m_traceSink, nodes);

    if (!m_traceSink->IsCollectionPeriodActive())
    {
        NS_LOG_DEBUG("Connected traces but collection period is not active");
    }
}

void
WifiPhyReceptionTraceHelper::PrintStatistics()
{
    m_traceSink->PrintAllStatistics();
}

void
WifiPhyReceptionTraceHelper::PrintStatistics(Ptr<Node> node, uint32_t deviceId, int linkId)
{
    m_traceSink->PrintStatistics(node->GetId(), deviceId, linkId);
}

void
WifiPhyReceptionTraceHelper::PrintStatistics(uint32_t nodeId, uint32_t deviceId, int linkId)
{
    m_traceSink->PrintStatistics(nodeId, deviceId, linkId);
}

void
WifiPhyReceptionTraceHelper::Start(Time startTime)
{
    NS_LOG_FUNCTION(this << startTime.As(Time::S));
    Simulator::Schedule(startTime, &WifiPhyReceptionTraceSink::DoStart, m_traceSink);
}

void
WifiPhyReceptionTraceHelper::Stop(Time stopTime)
{
    NS_LOG_FUNCTION(this << stopTime.As(Time::S));
    Simulator::Schedule(stopTime, &WifiPhyReceptionTraceSink::DoStop, m_traceSink);
}

const std::vector<WifiPpduReceptionRecord>&
WifiPhyReceptionTraceHelper::GetPpduReceptionRecords() const
{
    m_traceSink->CreateVectorFromRecords();
    return m_traceSink->DoGetPpduReceptionRecords();
}

const std::vector<WifiPpduReceptionRecord>&
WifiPhyReceptionTraceHelper::GetPpduReceptionRecords(uint32_t nodeId,
                                                     uint32_t deviceId,
                                                     int linkId) const
{
    return m_traceSink->DoGetPpduReceptionRecords(nodeId, deviceId, linkId);
}

void
WifiPhyReceptionTraceHelper::Reset()
{
    NS_LOG_FUNCTION(this);
    NS_LOG_INFO("Reset WifiPhyReceptionTraceHelper");
    m_traceSink->DoReset();
}

WifiPhyTraceStatistics
WifiPhyReceptionTraceHelper::GetStatistics()
{
    return m_traceSink->DoGetAllStatistics();
}

WifiPhyTraceStatistics
WifiPhyReceptionTraceHelper::GetStatistics(Ptr<Node> node, uint32_t deviceId, int linkId)
{
    return m_traceSink->DoGetStatistics(node->GetId(), deviceId, linkId);
}

WifiPhyTraceStatistics
WifiPhyReceptionTraceHelper::GetStatistics(uint32_t nodeId, uint32_t deviceId, int linkId)
{
    return m_traceSink->DoGetStatistics(nodeId, deviceId, linkId);
}

NS_OBJECT_ENSURE_REGISTERED(WifiPhyReceptionTraceSink);

TypeId
WifiPhyReceptionTraceSink::GetTypeId()
{
    static TypeId tid = TypeId("ns3::WifiPhyReceptionTraceSink")
                            .SetParent<Object>()
                            .SetGroupName("Wifi")
                            .AddConstructor<WifiPhyReceptionTraceSink>();
    return tid;
}

WifiPhyReceptionTraceSink::WifiPhyReceptionTraceSink()
{
}

WifiPhyReceptionTraceSink::UniqueTagGenerator::UniqueTagGenerator()
    : counter(0)
{
}

void
WifiPhyReceptionTraceSink::SetMapMacAddressToNodeId(
    std::map<Mac48Address, uint32_t> MacAddressToNodeIdMap)
{
    m_macAddressToNodeId = MacAddressToNodeIdMap;
}

uint32_t
WifiPhyReceptionTraceSink::ContextToNodeId(std::string context)
{
    std::string sub = context.substr(10);
    uint32_t pos = sub.find("/Device");
    return std::stoi(sub.substr(0, pos));
}

int
WifiPhyReceptionTraceSink::ContextToLinkId(std::string context)
{
    size_t pos = context.find("/Phys/");

    std::string sub = context.substr(pos + 6);

    size_t nextSlashPos = sub.find('/');
    if (nextSlashPos == std::string::npos)
    {
        return std::stoi(sub);
    }

    std::string physNumberStr = sub.substr(0, nextSlashPos);

    return std::stoi(physNumberStr);
}

int
WifiPhyReceptionTraceSink::ContextToDeviceId(std::string context)
{
    size_t pos = context.find("/DeviceList/");

    pos += 12;

    std::string sub = context.substr(pos);

    size_t nextSlashPos = sub.find('/');

    std::string deviceIdStr = sub.substr(0, nextSlashPos);

    return std::stoi(deviceIdStr);
}

uint64_t
WifiPhyReceptionTraceSink::UniqueTagGenerator::generateUniqueTag(uint64_t number)
{
    uint64_t tag;
    do
    {
        tag = (number << 16) | counter++;
    } while (usedTags.find(tag) != usedTags.end());
    usedTags.insert(tag);
    return tag;
}

bool
operator==(const WifiPpduReceptionRecord& lhs, const WifiPpduReceptionRecord& rhs)
{
    return lhs.m_rxTag == rhs.m_rxTag;
}

bool
operator!=(const WifiPpduReceptionRecord& lhs, const WifiPpduReceptionRecord& rhs)
{
    return !(lhs == rhs);
}

bool
operator<(const WifiPpduReceptionRecord& lhs, const WifiPpduReceptionRecord& rhs)
{
    return lhs.m_rxTag < rhs.m_rxTag;
}

WifiPhyTraceStatistics
operator+(const WifiPhyTraceStatistics& lhs, const WifiPhyTraceStatistics& rhs)
{
    WifiPhyTraceStatistics result;
    result.m_numOverlappingPpdu = lhs.m_numOverlappingPpdu + rhs.m_numOverlappingPpdu;
    result.m_numNonOverlappingPpdu = lhs.m_numNonOverlappingPpdu + rhs.m_numNonOverlappingPpdu;
    result.m_numPpduFailed = lhs.m_numPpduFailed + rhs.m_numPpduFailed;
    result.m_numPpduSuccess = lhs.m_numPpduSuccess + rhs.m_numPpduSuccess;
    result.m_numMpduSuccess = lhs.m_numMpduSuccess + rhs.m_numMpduSuccess;
    result.m_numMpduFailed = lhs.m_numMpduFailed + rhs.m_numMpduFailed;

    // Merge map fields
    for (const auto& pair : lhs.m_ppduDropReasons)
    {
        result.m_ppduDropReasons[pair.first] += pair.second;
    }
    for (const auto& pair : rhs.m_ppduDropReasons)
    {
        result.m_ppduDropReasons[pair.first] += pair.second;
    }
    return result;
}

bool
operator==(const WifiPhyTraceStatistics& lhs, const WifiPhyTraceStatistics& rhs)
{
    return lhs.m_numOverlappingPpdu == rhs.m_numOverlappingPpdu &&
           lhs.m_numNonOverlappingPpdu == rhs.m_numNonOverlappingPpdu &&
           lhs.m_numPpduFailed == rhs.m_numPpduFailed &&
           lhs.m_numPpduSuccess == rhs.m_numPpduSuccess &&
           lhs.m_numMpduSuccess == rhs.m_numMpduSuccess &&
           lhs.m_numMpduFailed == rhs.m_numMpduFailed &&
           lhs.m_ppduDropReasons == rhs.m_ppduDropReasons;
}

bool
operator!=(const WifiPhyTraceStatistics& lhs, const WifiPhyTraceStatistics& rhs)
{
    return !(lhs == rhs);
}

void
WifiPhyReceptionTraceSink::MapMacAddressesToNodeIds(NodeContainer nodes)
{
    for (uint32_t i = 0; i < nodes.GetN(); i++)
    {
        for (uint32_t device = 0; device < nodes.Get(i)->GetNDevices(); device++)
        {
            Ptr<WifiNetDevice> wdev = DynamicCast<WifiNetDevice>(nodes.Get(i)->GetDevice(device));
            if (wdev)
            {
                for (uint32_t link = 0; link < wdev->GetNPhys(); link++)
                {
                    m_macAddressToNodeId[Mac48Address::ConvertFrom(
                        wdev->GetMac()->GetFrameExchangeManager(link)->GetAddress())] =
                        nodes.Get(i)->GetId();
                    NS_LOG_DEBUG("NodeID: "
                                 << nodes.Get(i)->GetId() << " DeviceID: " << device
                                 << " LinkId: " << link << " MAC: "
                                 << wdev->GetMac()->GetFrameExchangeManager(link)->GetAddress());
                }
            }
        }
    }
}

void
WifiPhyReceptionTraceSink::MapNodeToLinkToChannel(NodeContainer nodes)
{
    for (uint32_t i = 0; i < nodes.GetN(); i++)
    {
        for (uint32_t device = 0; device < nodes.Get(i)->GetNDevices(); device++)
        {
            Ptr<WifiNetDevice> wdev = DynamicCast<WifiNetDevice>(nodes.Get(i)->GetDevice(device));
            if (wdev)
            {
                for (uint32_t link = 0; link < wdev->GetNPhys(); link++)
                {
                    m_nodeToDeviceToLinkToChannelInfo[nodes.Get(i)->GetId()][wdev->GetIfIndex()]
                                                     [link] = std::make_pair(
                                                         wdev->GetPhy(link)->GetChannelNumber(),
                                                         wdev->GetPhy(link)->GetFrequency());

                    NS_LOG_DEBUG("NodeId: "
                                 << nodes.Get(i)->GetId() << " DeviceID: " << wdev->GetIfIndex()
                                 << " LinkId: " << link
                                 << " freq: " << wdev->GetPhy(link)->GetFrequency()
                                 << " ch#: " << int(wdev->GetPhy(link)->GetChannelNumber()));
                }
            }
        }
    }
}

std::pair<uint8_t, uint16_t>
WifiPhyReceptionTraceSink::GetChannelInfo(uint32_t nodeId, uint32_t deviceID, int link)
{
    auto nodeIter = m_nodeToDeviceToLinkToChannelInfo.find(nodeId);
    if (nodeIter != m_nodeToDeviceToLinkToChannelInfo.end())
    {
        auto& deviceMap = nodeIter->second;
        auto deviceIter = deviceMap.find(deviceID);
        if (deviceIter != deviceMap.end())
        {
            auto& linkMap = deviceIter->second;
            auto linkIter = linkMap.find(link);
            if (linkIter != linkMap.end())
            {
                return linkIter->second;
            }
        }
    }
    return {0, 0};
}

void
WifiPhyReceptionTraceSink::UpdateCurrentlyReceivedSignal(uint32_t nodeId,
                                                         uint32_t deviceId,
                                                         int linkId)
{
    NS_LOG_FUNCTION(this << nodeId << deviceId << linkId);
    // Add all overlapping packets to the list of overlapping packets for this frame arrival
    for (const auto& it : m_nodeDeviceLinkRxRecords.at(nodeId).at(deviceId).at(linkId))
    {
        for (const auto& iter : m_nodeDeviceLinkRxRecords.at(nodeId).at(deviceId).at(linkId))
        {
            if (it != iter)
            {
                m_rxTagToListOfOverlappingAirPackets[it.m_rxTag].emplace_back(iter);
            }
        }
    }

    // Remove duplicates
    for (const auto& it : m_nodeDeviceLinkRxRecords.at(nodeId).at(deviceId).at(linkId))
    {
        // First, sort the vector to bring duplicates together
        std::sort(m_rxTagToListOfOverlappingAirPackets[it.m_rxTag].begin(),
                  m_rxTagToListOfOverlappingAirPackets[it.m_rxTag].end());
        // Use std::unique to remove duplicates (adjacent identical elements)
        m_rxTagToListOfOverlappingAirPackets[it.m_rxTag].erase(
            std::unique(m_rxTagToListOfOverlappingAirPackets[it.m_rxTag].begin(),
                        m_rxTagToListOfOverlappingAirPackets[it.m_rxTag].end()),
            m_rxTagToListOfOverlappingAirPackets[it.m_rxTag].end());
    }
}

void
WifiPhyReceptionTraceSink::EndTx(uint32_t nodeId, uint32_t deviceId, WifiPpduReceptionRecord airP)
{
    NS_LOG_FUNCTION(this << nodeId << deviceId);
    // remove from currently received (in this case transmitted) packets
    m_nodeDeviceLinkRxRecords.at(nodeId)
        .at(deviceId)
        .at(airP.m_linkId)
        .erase(
            std::remove(m_nodeDeviceLinkRxRecords.at(nodeId).at(deviceId).at(airP.m_linkId).begin(),
                        m_nodeDeviceLinkRxRecords.at(nodeId).at(deviceId).at(airP.m_linkId).end(),
                        airP),
            m_nodeDeviceLinkRxRecords.at(nodeId).at(deviceId).at(airP.m_linkId).end());

    // Erase the item from rxTagToAirPacket
    m_rxTagToAirPacket.erase(airP.m_rxTag);
}

void
WifiPhyReceptionTraceSink::PhyRxEnd(uint32_t nodeId, uint32_t deviceId, uint64_t rxTag, int PID)
{
    NS_LOG_FUNCTION(this << nodeId << deviceId << rxTag << PID);
    WifiPpduReceptionRecord airP = m_rxTagToAirPacket[rxTag];

    UpdateCurrentlyReceivedSignal(nodeId, deviceId, airP.m_linkId);

    for (const auto& it : m_rxTagToListOfOverlappingAirPackets[rxTag])
    {
        airP.m_overlappingPpdu.emplace_back(it);
    }

    // Remove packet from currently received packets
    m_nodeDeviceLinkRxRecords.at(nodeId)
        .at(deviceId)
        .at(airP.m_linkId)
        .erase(
            std::remove(m_nodeDeviceLinkRxRecords.at(nodeId).at(deviceId).at(airP.m_linkId).begin(),
                        m_nodeDeviceLinkRxRecords.at(nodeId).at(deviceId).at(airP.m_linkId).end(),
                        airP),
            m_nodeDeviceLinkRxRecords.at(nodeId).at(deviceId).at(airP.m_linkId).end());

    // Erase the item from rxTagToAirPacket
    m_rxTagToAirPacket.erase(rxTag);

    // here do if statement that checks if Start is true, if so always directly count PPDU,MPDU, if
    // not just omit it
    if (m_statisticsCollectionPeriodStarted)
    {
        m_completedReceptionRecords[airP.m_receiverId][deviceId][airP.m_linkId].emplace_back(airP);
    }
}

bool
WifiPhyReceptionTraceSink::IsCollectionPeriodActive() const
{
    return m_statisticsCollectionPeriodStarted;
}

void
WifiPhyReceptionTraceSink::DoStart()
{
    m_statisticsCollectionPeriodStarted = true;
}

void
WifiPhyReceptionTraceSink::DoStop()
{
    m_statisticsCollectionPeriodStarted = false;
}

void
WifiPhyReceptionTraceSink::PhySignalTransmission(std::string context,
                                                 Ptr<const WifiPpdu> ppdu,
                                                 WifiTxVector txVector)
{
    NS_LOG_DEBUG(context << " TxNodeID: " << ContextToNodeId(context) << " DeviceID: "
                         << ContextToDeviceId(context) << " LinkID: " << ContextToLinkId(context));

    Ptr<const WifiPsdu> psdu = ppdu->GetPsdu();
    Ptr<const Packet> p;
    for (const auto& mpdu : *PeekPointer(psdu))
    {
        p = mpdu->GetProtocolDataUnit();
    }

    WifiMacHeader hdr;
    p->PeekHeader(hdr);

    WifiPpduReceptionRecord airP;
    airP.m_startTime = Simulator::Now();
    airP.m_endTime = Simulator::Now() + ppdu->GetTxDuration();
    airP.m_ppdu = ppdu;
    airP.m_senderId = ContextToNodeId(context);
    airP.m_linkId = ContextToLinkId(context);
    airP.m_senderDeviceId = ContextToDeviceId(context);

    airP.m_rxTag = m_tagGenerator.generateUniqueTag(
        airP.m_ppdu->GetUid()); // Tag used to determine which packet needs to
                                // be removed from currently received packets

    m_rxTagToAirPacket[airP.m_rxTag] = airP;

    m_pidToRxTag[airP.m_ppdu->GetUid()] =
        airP.m_rxTag; // Use this to find who is the sender in the reception side

    m_nodeDeviceLinkRxRecords[ContextToNodeId(context)][ContextToDeviceId(context)][airP.m_linkId]
        .emplace_back(airP);

    Simulator::Schedule(airP.m_endTime - airP.m_startTime,
                        &WifiPhyReceptionTraceSink::EndTx,
                        this,
                        ContextToNodeId(context),
                        ContextToDeviceId(context),
                        airP);
}

void
WifiPhyReceptionTraceSink::SpectrumPhySignalArrival(std::string context,
                                                    Ptr<const SpectrumSignalParameters> signal,
                                                    bool signalType,
                                                    uint32_t senderNodeId,
                                                    double rxPower,
                                                    Time duration)
{
    Ptr<const WifiSpectrumSignalParameters> wifiSignal =
        DynamicCast<const WifiSpectrumSignalParameters>(signal);

    if (!wifiSignal)
    {
        NS_LOG_DEBUG("Non-WiFi Signal Received");
        return;
    }

    WifiPpduReceptionRecord txAirP = m_rxTagToAirPacket[m_pidToRxTag[wifiSignal->ppdu->GetUid()]];

    NS_LOG_DEBUG(context << " RxNodeID: " << ContextToNodeId(context) << " SenderID: "
                         << txAirP.m_senderId << " Received on LinkID: " << ContextToLinkId(context)
                         << " Frame Sent on LinkId: " << txAirP.m_linkId);

    auto rxInfo = GetChannelInfo(ContextToNodeId(context),
                                 ContextToDeviceId(context),
                                 ContextToLinkId(context));
    auto txInfo = GetChannelInfo(txAirP.m_senderId, txAirP.m_senderDeviceId, txAirP.m_linkId);

    if ((int(txInfo.second) != int(rxInfo.second)) || (int(txInfo.first) != int(rxInfo.first)))
    {
        NS_LOG_DEBUG("Received Signal on a different frequency or channel number than what was "
                     "configured for this PHY AKA link");
        return;
    }
    else
    {
        NS_LOG_DEBUG("Processing Signal");
    }

    WifiPpduReceptionRecord airP;
    airP.m_startTime = Simulator::Now();
    airP.m_endTime = Simulator::Now() + duration;
    airP.m_ppdu = wifiSignal->ppdu;
    airP.m_rssi = rxPower;
    airP.m_rxTag = m_tagGenerator.generateUniqueTag(airP.m_ppdu->GetUid());
    airP.m_receiverId = ContextToNodeId(context);
    airP.m_senderId = txAirP.m_senderId;
    airP.m_linkId = ContextToLinkId(context); // Update to link it was received on

    // Add to list of currently received frames on this node, device and specific link
    m_nodeDeviceLinkRxRecords[ContextToNodeId(context)][ContextToDeviceId(context)][airP.m_linkId]
        .emplace_back(airP);

    UpdateCurrentlyReceivedSignal(ContextToNodeId(context),
                                  ContextToDeviceId(context),
                                  airP.m_linkId);

    m_rxTagToAirPacket[airP.m_rxTag] = airP;

    m_nodeDeviceLinkPidToRxId[ContextToNodeId(context)][ContextToDeviceId(context)]
                             [ContextToLinkId(context)][airP.m_ppdu->GetUid()] = airP.m_rxTag;
}

void
WifiPhyReceptionTraceSink::YansPhySignalArrival(std::string context,
                                                Ptr<const WifiPpdu> ppdu,
                                                double rxPower,
                                                Time duration)
{
    WifiPpduReceptionRecord txAirP = m_rxTagToAirPacket[m_pidToRxTag[ppdu->GetUid()]];

    NS_LOG_DEBUG(context << " RxNodeID: " << ContextToNodeId(context) << " SenderID: "
                         << txAirP.m_senderId << " Received on LinkID: " << ContextToLinkId(context)
                         << " Frame Sent on LinkId: " << txAirP.m_linkId);

    auto rxInfo = GetChannelInfo(ContextToNodeId(context),
                                 ContextToDeviceId(context),
                                 ContextToLinkId(context));
    auto txInfo = GetChannelInfo(txAirP.m_senderId, txAirP.m_senderDeviceId, txAirP.m_linkId);

    if ((int(txInfo.second) != int(rxInfo.second)) || (int(txInfo.first) != int(rxInfo.first)))
    {
        NS_LOG_DEBUG("Received Signal on a different frequency or channel number than what was "
                     "configured for this PHY AKA link");
        return;
    }
    else
    {
        NS_LOG_DEBUG("Processing Signal");
    }

    WifiPpduReceptionRecord airP;
    airP.m_startTime = Simulator::Now();
    airP.m_endTime = Simulator::Now() + duration;
    airP.m_ppdu = ppdu;
    airP.m_rssi = rxPower;
    airP.m_rxTag = m_tagGenerator.generateUniqueTag(airP.m_ppdu->GetUid());
    airP.m_receiverId = ContextToNodeId(context);
    airP.m_senderId = txAirP.m_senderId;
    airP.m_linkId = ContextToLinkId(context); // Update to link it was received on

    // Add to list of currently received frames on this node, device and specific link
    m_nodeDeviceLinkRxRecords[ContextToNodeId(context)][ContextToDeviceId(context)][airP.m_linkId]
        .emplace_back(airP);

    UpdateCurrentlyReceivedSignal(ContextToNodeId(context),
                                  ContextToDeviceId(context),
                                  airP.m_linkId);

    m_rxTagToAirPacket[airP.m_rxTag] = airP;

    m_nodeDeviceLinkPidToRxId[ContextToNodeId(context)][ContextToDeviceId(context)]
                             [ContextToLinkId(context)][airP.m_ppdu->GetUid()] = airP.m_rxTag;
}

void
WifiPhyReceptionTraceSink::PhyPpduDrop(std::string context,
                                       Ptr<const WifiPpdu> ppdu,
                                       WifiPhyRxfailureReason reas)
{
    WifiPpduReceptionRecord airP = m_rxTagToAirPacket[m_nodeDeviceLinkPidToRxId[ContextToNodeId(
        context)][ContextToDeviceId(context)][ContextToLinkId(context)][ppdu->GetUid()]];

    if (airP.m_ppdu == nullptr)
    {
        NS_LOG_DEBUG("Frame being dropped was not observed on SignalArrival trace. Means it was "
                     "received on a wrong link configuration");
        return;
    }
    airP.m_reason = reas;

    std::vector<bool> outcome;
    for (const auto& mpdu : *PeekPointer(ppdu->GetPsdu()))
    {
        mpdu->GetPacket();
        outcome.emplace_back(false);
    }
    airP.m_statusPerMpdu = outcome;
    m_rxTagToAirPacket[airP.m_rxTag] = airP;

    Simulator::Schedule(airP.m_endTime - Simulator::Now(),
                        &WifiPhyReceptionTraceSink::PhyRxEnd,
                        this,
                        ContextToNodeId(context),
                        ContextToDeviceId(context),
                        airP.m_rxTag,
                        ppdu->GetUid());
}

void
WifiPhyReceptionTraceSink::PpduOutcome(std::string context,
                                       Ptr<const WifiPpdu> ppdu,
                                       RxSignalInfo signal,
                                       WifiTxVector txVector,
                                       std::vector<bool> statusMpdu)
{
    Ptr<const Packet> p;
    for (const auto& mpdu : *PeekPointer(ppdu->GetPsdu()))
    {
        p = mpdu->GetProtocolDataUnit();
    }

    WifiPpduReceptionRecord airP = m_rxTagToAirPacket[m_nodeDeviceLinkPidToRxId[ContextToNodeId(
        context)][ContextToDeviceId(context)][ContextToLinkId(context)][ppdu->GetUid()]];

    if (airP.m_ppdu != nullptr)
    {
        NS_LOG_DEBUG("Found an expected frame in the outcome");
    }
    else
    {
        NS_LOG_DEBUG(
            "Frame whose outcome is to be processed was not observed on SignalArrival trace. "
            "Means it was "
            "received on a wrong link. For example, a signal of 2.4GHz arrives in a 5 GHz PHY");
        return;
    }
    airP.m_statusPerMpdu = statusMpdu;

    m_rxTagToAirPacket[airP.m_rxTag] = airP;
    PhyRxEnd(ContextToNodeId(context), ContextToDeviceId(context), airP.m_rxTag, ppdu->GetUid());
}

WifiPhyTraceStatistics
WifiPhyReceptionTraceSink::CountAllStatistics()
{
    NS_LOG_FUNCTION(this);
    WifiPhyTraceStatistics statistics;
    for (const auto& nodeMap : m_completedReceptionRecords)
    {
        for (const auto& deviceMap : nodeMap.second)
        {
            for (const auto& linkMap : deviceMap.second)
            {
                for (const auto& packet : linkMap.second)
                {
                    NS_LOG_DEBUG("Examining packet");
                    // Check if PPDU was dropped and if any MPDU was addressed to the receiver
                    if (packet.m_reason)
                    {
                        bool mpduToReceiver = false;
                        bool shouldCount = true;
                        Ptr<const Packet> p;
                        auto it = packet.m_statusPerMpdu.begin();
                        for (const auto& mpdu : *PeekPointer(packet.m_ppdu->GetPsdu()))
                        {
                            p = mpdu->GetProtocolDataUnit();
                            WifiMacHeader hdr;
                            p->PeekHeader(hdr);
                            if (!(hdr.IsData() && (hdr.GetType() == WIFI_MAC_DATA ||
                                                   hdr.GetType() == WIFI_MAC_QOSDATA)))
                            {
                                shouldCount = false;
                                break;
                            }
                            if (!(*it) &&
                                (packet.m_receiverId == m_macAddressToNodeId[hdr.GetAddr1()]))
                            {
                                // Failed MPDU
                                statistics.m_numMpduFailed++;
                                mpduToReceiver = true;
                            }
                            ++it;
                        }
                        // At least one MPDU addressed to the receiver was dropped, mark PPDU as
                        // failed
                        if (mpduToReceiver && shouldCount)
                        {
                            statistics.m_numPpduFailed++;
                            // Check if PPDU Overlap
                            if (!packet.m_overlappingPpdu.empty())
                            {
                                // Yes Overlap
                                statistics.m_numOverlappingPpdu++;
                            }
                            else
                            {
                                // No Overlap
                                statistics.m_numNonOverlappingPpdu++;
                            }
                            // It is due to a drop, clarify and count the reason
                            statistics.m_ppduDropReasons[packet.m_reason]++;
                        }
                    }
                    else
                    {
                        // Payload Decode Attempt (No Drop but still not certain of MPDU outcome)
                        // MPDU Level

                        Ptr<const Packet> p;
                        auto it = packet.m_statusPerMpdu.begin();
                        bool mpduFail = false;
                        bool shouldCount = true;
                        bool mpduToReceiver = false;
                        for (const auto& mpdu : *PeekPointer(packet.m_ppdu->GetPsdu()))
                        {
                            p = mpdu->GetProtocolDataUnit();
                            WifiMacHeader hdr;
                            p->PeekHeader(hdr);
                            if (!(hdr.IsData() && (hdr.GetType() == WIFI_MAC_DATA ||
                                                   hdr.GetType() == WIFI_MAC_QOSDATA)))
                            {
                                shouldCount = false;
                                break;
                            }
                            if (*it &&
                                (packet.m_receiverId == m_macAddressToNodeId[hdr.GetAddr1()]))
                            {
                                // Successful MPDU
                                statistics.m_numMpduSuccess++;
                                mpduToReceiver = true;
                            }
                            else if (!(*it) &&
                                     (packet.m_receiverId == m_macAddressToNodeId[hdr.GetAddr1()]))
                            {
                                // Failed MPDU
                                statistics.m_numMpduFailed++;
                                mpduFail = true;
                                mpduToReceiver = true;
                            }
                            ++it;
                        }
                        if (!mpduFail && shouldCount && mpduToReceiver)
                        {
                            // No drops or payload decode errors for all MPDUs addressed to the
                            // receiver
                            statistics.m_numPpduSuccess++;

                            // Check if PPDU Overlap
                            if (!packet.m_overlappingPpdu.empty())
                            {
                                // Yes Overlap
                                statistics.m_numOverlappingPpdu++;
                            }
                            else
                            {
                                // No Overlap
                                statistics.m_numNonOverlappingPpdu++;
                            }
                        }
                        else if (shouldCount && mpduToReceiver)
                        {
                            // At least one MPDU addressed to the receiver failed.
                            statistics.m_numPpduFailed++;
                            // Check if PPDU Overlap
                            if (!packet.m_overlappingPpdu.empty())
                            {
                                // Yes Overlap
                                statistics.m_numOverlappingPpdu++;
                            }
                            else
                            {
                                // No Overlap
                                statistics.m_numNonOverlappingPpdu++;
                            }
                        }
                    }
                }
            }
        }
    }
    return statistics;
}

WifiPhyTraceStatistics
WifiPhyReceptionTraceSink::CountStatistics(uint32_t nodeId, uint32_t deviceId, int linkId)
{
    WifiPhyTraceStatistics statistics;
    for (auto packet : m_completedReceptionRecords[nodeId][deviceId][linkId])
    {
        // Check if PPDU was dropped and if any MPDU was addressed to the receiver
        if (packet.m_reason)
        {
            bool mpduToReceiver = false;
            bool shouldCount = true;
            Ptr<const Packet> p;
            auto it = packet.m_statusPerMpdu.begin();
            for (auto& mpdu : *PeekPointer(packet.m_ppdu->GetPsdu()))
            {
                p = mpdu->GetProtocolDataUnit();
                WifiMacHeader hdr;
                p->PeekHeader(hdr);
                if (!(hdr.IsData() &&
                      (hdr.GetType() == WIFI_MAC_DATA || hdr.GetType() == WIFI_MAC_QOSDATA)))
                {
                    shouldCount = false;
                    break;
                }
                if (!(*it) && (packet.m_receiverId == m_macAddressToNodeId[hdr.GetAddr1()]))
                {
                    // Failed MPDU
                    statistics.m_numMpduFailed++;
                    mpduToReceiver = true;
                }
                ++it;
            }
            // At least one MPDU addressed to the receiver was dropped, mark PPDU as
            // failed
            if (mpduToReceiver && shouldCount)
            {
                statistics.m_numPpduFailed++;
                // Check if PPDU Overlap
                if (!packet.m_overlappingPpdu.empty())
                {
                    // Yes Overlap
                    statistics.m_numOverlappingPpdu++;
                }
                else
                {
                    // No Overlap
                    statistics.m_numNonOverlappingPpdu++;
                }
                // It is due to a drop, clarify and count the reason
                statistics.m_ppduDropReasons[packet.m_reason]++;
            }
        }
        else
        {
            // Payload Decode Attempt (No Drop but still not certain of MPDU outcome)
            // MPDU Level

            Ptr<const Packet> p;
            auto it = packet.m_statusPerMpdu.begin();
            bool mpduFail = false;
            bool shouldCount = true;
            bool mpduToReceiver = false;
            for (auto& mpdu : *PeekPointer(packet.m_ppdu->GetPsdu()))
            {
                p = mpdu->GetProtocolDataUnit();
                WifiMacHeader hdr;
                p->PeekHeader(hdr);
                if (!(hdr.IsData() &&
                      (hdr.GetType() == WIFI_MAC_DATA || hdr.GetType() == WIFI_MAC_QOSDATA)))
                {
                    shouldCount = false;
                    break;
                }
                if (*it && (packet.m_receiverId == m_macAddressToNodeId[hdr.GetAddr1()]))
                {
                    // Successful MPDU
                    statistics.m_numMpduSuccess++;
                    mpduToReceiver = true;
                }
                else if (!(*it) && (packet.m_receiverId == m_macAddressToNodeId[hdr.GetAddr1()]))
                {
                    // Failed MPDU
                    statistics.m_numMpduFailed++;
                    mpduFail = true;
                    mpduToReceiver = true;
                }
                ++it;
            }
            if (!mpduFail && shouldCount && mpduToReceiver)
            {
                // No drops or payload decode errors for all MPDUs addressed to the
                // receiver
                statistics.m_numPpduSuccess++;

                // Check if PPDU Overlap
                if (!packet.m_overlappingPpdu.empty())
                {
                    // Yes Overlap
                    statistics.m_numOverlappingPpdu++;
                }
                else
                {
                    // No Overlap
                    statistics.m_numNonOverlappingPpdu++;
                }
            }
            else if (shouldCount && mpduToReceiver)
            {
                // At least one MPDU addressed to the receiver failed.
                statistics.m_numPpduFailed++;
                // Check if PPDU Overlap
                if (!packet.m_overlappingPpdu.empty())
                {
                    // Yes Overlap
                    statistics.m_numOverlappingPpdu++;
                }
                else
                {
                    // No Overlap
                    statistics.m_numNonOverlappingPpdu++;
                }
            }
        }
    }
    return statistics;
}

WifiPhyTraceStatistics
WifiPhyReceptionTraceSink::DoGetAllStatistics()
{
    WifiPhyTraceStatistics stats = CountAllStatistics();
    return stats;
}

WifiPhyTraceStatistics
WifiPhyReceptionTraceSink::DoGetStatistics(uint32_t nodeId, uint32_t deviceId, int linkId)
{
    WifiPhyTraceStatistics stats = CountStatistics(nodeId, deviceId, linkId);
    return stats;
}

void
WifiPhyReceptionTraceSink::PrintAllStatistics()
{
    WifiPhyTraceStatistics statistics = CountAllStatistics();

    std::cout << "Total PPDUs Received: "
              << statistics.m_numPpduSuccess + statistics.m_numPpduFailed << std::endl;
    std::cout << "Total Non-Overlapping PPDUs Received: " << statistics.m_numNonOverlappingPpdu
              << std::endl;
    std::cout << "Total Overlapping PPDUs Received: " << statistics.m_numOverlappingPpdu
              << std::endl;

    std::cout << "\nSuccessful PPDUs: " << statistics.m_numPpduSuccess << std::endl;
    std::cout << "Failed PPDUs: " << statistics.m_numPpduFailed << std::endl;
    for (auto reason : statistics.m_ppduDropReasons)
    {
        std::cout << "PPDU Dropped due to " << reason.first << ": " << reason.second << std::endl;
    }
    std::cout << "\nTotal MPDUs: " << statistics.m_numMpduFailed + statistics.m_numMpduSuccess
              << std::endl;
    std::cout << "Total Successful MPDUs: " << statistics.m_numMpduSuccess << std::endl;
    std::cout << "Total Failed MPDUs: " << statistics.m_numMpduFailed << std::endl;
}

void
WifiPhyReceptionTraceSink::PrintStatistics(uint32_t nodeId, uint32_t deviceId, int linkId)
{
    WifiPhyTraceStatistics statistics = CountStatistics(nodeId, deviceId, linkId);
    std::cout << "Total PPDUs Received: "
              << statistics.m_numPpduSuccess + statistics.m_numPpduFailed << std::endl;
    std::cout << "Total Non-Overlapping PPDUs Received: " << statistics.m_numNonOverlappingPpdu
              << std::endl;
    std::cout << "Total Overlapping PPDUs Received: " << statistics.m_numOverlappingPpdu
              << std::endl;

    std::cout << "\nSuccessful PPDUs: " << statistics.m_numPpduSuccess << std::endl;
    std::cout << "Failed PPDUs: " << statistics.m_numPpduFailed << std::endl;
    for (auto reason : statistics.m_ppduDropReasons)
    {
        std::cout << "PPDU Dropped due to " << reason.first << ": " << reason.second << std::endl;
    }
    std::cout << "\nTotal MPDUs: " << statistics.m_numMpduFailed + statistics.m_numMpduSuccess
              << std::endl;
    std::cout << "Total Successful MPDUs: " << statistics.m_numMpduSuccess << std::endl;
    std::cout << "Total Failed MPDUs: " << statistics.m_numMpduFailed << std::endl;
}

void
WifiPhyReceptionTraceSink::DoReset()
{
    m_completedReceptionRecords.clear();
    m_records.clear();
}

// Return a single vector with all completed records
void
WifiPhyReceptionTraceSink::CreateVectorFromRecords()
{
    m_records.clear();
    for (const auto& nodeMap : m_completedReceptionRecords)
    {
        for (const auto& deviceMap : nodeMap.second)
        {
            for (const auto& linkMap : deviceMap.second)
            {
                for (const auto& wifiRecord : linkMap.second)
                {
                    m_records.emplace_back(wifiRecord);
                }
            }
        }
    }
}

const std::vector<WifiPpduReceptionRecord>&
WifiPhyReceptionTraceSink::DoGetPpduReceptionRecords() const
{
    return m_records;
}

const std::vector<WifiPpduReceptionRecord>&
WifiPhyReceptionTraceSink::DoGetPpduReceptionRecords(uint32_t nodeId,
                                                     uint32_t deviceId,
                                                     int linkId) const
{
    return m_completedReceptionRecords.at(nodeId).at(deviceId).at(linkId);
}

} // namespace ns3
