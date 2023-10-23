/* -*-  Mode: C++; c-file-style: "gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2022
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
 *
 */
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
#include "ns3/distance-based-wifi-manager.h"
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
#include "ns3/multi-model-spectrum-channel.h"
#include "ns3/node-list.h"
#include "ns3/on-off-helper.h"
#include "ns3/packet-sink-helper.h"
#include "ns3/packet-sink.h"
#include "ns3/packet-socket-client.h"
#include "ns3/packet-socket-helper.h"
#include "ns3/packet-socket-server.h"
#include "ns3/pointer.h"
#include "ns3/qos-txop.h"
#include "ns3/queue-item.h"
#include "ns3/queue-size.h"
#include "ns3/rng-seed-manager.h"
#include "ns3/simple-frame-capture-model.h"
#include "ns3/spectrum-wifi-helper.h"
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
#include "ns3/v4ping-helper.h"
#include "ns3/vht-configuration.h"
#include "ns3/wifi-acknowledgment.h"
#include "ns3/wifi-mac-queue.h"
#include "ns3/wifi-net-device.h"
#include "ns3/wifi-psdu.h"
#include "ns3/yans-wifi-channel.h"
#include "ns3/yans-wifi-helper.h"
#include <ns3/tgax-residential-propagation-loss-model.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <functional>
#include <iomanip>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#include <type_traits>
#include <unordered_map>
#include <vector>
/// Avoid std::numbers::pi because it's C++20
#define PI 3.1415926535

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("tgax-calibration");

// Create random variable generator
Ptr<UniformRandomVariable> randomX = CreateObject<UniformRandomVariable>();
Ptr<UniformRandomVariable> randomY = CreateObject<UniformRandomVariable>();
Ptr<UniformRandomVariable> randomAngle = CreateObject<UniformRandomVariable>();
std::map<int, WifiTxVector> nodeTxVector;
std::string phyMode = "OfdmRate54Mbps"; ///< Constant PHY mode

class UniqueTagGenerator
{
  public:
    UniqueTagGenerator()
        : counter(0)
    {
    }

    // Generate a unique tag for a given number
    int generateUniqueTag(int number)
    {
        return (number << 16) | counter++;
    }

  private:
    int counter;
};

UniqueTagGenerator tagGenerator;

bool obssPd = false;         ///< Is OBSS-PD enabled
double radius = 0.001;       ///< The distance in meters between the AP and the STAs
double duration = 0;         ///< Duration of simulation currently total_duration = (10+duration)
int totalDropsByOverlap = 0; ///< Count of how many drops ocurred due to overlap
uint8_t distanceAps = 10;    ///< Total box size. It is the same as saying the distance between APs
std::map<int, std::string>
    configuration;       ///< String that carries the config string for each STA/AP from config.txt
uint32_t pktSize = 1500; ///< packet size used for the simulation (in bytes)
uint8_t maxMpdus = 0;    ///< The maximum number of MPDUs in A-MPDUs (0 to disable MPDU aggregation)
std::string appType("constant"); ///< Application type
std::map<Mac48Address, Time>
    timeFirstReceived; ///< Map that stores the time at which the first packet was received per AP
///< (and the packet is addressed to that AP)
std::map<Mac48Address, Time>
    timeLastReceived; ///< Map that stores the time at which the last packet was received per AP
///< (and the packet is addressed to that AP)

std::map<Mac48Address, uint64_t> packetsReceived; ///< Map that stores the total packets received
                                                  ///< per AP (and addressed to that AP)
std::map<Mac48Address, uint64_t>
    bytesReceived; ///< Map that stores the total bytes received per AP (and addressed to that AP)

std::map<uint32_t, std::vector<double>> edcaHolSample;
uint32_t networkSize;
NetDeviceContainer apDevices;
NetDeviceContainer staDevices;
NetDeviceContainer devices;
NodeContainer wifiNodes;
NodeContainer apNodes;
NodeContainer staNodes;
int apNodeCount = 0;
double txPower; ///< The transmit power of all the nodes in dBm
double ccaSensitivity;
std::string propagationModel = "";

std::map<uint32_t, std::vector<double>> nodeCw;
std::map<uint32_t, std::vector<double>> nodeBackoff;
std::map<uint64_t, int> dataRateToMcs;
std::map<uint32_t, int> nodeMcs;
std::vector<double> usedTxPower;

int appTxrec = 0;

// Function object to compute the hash of a MAC address
struct MacAddressHash
{
    std::size_t operator()(const Mac48Address& address) const;
};

std::unordered_map<Mac48Address, uint32_t, MacAddressHash> m_staMacAddressToNodeId;

std::unordered_map<uint32_t, int> nodeTxCount;

std::unordered_map<uint32_t, std::map<uint64_t, std::vector<std::pair<Time, uint32_t>>>>
    nodePacketTxTime; // Pair keep the time and receiver
std::unordered_map<uint32_t, std::map<uint64_t, std::vector<Time>>> nodePacketTxEndTime;
int totalTx = 0;

uint32_t associatedStas = 0;
uint32_t deassociatedStas = 0;
std::map<uint32_t, std::map<uint64_t, std::vector<Time>>> nodeWidthTxTime;
std::map<uint32_t, std::map<uint64_t, std::vector<Time>>> nodeWidthRxTime;

std::map<uint32_t, std::map<uint32_t, double>> nodeRxPower;
std::vector<uint64_t> pid_r_packets;
int drops = 0;
// rxNode, packet, reason, time
std::map<uint32_t, std::map<uint64_t, std::vector<std::pair<WifiPhyRxfailureReason, Time>>>>
    nodeFailureCount;
std::map<WifiPhyRxfailureReason, int> typeFailCount;
std::map<uint32_t, std::map<uint64_t, Time>> nodeSuccessCount;

struct overlappingPackets
{
    uint32_t nodeID{0};
    uint32_t ifNodeID{0};
    uint32_t rxNodeID{0};
    uint64_t packet{0};
    uint64_t ifPacket{0};
    Time startTime{0};
    Time endTime{0};
    Time ifStartTime{0};
    Time ifEndTime{0};
    Time phyDropTime{0};
    WifiPhyRxfailureReason reason;
    std::string sync{""};

    bool operator==(const overlappingPackets& other)
    {
        return (nodeID == other.nodeID) && (ifNodeID == other.ifNodeID) &&
               (rxNodeID == other.rxNodeID) && (packet == other.packet) &&
               (ifPacket == other.ifPacket) && (reason == other.reason) &&
               (startTime == other.startTime) && (endTime == other.endTime);
    }
};

std::vector<overlappingPackets> packetOverlapList;
std::vector<overlappingPackets> packetOverlapSuccessList;
std::unordered_map<WifiPhyRxfailureReason, int> typeOverlapCount;
std::unordered_map<uint64_t, int> bssNode; // Put node in get BSS out

struct InFlightPacketInfo
{
    Mac48Address m_srcAddress;
    Mac48Address m_dstAddress;
    AcIndex m_ac;
    Ptr<const Packet> m_ptrToPacket;
    Time m_edcaEnqueueTime{Seconds(0)}; // time the packet was enqueued into an EDCA queue
    Time m_edcaDequeueTime{Seconds(0)}; // time the packet was dequeued from EDCA queue
    Time appTypeTxTime{Seconds(0)};     // time the packet was created by app (E2E)
    Time appTypeRxTime{Seconds(0)};     // time the packet was received by app (E2E)
    Time m_HoLTime{Seconds(0)};         // time the packet became Head of Line
    Time m_L2RxTime{Seconds(0)};  // time packet got forwarded up to the Mac Layer (L2 latency =
                                  // L2RxTime - edcaEnqueueTime)
    Time m_phyTxTime{Seconds(0)}; // time packet began transmission
    bool m_dequeued{false};
};

std::unordered_map<uint64_t /* UID */, std::list<InFlightPacketInfo>> m_inFlightPacketMap;

std::map<uint32_t, std::vector<double>> nodeRssi; ///< Node and the RSSI measurements received.

std::vector<std::string>
csv_split(std::string source, char delimeter)
{
    std::vector<std::string> ret;
    std::string word = "";

    bool inQuote = false;
    for (uint32_t i = 0; i < source.size(); ++i)
    {
        if (inQuote == false && source[i] == '"')
        {
            inQuote = true;
            continue;
        }
        if (inQuote == true && source[i] == '"')
        {
            if (source.size() > i && source[i + 1] == '"')
            {
                ++i;
            }
            else
            {
                inQuote = false;
                continue;
            }
        }

        if (inQuote == false && source[i] == delimeter)
        {
            ret.push_back(word);
            word = "";
        }
        else
        {
            word += source[i];
        }
    }
    ret.push_back(word);

    return ret;
}

/**
 * Reset the stats.
 */
void
RestartCalc()
{
    bytesReceived.clear();
    packetsReceived.clear();
    nodeWidthTxTime.clear();
    nodeWidthRxTime.clear();
    timeFirstReceived.clear();
    timeLastReceived.clear();
    nodePacketTxTime.clear();
    nodePacketTxEndTime.clear();
    nodeFailureCount.clear();
    nodeSuccessCount.clear();
    nodeCw.clear();
    nodeBackoff.clear();
    // nodeMcs.clear();
    typeFailCount.clear();
    appTxrec = 0;
    totalTx = 0;
    drops = 0;
    if (associatedStas < staNodes.GetN())
    {
        NS_ABORT_MSG("Not all STA associated. Missing: " << (staNodes.GetN() - associatedStas));
    }
}

std::size_t
MacAddressHash::operator()(const Mac48Address& address) const
{
    uint8_t buffer[6];
    address.CopyTo(buffer);
    std::string s(buffer, buffer + 6);
    return std::hash<std::string>{}(s);
}

const std::map<AcIndex, std::string> m_aciToString = {
    {AC_BE, "BE"},
    {AC_BK, "BK"},
    {AC_VI, "VI"},
    {AC_VO, "VO"},
};

uint32_t
MacAddressToNodeId(Mac48Address address)
{
    for (uint32_t i = 0; i < apDevices.GetN(); i++)
    {
        if (apDevices.Get(i)->GetAddress() == address)
        {
            return apNodes.Get(i)->GetId();
        }
    }

    auto it = m_staMacAddressToNodeId.find(address);
    if (it != m_staMacAddressToNodeId.end())
    {
        return it->second;
    }

    NS_ABORT_MSG("Found no node having MAC address " << address);
}

/**
 * Parse context strings of the form "/NodeList/x/DeviceList/x/..." to extract the NodeId
 * integer
 *
 * \param context The context to parse.
 * \return the NodeId
 */
uint32_t
ContextToNodeId(std::string context)
{
    std::string sub = context.substr(10);
    uint32_t pos = sub.find("/Device");
    return std::stoi(sub.substr(0, pos));
}

/**
 * Incremement the counter for a given address.
 *
 * \param [out] counter The counter to increment.
 * \param addr The address to incremement the counter for.
 * \param increment The incremement (1 if omitted).
 */
void
IncrementCounter(std::map<Mac48Address, uint64_t>& counter,
                 Mac48Address addr,
                 uint64_t increment = 1)
{
    auto it = counter.find(addr);
    if (it != counter.end())
    {
        it->second += increment;
    }
    else
    {
        counter.insert(std::make_pair(addr, increment));
    }
}

/**
 * Parse context strings of the form "/NodeList/x/DeviceList/x/..." and fetch the Mac address
 *
 * \param context The context to parse.
 * \return the device MAC address
 */
Mac48Address
ContextToMac(std::string context)
{
    std::string sub = context.substr(10);
    uint32_t pos = sub.find("/Device");
    uint32_t nodeId = std::stoi(sub.substr(0, pos));
    Ptr<Node> n = NodeList::GetNode(nodeId);
    Ptr<WifiNetDevice> d;
    for (uint32_t i = 0; i < n->GetNDevices(); i++)
    {
        d = n->GetDevice(i)->GetObject<WifiNetDevice>();
        if (d)
        {
            break;
        }
    }
    return Mac48Address::ConvertFrom(d->GetAddress());
}

// App Traces
void
NotifyAppTx(Ptr<const Packet> packet, const Address& address)
{
    // std::cout << "App Tx UID " << packet->GetUid() << std::endl;
    Ptr<const Packet> p = packet;

    auto mapIt = m_inFlightPacketMap.find(p->GetUid());
    if (mapIt == m_inFlightPacketMap.end())
    {
        return;
    }

    auto listIt =
        std::find_if(mapIt->second.begin(),
                     mapIt->second.end(),
                     [&p](const InFlightPacketInfo& info) { return info.m_ptrToPacket == p; });

    if (listIt == mapIt->second.end())
    {
        return;
    }

    InFlightPacketInfo info;
    info.m_srcAddress = listIt->m_srcAddress;
    info.m_dstAddress = listIt->m_dstAddress;
    info.m_ptrToPacket = packet;
    info.m_edcaEnqueueTime = listIt->m_edcaEnqueueTime;
    info.m_edcaDequeueTime = listIt->m_edcaDequeueTime;
    info.appTypeTxTime = Simulator::Now();

    mapIt->second.erase(listIt);
    mapIt->second.insert(mapIt->second.end(), info);
}

void
NotifyAppRx(Ptr<const Packet> packet, const Address& address)
{
    // std::cout << "App Rx UID " << packet->GetUid() << std::endl;

    Ptr<const Packet> p = packet;

    auto mapIt = m_inFlightPacketMap.find(p->GetUid());
    if (mapIt == m_inFlightPacketMap.end())
    {
        return;
    }

    auto listIt = std::find_if(mapIt->second.begin(),
                               mapIt->second.end(),
                               [&p](const InFlightPacketInfo& info) {
                                   return info.m_ptrToPacket->GetUid() == p->GetUid();
                               });

    if (listIt == mapIt->second.end())
    {
        return;
    }
    InFlightPacketInfo info;
    info.m_srcAddress = listIt->m_srcAddress;
    info.m_dstAddress = listIt->m_dstAddress;
    info.m_ptrToPacket = listIt->m_ptrToPacket;
    info.m_edcaEnqueueTime = listIt->m_edcaEnqueueTime;
    info.appTypeTxTime = listIt->appTypeTxTime;
    info.m_phyTxTime = listIt->m_phyTxTime;
    info.m_L2RxTime = listIt->m_L2RxTime;
    info.appTypeRxTime = Simulator::Now();

    mapIt->second.erase(listIt);
    mapIt->second.insert(mapIt->second.end(), info);
}

// MAC/Queue Traces

void
NotifyEdcaEnqueue(Ptr<const WifiMpdu> item)
{
    if (!item->GetHeader().IsQosData())
    {
        return;
    }
    // init a map entry if the packet's UID is not present
    auto mapIt =
        m_inFlightPacketMap.insert({item->GetPacket()->GetUid(), std::list<InFlightPacketInfo>()})
            .first;

    InFlightPacketInfo info;
    info.m_srcAddress = item->GetHeader().GetAddr2();
    info.m_dstAddress = item->GetHeader().GetAddr1();
    info.m_ptrToPacket = item->GetPacket();
    info.m_edcaEnqueueTime = Simulator::Now();

    mapIt->second.insert(mapIt->second.end(), info);
}

void
NotifyMacForwardUp(Ptr<const Packet> p)
{
    // std::cout << "MacForwardUp UID " << p->GetUid() << std::endl;

    auto mapIt = m_inFlightPacketMap.find(p->GetUid());
    if (mapIt == m_inFlightPacketMap.end())
    {
        return;
    }

    auto listIt = std::find_if(mapIt->second.begin(),
                               mapIt->second.end(),
                               [&p](const InFlightPacketInfo& info) {
                                   return info.m_ptrToPacket->GetUid() == p->GetUid();
                               });

    if (listIt == mapIt->second.end())
    {
        return;
    }
    if (listIt->m_dstAddress.IsGroup())
    {
        return;
    }

    InFlightPacketInfo info;
    info.m_srcAddress = listIt->m_srcAddress;
    info.m_dstAddress = listIt->m_dstAddress;
    info.m_ptrToPacket = listIt->m_ptrToPacket;
    info.m_edcaEnqueueTime = listIt->m_edcaEnqueueTime;
    info.appTypeTxTime = listIt->appTypeTxTime;
    info.m_phyTxTime = listIt->m_phyTxTime;
    info.m_L2RxTime = Simulator::Now();

    mapIt->second.erase(listIt);
    mapIt->second.insert(mapIt->second.end(), info);
}

std::map<uint32_t, Time> dequeueTimes;

void
NotifyMsduDequeuedFromEdcaQueue(Ptr<const WifiMpdu> item)
{
    // std::cout << "Dequeue UID " << item->GetPacket()->GetUid() << std::endl;

    if (!item->GetHeader().IsQosData() || item->GetHeader().GetAddr1().IsGroup())
    {
        // the frame is not a unicast QoS data frame or the MSDU lifetime is higher than the
        // max queue delay, hence the MSDU has been discarded. Do nothing in this case.
        return;
    }
    Ptr<const Packet> p = item->GetPacket();

    uint64_t srcNodeId = MacAddressToNodeId(item->GetHeader().GetAddr2());
    auto iter = dequeueTimes.find(srcNodeId);
    if (iter == dequeueTimes.end())
    {
        dequeueTimes.insert(std::make_pair(srcNodeId, Simulator::Now()));
        return;
    }
    if (iter->second == Simulator::Now())
    {
        return;
    }

    auto mapIt = m_inFlightPacketMap.find(p->GetUid());
    if (mapIt == m_inFlightPacketMap.end())
    {
        return;
    }

    auto listIt =
        std::find_if(mapIt->second.begin(),
                     mapIt->second.end(),
                     [&p](const InFlightPacketInfo& info) { return info.m_ptrToPacket == p; });

    if (listIt == mapIt->second.end())
    {
        return;
    }

    InFlightPacketInfo info;
    info.m_srcAddress = item->GetHeader().GetAddr2();
    info.m_dstAddress = item->GetHeader().GetAddr1();
    info.m_ptrToPacket = item->GetPacket();
    info.m_edcaEnqueueTime = listIt->m_edcaEnqueueTime;
    info.m_edcaDequeueTime = Simulator::Now();
    info.appTypeTxTime = listIt->appTypeTxTime;
    info.m_phyTxTime = listIt->m_phyTxTime;
    info.appTypeRxTime = listIt->appTypeRxTime;
    info.m_L2RxTime = listIt->m_L2RxTime;
    info.m_HoLTime = std::max(listIt->m_edcaEnqueueTime, iter->second);
    info.m_dequeued = true;

    // HERE CALCULATE ALLL DELAYS AND OUTPUT THEM
    double newHolSample = (info.m_edcaDequeueTime - info.m_HoLTime).ToDouble(Time::MS);
    double queingDelay = (info.m_HoLTime - info.m_edcaEnqueueTime).ToDouble(Time::MS);
    double accessDelay = (info.m_phyTxTime - info.m_HoLTime).ToDouble(Time::MS);
    double txDelay = (info.m_edcaDequeueTime - info.m_phyTxTime).ToDouble(Time::MS);

    auto it = edcaHolSample.find(srcNodeId);
    if (it == edcaHolSample.end())
    {
        std::vector<double> tiVec;
        tiVec.push_back(newHolSample);
        tiVec.push_back(queingDelay);
        tiVec.push_back(accessDelay);
        tiVec.push_back(txDelay);
        edcaHolSample.insert(std::make_pair(srcNodeId, tiVec));
    }
    else
    {
        it->second.push_back(newHolSample);
        it->second.push_back(queingDelay);
        it->second.push_back(accessDelay);
        it->second.push_back(txDelay);
    }

    iter->second = Simulator::Now();
    mapIt->second.erase(listIt);
    mapIt->second.insert(mapIt->second.end(), info);
}

void
NotifyMsduDroppedAfterDequeueFromEdcaQueue(Ptr<const WifiMpdu> item)
{
}

// Phy traces
void
NotifyPsduForwardedDown(WifiConstPsduMap psduMap, WifiTxVector txVector, double txPowerW)
{
}

struct AirPacket
{
    uint32_t senderNodeID{0};   // Who transmitted the packet
    uint32_t receiverNodeID{0}; // Inteded receiver
    uint32_t rxNodeID{0};       // Who actually received the packet
    uint64_t txId{0};           // Unique tag that relates the PID to a transmission
    uint64_t rxId{0};           // Unique tag that relates the PID to a reception
    Time startTime{0};
    Time endTime{0};
    Time phyDropTime{0};
    Time duration{0}; // Packet duration
    double rssi{0};
    double txPower{0};
    WifiMacHeader hdr;
    WifiPhyRxfailureReason reason;
    std::vector<AirPacket> ifPackets; // Tx ID of all overlapping transmissions
    bool transmission{false}; // Mark if packet should never have rxId because it is used for TXING
                              // to detect that the collision was on the txnode

    bool operator==(const AirPacket& other)
    {
        return (txId == other.txId && rxId == other.rxId);
    }

    bool operator!=(const AirPacket& other)
    {
        return (txId != other.txId || rxId != other.rxId);
    }

    bool operator<(const AirPacket& other) const
    {
        if (txId == other.txId)
        {
            return rxId < other.rxId;
        }
        return txId < other.txId;
    }
};

std::map<int, std::vector<AirPacket>> allNodesPackets;

std::map<int, std::map<int, AirPacket>> allPackets;

std::map<uint64_t, int> pidToTxId;

std::map<int, AirPacket> uniqueIdToPacket;

std::map<uint32_t, std::vector<AirPacket>> nodeRxPackets;
std::map<int, std::vector<AirPacket>> overlapRxPackets; // rxId and overlapping packets
std::map<int, std::map<int, int>> nodePidToRxId;
std::map<int, bool> nodeTransmitting;

std::map<int, AirPacket> nodeCurrentTx;

void
EndTx(int txNode)
{
    nodeTransmitting[txNode] = false;
}

void
NotifyPhyTxBegin(std::string context, Ptr<const Packet> p, double txPowerW)
{
    // std::cout << "PHY Tx UID " << p->GetUid() << " at T= " << Simulator::Now().GetMicroSeconds()
    //           << std::endl;
    AirPacket airP;
    pidToTxId[p->GetUid()] = tagGenerator.generateUniqueTag(p->GetUid());
    airP.txId = pidToTxId[p->GetUid()];
    airP.senderNodeID = ContextToNodeId(context);
    airP.txPower = WToDbm(txPowerW);
    WifiMacHeader hdr;
    p->PeekHeader(hdr);
    airP.hdr = hdr;

    if (hdr.GetAddr1() == Mac48Address("ff:ff:ff:ff:ff:ff"))
    {
        airP.receiverNodeID = 99999;
    }
    else
    {
        airP.receiverNodeID = MacAddressToNodeId(hdr.GetAddr1());
    }

    Time txDuration;

    if (hdr.IsData())
    {
        if (phyMode == "auto")
        {
            txDuration = WifiPhy::CalculateTxDuration(p->GetSize(),
                                                      nodeTxVector[ContextToNodeId(context)],
                                                      WifiPhyBand(WIFI_PHY_BAND_5GHZ));
        }
        else
        {
            WifiTxVector txVector;
            txVector.SetMode(WifiMode(phyMode));
            txDuration = WifiPhy::CalculateTxDuration(p->GetSize(),
                                                      txVector,
                                                      WifiPhyBand(WIFI_PHY_BAND_5GHZ));
        }
    }
    else
    {
        WifiTxVector txVector;
        txVector.SetMode(WifiMode("OfdmRate54Mbps"));
        txDuration =
            WifiPhy::CalculateTxDuration(p->GetSize(), txVector, WifiPhyBand(WIFI_PHY_BAND_5GHZ));
    }
    airP.duration = txDuration;
    uniqueIdToPacket[airP.txId] = airP;
    nodeTransmitting[airP.senderNodeID] = true;
    airP.transmission = true;
    nodeCurrentTx[airP.senderNodeID] = airP;
    Simulator::Schedule(airP.duration, &EndTx, ContextToNodeId(context));

    usedTxPower.push_back(WToDbm(txPowerW));
    // std::cout << WToDbm(txPowerW) << std::endl;
    if (hdr.GetAddr1() == Mac48Address("ff:ff:ff:ff:ff:ff"))
    {
        nodePacketTxTime[ContextToNodeId(context)][p->GetUid()].push_back(
            std::make_pair(Simulator::Now(), ContextToNodeId(context)));
    }
    else
    {
        nodePacketTxTime[ContextToNodeId(context)][p->GetUid()].push_back(
            std::make_pair(Simulator::Now(), MacAddressToNodeId(hdr.GetAddr1())));
    }

    auto mapIt = m_inFlightPacketMap.find(p->GetUid());
    if (mapIt == m_inFlightPacketMap.end())
    {
        return;
    }

    auto listIt = std::find_if(mapIt->second.begin(),
                               mapIt->second.end(),
                               [&p](const InFlightPacketInfo& info) {
                                   return info.m_ptrToPacket->GetUid() == p->GetUid();
                               });

    if (listIt == mapIt->second.end())
    {
        return;
    }

    InFlightPacketInfo info;
    info.m_srcAddress = listIt->m_srcAddress;
    info.m_dstAddress = listIt->m_dstAddress;
    info.m_ptrToPacket = listIt->m_ptrToPacket;
    info.m_edcaEnqueueTime = listIt->m_edcaEnqueueTime;
    info.appTypeTxTime = listIt->appTypeTxTime;
    info.m_phyTxTime = Simulator::Now();

    mapIt->second.erase(listIt);
    mapIt->second.insert(mapIt->second.end(), info);
}

void
PhyRxEnd(uint32_t nodeId, int rxId)
{
    AirPacket rPacket = uniqueIdToPacket[rxId];
    for (auto it : nodeRxPackets[rPacket.rxNodeID])
    {
        for (auto iter : nodeRxPackets[rPacket.rxNodeID])
        {
            if (it.rxId != iter.rxId)
            {
                overlapRxPackets[it.rxId].push_back(iter);
            }
        }
    }

    for (auto it : nodeRxPackets[rPacket.rxNodeID])
    {
        // First, sort the vector to bring duplicates together
        std::sort(overlapRxPackets[it.rxId].begin(), overlapRxPackets[it.rxId].end());
        // Use std::unique to remove duplicates (adjacent identical elements)
        overlapRxPackets[it.rxId].erase(
            std::unique(overlapRxPackets[it.rxId].begin(), overlapRxPackets[it.rxId].end()),
            overlapRxPackets[it.rxId].end());
    }

    for (auto it : overlapRxPackets[rxId])
    {
        if (rPacket.rxNodeID == it.rxNodeID)
        {
            rPacket.ifPackets.push_back(it);
        }
    }
    uniqueIdToPacket[rPacket.rxId] = rPacket;

    nodeRxPackets[nodeId].erase(
        std::remove(nodeRxPackets[nodeId].begin(), nodeRxPackets[nodeId].end(), rPacket),
        nodeRxPackets[nodeId].end());

    allPackets[rPacket.rxNodeID][rPacket.rxId] = rPacket;
    allNodesPackets[rPacket.rxNodeID].push_back(rPacket);
}

void
RemoveTx(uint32_t nodeId, int rxId)
{
    AirPacket txPacket = nodeCurrentTx[nodeId];
    nodeRxPackets[nodeId].erase(
        std::remove(nodeRxPackets[nodeId].begin(), nodeRxPackets[nodeId].end(), txPacket),
        nodeRxPackets[nodeId].end());
}

/**
 * PHY Rx trace.
 *
 * \param context The context.
 * \param p The packet.
 * \param power The Rx power.
 */
void
PhyRxTrace(std::string context, Ptr<const Packet> p, RxPowerWattPerChannelBand power)
{
    AirPacket rPacket = uniqueIdToPacket[pidToTxId[p->GetUid()]];
    nodePidToRxId[ContextToNodeId(context)][p->GetUid()] =
        tagGenerator.generateUniqueTag(p->GetUid());
    rPacket.rxNodeID = ContextToNodeId(context);
    for (auto it : power)
    {
        rPacket.rssi = WToDbm(it.second);
        break;
    }
    rPacket.startTime = Simulator::Now();
    rPacket.rxId = nodePidToRxId[ContextToNodeId(context)][p->GetUid()];
    rPacket.endTime = Simulator::Now() + rPacket.duration;

    uniqueIdToPacket[rPacket.rxId] = rPacket;

    nodeRxPackets[rPacket.rxNodeID].push_back(rPacket);
    AirPacket txPacket = nodeCurrentTx[ContextToNodeId(context)];

    for (auto it : nodeRxPackets[rPacket.rxNodeID])
    {
        for (auto iter : nodeRxPackets[rPacket.rxNodeID])
        {
            if (it.rxId != iter.rxId)
            {
                overlapRxPackets[it.rxId].push_back(iter);
            }
        }
        if (nodeTransmitting[rPacket.rxNodeID])
        {
            overlapRxPackets[it.rxId].push_back(txPacket);
        }
    }

    for (auto it : nodeRxPackets[rPacket.rxNodeID])
    {
        // First, sort the vector to bring duplicates together
        std::sort(overlapRxPackets[it.rxId].begin(), overlapRxPackets[it.rxId].end());
        // Use std::unique to remove duplicates (adjacent identical elements)
        overlapRxPackets[it.rxId].erase(
            std::unique(overlapRxPackets[it.rxId].begin(), overlapRxPackets[it.rxId].end()),
            overlapRxPackets[it.rxId].end());
    }
    Simulator::Schedule(rPacket.duration, &PhyRxEnd, ContextToNodeId(context), rPacket.rxId);

    // std::set<int> uniquePackets; // Use a set to track unique packet IDs

    // for (auto it : nodeRxPackets[rPacket.rxNodeID])
    // {
    //     uniquePackets.insert(it.rxId);
    // }

    // for (auto it : nodeRxPackets[rPacket.rxNodeID])
    // {
    //     if (uniquePackets.find(it.rxId) == uniquePackets.end())
    //     {
    //         if (it.rxId != rPacket.rxId)
    //         {
    //             overlapRxPackets[it.rxId].push_back(it);
    //         }
    //     }
    // }
    // if (nodeTransmitting[rPacket.rxNodeID])
    // {
    //     // std::cout << "Transmitting when receiving" << std::endl;
    //     overlapRxPackets[it.rxId].push_back(txPacket);
    // }

    // For each received packet create a list of all currently received packets. Then notify
    // packets already received of new arrival.
    // for (auto it : nodeRxPackets[rPacket.rxNodeID])
    // {
    //     std::set<int> uniquePackets; // Use a set to track unique packet IDs

    //     for (auto iter : nodeRxPackets[rPacket.rxNodeID])
    //     {
    //         if (it.rxId != iter.rxId)
    //         {
    //             if (uniquePackets.find(iter.rxId) == uniquePackets.end())
    //             {
    //                 uniquePackets.insert(iter.rxId);
    //                 overlapRxPackets[it.rxId].push_back(iter);
    //             }
    //         }
    //     }
    //     if (nodeTransmitting[rPacket.rxNodeID])
    //     {
    //         // std::cout << "Transmitting when receiving" << std::endl;
    //         overlapRxPackets[it.rxId].push_back(txPacket);
    //     }
    // }

    // std::cout << "Node " << rPacket.rxNodeID << " currently receiving "
    //           << nodeRxPackets[rPacket.rxNodeID].size() << " packets" << std::endl;
    // std::cout << "Packet " << rPacket.rxId << " received while receiving additional "
    //           << overlapRxPackets[rPacket.rxId].size() << " packet(s)" << std::endl;

    // for (auto it : nodeRxPackets[rPacket.rxNodeID])
    // {
    //     std::vector<AirPacket>& packetVector = overlapRxPackets[it.rxId];
    //     std::set<AirPacket> uniquePackets; // Use a set to track unique packet IDs

    //     // Use an iterator to iterate through the vector and remove duplicates
    //     auto iter = packetVector.begin();
    //     while (iter != packetVector.end())
    //     {
    //         if (uniquePackets.count(iter) == 0)
    //         {
    //             uniquePackets.insert(iter->packetId);
    //             ++iter;
    //         }
    //         else
    //         {
    //             it = packetVector.erase(iter);
    //         }
    //     }
    // }
    // // To ensure that the integers within overlapRxPackets are not repeated,
    // // use std::set to remove duplicates from overlappingPackets.
    // for (auto it : nodeRxPackets[rPacket.rxNodeID])
    // {
    //     std::set<AirPacket> uniqueOverlappingPackets(overlapRxPackets[it.rxId].begin(),
    //                                                  overlapRxPackets[it.rxId].end());
    //     overlapRxPackets[it.rxId] = std::vector<AirPacket>(uniqueOverlappingPackets.begin(),
    //                                                        uniqueOverlappingPackets.end());
    // }

    // Time txDuration;

    // WifiMacHeader hdr;
    // p->PeekHeader(hdr);

    // if (hdr.IsData())
    // {
    //     if (phyMode == "auto")
    //     {
    //         txDuration = WifiPhy::CalculateTxDuration(p->GetSize(),
    //                                                   nodeTxVector[ContextToNodeId(context)],
    //                                                   WifiPhyBand(WIFI_PHY_BAND_5GHZ));
    //     }
    //     else
    //     {
    //         WifiTxVector txVector;
    //         txVector.SetMode(WifiMode(phyMode));
    //         txDuration = WifiPhy::CalculateTxDuration(p->GetSize(),
    //                                                   txVector,
    //                                                   WifiPhyBand(WIFI_PHY_BAND_5GHZ));
    //     }
    // }
    // else
    // {
    //     WifiTxVector txVector;
    //     txVector.SetMode(WifiMode("OfdmRate54Mbps"));
    //     txDuration =
    //         WifiPhy::CalculateTxDuration(p->GetSize(), txVector,
    //         WifiPhyBand(WIFI_PHY_BAND_5GHZ));
    // }
    // std::cout << "Tx Last for " << txDuration.GetMicroSeconds() << std::endl;
    // std::cout << "RSSI " << rPacket.rssi << std::endl;
    // if (hdr.IsBeacon())
    // {
    //     std::cout << "Node Mac:" << ContextToMac(context) << " receiver:" << hdr.GetAddr1()
    //               << " sender:" << hdr.GetAddr2() << std::endl;
    // }

    // std::cout << "PHY-RX-START time=" << Simulator::Now().GetSeconds()
    //           << " node=" << ContextToNodeId(context) << std::endl;

    for (auto it : power)
    {
        // std::cout << "Band " << it.first << " rssi " << WToDbm(it.second) << std::endl;
        nodeRssi[ContextToNodeId(context)].emplace_back(WToDbm(it.second));
        // break;
    }

    // only once
    // for (auto it : power)
    // {
    //     // Check if the value is already in the vector
    //     if (std::find(nodeRssi[ContextToNodeId(context)].begin(),
    //                   nodeRssi[ContextToNodeId(context)].end(),
    //                   WToDbm(it.second)) == nodeRssi[ContextToNodeId(context)].end())
    //     {
    //         // Value is not in the vector, so add it
    //         nodeRssi[ContextToNodeId(context)].emplace_back(WToDbm(it.second));
    //         break;
    //     }
    //     // std::cout << "Band " << it.first << " rssi " << WToDbm(it.second) << std::endl;
    // }
}

// Drop while receiving packet
void
PhyDrop(std::string context, Ptr<const Packet> p, WifiPhyRxfailureReason reas)
{
    Ptr<Packet> packet = p->Copy();
    AirPacket rPacket = uniqueIdToPacket[nodePidToRxId[ContextToNodeId(context)][p->GetUid()]];
    // std::cout << "Drop receive " << rPacket.rxId << std::endl;
    // std::cout << "Node " << ContextToNodeId(context) << " Dropped due to " << reas << std::endl;

    rPacket.phyDropTime = Simulator::Now();
    rPacket.reason = reas;
    uniqueIdToPacket[rPacket.rxId] = rPacket;

    for (auto it : nodeRxPackets[rPacket.rxNodeID])
    {
        for (auto iter : nodeRxPackets[rPacket.rxNodeID])
        {
            if (it.rxId != iter.rxId)
            {
                overlapRxPackets[it.rxId].push_back(iter);
            }
        }
    }

    for (auto it : nodeRxPackets[rPacket.rxNodeID])
    {
        // First, sort the vector to bring duplicates together
        std::sort(overlapRxPackets[it.rxId].begin(), overlapRxPackets[it.rxId].end());
        // Use std::unique to remove duplicates (adjacent identical elements)
        overlapRxPackets[it.rxId].erase(
            std::unique(overlapRxPackets[it.rxId].begin(), overlapRxPackets[it.rxId].end()),
            overlapRxPackets[it.rxId].end());
    }

    // // Check if collisions happened during the preamble (preamble detection
    // // failures)
    // if (reas == WifiPhyRxfailureReason(PREAMBLE_DETECT_FAILURE) ||
    //     reas == WifiPhyRxfailureReason(BUSY_DECODING_PREAMBLE) ||
    //     reas == WifiPhyRxfailureReason(TXING) || reas == WifiPhyRxfailureReason(L_SIG_FAILURE) ||
    //     reas == WifiPhyRxfailureReason(HT_SIG_FAILURE) ||
    //     reas == WifiPhyRxfailureReason(SIG_A_FAILURE) ||
    //     reas == WifiPhyRxfailureReason(SIG_B_FAILURE) ||
    //     reas == WifiPhyRxfailureReason(EHT_SIG_FAILURE))
    // {
    // }
    // // Check if collisions happened during payload (RXING)
    // else if (reas == WifiPhyRxfailureReason::RXING)
    // {
    // }
    // else
    // {
    //     std::cout << reas << std::endl;
    // }

    // // For all packets received at the current node add them to the list of overlapping
    // // packets for the specific packet. If it is the first packet it is fine because this
    // // should be empty. If it is the second it is fine because before you added all packets
    // // from past.
    // for (auto it : nodeRxPackets[rPacket.rxNodeID])
    // {
    //     if (it != rPacket)
    //     {
    //         overlapRxPackets[rPacket.rxId].push_back(it);
    //     }
    // }

    // for (auto it : overlapRxPackets[rPacket.rxId])
    // {
    //     if (it != rPacket)
    //     {
    //         rPacket.ifPacketIds.push_back(it.rxId);
    //     }
    // }

    // nodeRxPackets[ContextToNodeId(context)].erase(
    //     std::remove(nodeRxPackets[ContextToNodeId(context)].begin(),
    //                 nodeRxPackets[ContextToNodeId(context)].end(),
    //                 rPacket),
    //     nodeRxPackets[ContextToNodeId(context)].end());
    // std::cout << "UniqueId: " << rPacket.rxId << " Sender: " << rPacket.senderNodeID
    //           << " Intended Receiver:" << rPacket.receiverNodeID
    //           << " Actual Recepient:" << rPacket.rxNodeID
    //           << " startTime:" << rPacket.startTime.GetSeconds() << " txPower:" <<
    //           rPacket.txPower
    //           << " rssi:" << rPacket.rssi << std::endl;
    // if (rPacket.ifPacketIds.size() > 0)
    // {
    //     std::cout << "Interfered with packets:" << std::endl;
    //     for (auto it : rPacket.ifPacketIds)
    //     {
    //         std::cout << it << std::endl;
    //     }
    // }

    // std::cout << "And was Dropped due to " << rPacket.reason << " at "
    //           << rPacket.phyDropTime.GetSeconds() << std::endl;

    WifiMacHeader hdr;
    packet->PeekHeader(hdr);
    // if (hdr.IsBeacon())
    // {
    //     std::cout << "Node Mac" << ContextToMac(context) << " Packet 1st address " <<
    //     hdr.GetAddr2()
    //               << std::endl;
    // }
    // Addr1 is the receiver address; skip drops produced by someone else asides from the
    // intended receiver
    if (hdr.GetAddr1() != ContextToMac(context))
    {
        return;
    }
    if (hdr.IsData())
    {
        nodeFailureCount[ContextToNodeId(context)][p->GetUid()].push_back(
            std::make_pair(reas, Simulator::Now()));
        drops++;

        typeFailCount[reas] += 1;
    }
}

void
PhyEnd(std::string context, Ptr<const Packet> p)
{
    // std::cout << "PHYRx End packet" << p->GetUid() << std::endl;

    Ptr<Packet> packet = p->Copy();

    WifiMacHeader hdr;
    packet->PeekHeader(hdr);

    if (hdr.GetAddr1() != ContextToMac(context))
    {
        return;
    }
    appTxrec++;
    nodeSuccessCount[ContextToNodeId(context)][p->GetUid()] = Simulator::Now();
    nodeWidthRxTime[ContextToNodeId(context)][20].push_back(Simulator::Now());
}

// /**
//  * Trace a packet reception.
//  *
//  * \param context The context.
//  * \param p The packet.
//  * \param channelFreqMhz The channel frequqncy.
//  * \param txVector The TX vector.
//  * \param aMpdu The AMPDU.
//  * \param signalNoise The signal and noise dBm.
//  * \param staId The STA ID.
//  */
// void
// TracePacketRx(std::string context,
//               Ptr<const Packet> p,
//               uint16_t channelFreqMhz,
//               WifiTxVector txVector,
//               MpduInfo aMpdu,
//               SignalNoiseDbm signalNoise,
//               uint16_t staId)
// {
//     // std::cout << "Context " << ContextToNodeId(context) << " StaId: " << staId << std::endl;
//     std::cout << "Start receive" << std::endl;

//     Ptr<Packet> packet = p->Copy();
//     AirPacket rPacket = uniqueIdToPacket[pidToTxId[p->GetUid()]];
//     nodePidToRxId[ContextToNodeId(context)][p->GetUid()] =
//         tagGenerator.generateUniqueTag(p->GetUid());
//     rPacket.rxNodeID = ContextToNodeId(context);
//     rPacket.startTime = Simulator::Now();
//     rPacket.signal = signalNoise.signal;
//     rPacket.noise = signalNoise.noise;

//     rPacket.rxId = nodePidToRxId[ContextToNodeId(context)][p->GetUid()];
//     // if (rPacket.rxId == 18612914)
//     // {
//     //     std::cout << "Start Receiving 18612914" << std::endl;
//     // }
//     uniqueIdToPacket[rPacket.rxId] = rPacket;
//     nodeRxPackets[rPacket.rxNodeID].push_back(rPacket);
//     // For all packets received at the current node add them to the list of overlapping packets
//     for
//     // the specific packet
//     for (auto it : nodeRxPackets[rPacket.rxNodeID])
//     {
//         if (it != rPacket)
//         {
//             overlapRxPackets[rPacket.rxId].push_back(it);
//         }
//     }
// }

int totalTxFinished = 0;

/**
 * PHY TX end trace.
 *
 * \param context The context.
 * \param p The packet.
 */
void
PhyTxDoneTrace(std::string context, Ptr<const Packet> p)
{
    nodePacketTxEndTime[ContextToNodeId(context)][p->GetUid()].push_back(Simulator::Now());
    totalTxFinished++;
    WifiMacHeader hdr;
    p->PeekHeader(hdr);

    if (hdr.IsData()) // ignore non-data frames
    {
        // std::cout << "Source node " << ContextToNodeId(context) << " PHY Tx UID " <<
        // p->GetUid()
        //           << " at T= " << Simulator::Now().GetSeconds() << " Size: " << p->GetSize()
        //           << std::endl;
        totalTx++;
    }
}

/**
 * PHY TX drop trace.
 *
 * \param context The context.
 * \param p The packet.
 */
void
PhyTxDropTrace(std::string context, Ptr<const Packet> p)
{
    // std::cout << "Drop?" << std::endl;
    nodePacketTxEndTime[ContextToNodeId(context)][p->GetUid()].push_back(Simulator::Now());
}

void
TracePacketTransmission(std::string context,
                        Ptr<const Packet> p,
                        uint16_t channelFreqMhz,
                        WifiTxVector txVector,
                        MpduInfo aMpdu,
                        uint16_t staId)
{
    Ptr<Packet> packet = p->Copy();

    if (txVector.IsAggregation())
    {
        AmpduSubframeHeader subHdr;

        uint32_t extractedLength;
        packet->RemoveHeader(subHdr);
        extractedLength = subHdr.GetLength();
        packet = packet->CreateFragment(0, static_cast<uint32_t>(extractedLength));
    }
    WifiMacHeader hdr;
    packet->PeekHeader(hdr);
    if (hdr.IsData()) // ignore non-data frames
    {
        nodeWidthTxTime[ContextToNodeId(context)][txVector.GetChannelWidth()].push_back(
            Simulator::Now());
    }
}

/**
 * Trace a packet reception.
 *
 * \param context The context.
 * \param p The packet.
 * \param channelFreqMhz The channel frequqncy.
 * \param txVector The TX vector.
 * \param aMpdu The AMPDU.
 * \param signalNoise The signal and noise dBm.
 * \param staId The STA ID.
 */
void
TracePacketReception(std::string context,
                     Ptr<const Packet> p,
                     uint16_t channelFreqMhz,
                     WifiTxVector txVector,
                     MpduInfo aMpdu,
                     SignalNoiseDbm signalNoise,
                     uint16_t staId)
{
    Ptr<Packet> packet = p->Copy();
    auto it = std::find(pid_r_packets.begin(), pid_r_packets.end(), packet->GetUid());

    if (it == pid_r_packets.end())
    {
        pid_r_packets.push_back(packet->GetUid());
    }
    else
    {
        return;
    }
    if (txVector.IsAggregation())
    {
        AmpduSubframeHeader subHdr;
        uint32_t extractedLength;
        packet->RemoveHeader(subHdr);
        extractedLength = subHdr.GetLength();
        packet = packet->CreateFragment(0, static_cast<uint32_t>(extractedLength));
    }
    WifiMacHeader hdr;
    packet->PeekHeader(hdr);
    if (hdr.IsData()) // ignore non-data frames
    {
        IncrementCounter(packetsReceived, hdr.GetAddr2());
        IncrementCounter(bytesReceived, hdr.GetAddr2(), packet->GetSize());

        auto itTimeFirstReceived = timeFirstReceived.find(hdr.GetAddr2());
        if (itTimeFirstReceived == timeFirstReceived.end())
        {
            timeFirstReceived.insert(std::make_pair(hdr.GetAddr2(), Simulator::Now()));
        }
        auto itTimeLastReceived = timeLastReceived.find(hdr.GetAddr2());
        if (itTimeLastReceived != timeLastReceived.end())
        {
            itTimeLastReceived->second = Simulator::Now();
        }
        else
        {
            timeLastReceived.insert(std::make_pair(hdr.GetAddr2(), Simulator::Now()));
        }
    }
    // if (hdr.GetAddr1() == ContextToMac(context))
    // {
    //     std::cout << "Same Context " << ContextToMac(context) << " ADDR1: " << hdr.GetAddr1()
    //               << " ADDR2: " << hdr.GetAddr2() << std::endl;
    // }
    // else
    // {
    //     std::cout << "Different Context " << ContextToMac(context) << " ADDR1: " <<
    //     hdr.GetAddr1()
    //               << " ADDR2: " << hdr.GetAddr2() << std::endl;
    // }
}

/**
 * Contention window trace.
 *
 * \param context The context.
 * \param cw The contention window.
 */
void
CwTrace(std::string context, uint32_t cw, uint8_t /* linkId */)
{
    // std::cout << Simulator::Now().GetSeconds() << " " << ContextToNodeId(context) << " " <<
    // cw
    //           << std::endl;
    nodeCw[ContextToNodeId(context)].push_back(cw);
}

/**
 * Backoff trace.
 *
 * \param context The context.
 * \param newVal The backoff value.
 */
void
BackoffTrace(std::string context, uint32_t newVal, uint8_t /* linkId */)
{
    // std::cout << Simulator::Now().GetSeconds() << " " << ContextToNodeId(context) << " " <<
    // newVal
    //           << std::endl;
    nodeBackoff[ContextToNodeId(context)].push_back(newVal);
}

/**
 * Report Rate changed.
 *
 * \param oldVal Old value.
 * \param newVal New value.
 */
void
RateChange(std::string context, uint64_t oldVal, uint64_t newVal)
{
    nodeMcs[ContextToNodeId(context)] = dataRateToMcs[newVal];
}

void
SpectrumRxTrace(std::string context,
                bool signalType,
                uint32_t senderNodeId,
                double rxPower,
                Time duration)
{
}

void
StartStatistics()
{
    for (auto devIt = devices.Begin(); devIt != devices.End(); devIt++)
    {
        Ptr<WifiNetDevice> dev = DynamicCast<WifiNetDevice>(*devIt);
        // trace packets forwarded up by the MAC layer
        dev->GetMac()->TraceConnectWithoutContext("MacRx", MakeCallback(&NotifyMacForwardUp));
        dev->GetPhy()->TraceConnectWithoutContext("PhyTxPsduBegin",
                                                  MakeCallback(&NotifyPsduForwardedDown));

        for (auto& ac : m_aciToString)
        {
            dev->GetMac()->GetTxopQueue(ac.first)->TraceConnectWithoutContext(
                "Enqueue",
                MakeBoundCallback(&NotifyEdcaEnqueue));
            dev->GetMac()->GetTxopQueue(ac.first)->TraceConnectWithoutContext(
                "Dequeue",
                MakeCallback(&NotifyMsduDequeuedFromEdcaQueue));
            dev->GetMac()->GetTxopQueue(ac.first)->TraceConnectWithoutContext(
                "DropAfterDequeue",
                MakeCallback(&NotifyMsduDroppedAfterDequeueFromEdcaQueue));
        }
    }
}

void
TrackTime()
{
    std::cout << "T=" << Simulator::Now().GetSeconds() << std::endl;
    Simulator::Schedule(Seconds(5), &TrackTime);
}

void
CheckAssociation()
{
    if (associatedStas < staNodes.GetN())
    {
        std::cout << "RESTARTED ASSOCIATION" << std::endl;
        for (uint32_t i = 0; i < staNodes.GetN(); i++)
        {
            Ptr<NetDevice> dev = staNodes.Get(i)->GetDevice(0);
            Ptr<WifiNetDevice> wifi_dev = DynamicCast<WifiNetDevice>(dev);

            Ptr<WifiPhy> dev_phy = wifi_dev->GetPhy();
            dev_phy->SetCcaSensitivityThreshold(-82);
            dev_phy->SetTxPowerStart(35);
            dev_phy->SetTxPowerEnd(35);

            Ptr<WifiMac> q_mac = wifi_dev->GetMac();

            Ptr<StaWifiMac> staMac = StaticCast<StaWifiMac>(q_mac);

            if (!(staMac->IsAssociated()))
            {
                staMac->ScanningTimeout(std::nullopt);
            }
        }
        for (uint32_t i = 0; i < apNodes.GetN(); i++)
        {
            Ptr<NetDevice> dev = apNodes.Get(i)->GetDevice(0);
            Ptr<WifiNetDevice> wifi_dev = DynamicCast<WifiNetDevice>(dev);

            Ptr<WifiPhy> dev_phy = wifi_dev->GetPhy();
            dev_phy->SetCcaSensitivityThreshold(-82);
            dev_phy->SetTxPowerStart(35);
            dev_phy->SetTxPowerEnd(35);
        }
        Simulator::Schedule(Seconds(1), &CheckAssociation);
    }
    else
    {
        std::cout << "associated N Sta: " << associatedStas << std::endl;
        for (uint32_t i = 0; i < staNodes.GetN(); i++)
        {
            Ptr<NetDevice> dev = staNodes.Get(i)->GetDevice(0);
            Ptr<WifiNetDevice> wifi_dev = DynamicCast<WifiNetDevice>(dev);

            Ptr<WifiPhy> dev_phy = wifi_dev->GetPhy();
            if (obssPd)
            {
                dev_phy->SetCcaSensitivityThreshold(-82);
            }
            else
            {
                dev_phy->SetCcaSensitivityThreshold(ccaSensitivity);
            }
            dev_phy->SetTxPowerStart(txPower);
            dev_phy->SetTxPowerEnd(txPower);
        }
        for (uint32_t i = 0; i < apNodes.GetN(); i++)
        {
            Ptr<NetDevice> dev = apNodes.Get(i)->GetDevice(0);
            Ptr<WifiNetDevice> wifi_dev = DynamicCast<WifiNetDevice>(dev);

            Ptr<WifiPhy> dev_phy = wifi_dev->GetPhy();
            if (obssPd)
            {
                dev_phy->SetCcaSensitivityThreshold(-82);
            }
            else
            {
                dev_phy->SetCcaSensitivityThreshold(ccaSensitivity);
            }
            dev_phy->SetTxPowerStart(txPower);
            dev_phy->SetTxPowerEnd(txPower);
        }
    }
}

void
GetRxPower(Ptr<TgaxResidentialPropagationLossModel> tgaxPropModel)
{
    for (uint32_t i = 0; i < wifiNodes.GetN(); i++)
    {
        Ptr<NetDevice> dev = wifiNodes.Get(i)->GetDevice(0);
        Ptr<WifiNetDevice> wifi_dev = DynamicCast<WifiNetDevice>(dev);
        Ssid ssid = wifi_dev->GetMac()->GetSsid();
        // Only count for nodes from first BSS; BSS-0
        if (!(ssid.IsEqual(Ssid("BSS-0"))))
        {
            continue;
        }
        Ptr<Object> object = wifiNodes.Get(i);
        Ptr<MobilityModel> model1 = object->GetObject<MobilityModel>();
        Ptr<WifiPhy> wifi_phy = wifi_dev->GetPhy();

        for (uint32_t x = 0; x < wifiNodes.GetN(); x++)
        {
            // Skip same nodes
            if (i == x)
            {
                continue;
            }

            Ptr<NetDevice> dev2 = wifiNodes.Get(x)->GetDevice(0);
            Ptr<WifiNetDevice> wifi_dev2 = DynamicCast<WifiNetDevice>(dev2);
            Ssid ssid2 = wifi_dev2->GetMac()->GetSsid();
            Ptr<Object> object2 = wifiNodes.Get(x);
            Ptr<MobilityModel> model2 = object2->GetObject<MobilityModel>();
            double rxPower = 0;
            for (int j = 0; j < 100; j++)
            {
                rxPower += tgaxPropModel->GetRxPower(wifi_phy->GetTxPowerStart(), model1, model2);
            }

            nodeRxPower[wifiNodes.Get(i)->GetId()][wifiNodes.Get(x)->GetId()] = (rxPower / 100);
        }
    }
}

/**
 * Print the buildings list in a format that can be used by Gnuplot to draw them.
 *
 * \param filename The output filename.
 */
void
PrintPythonPlotCSV(std::string filename)
{
    std::ofstream outFile;
    outFile.open(filename.c_str(), std::ios_base::trunc);
    if (!outFile.is_open())
    {
        NS_LOG_ERROR("Can't open file " << filename);
        return;
    }
    uint32_t index = 0;
    Ptr<Building> building;
    for (BuildingList::Iterator it = BuildingList::Begin(); it != BuildingList::End(); ++it)
    {
        ++index;
        Box box = (*it)->GetBoundaries();
        building = *it;
        int rowCount = 1;
        if (apNodeCount > 2)
        {
            rowCount = 2;
        }
        outFile << "box," << box.xMax - box.xMin << "," << box.yMax - box.yMin << "," << rowCount
                << std::endl;
    }
    double maxDistance;
    if (appType != "setup-done")
    { // Formula to draw radius of circle
        double max_loss = -(ccaSensitivity - txPower);
        maxDistance = pow(10, ((max_loss - 40.05 - 20 * std::log10(5e9 / 2.4e9)) / 20));
    }
    for (uint32_t i = 0; i < apNodes.GetN(); i++)
    {
        Ptr<NetDevice> dev = apNodes.Get(i)->GetDevice(0);
        Ptr<WifiNetDevice> wifi_dev = DynamicCast<WifiNetDevice>(dev);
        Ptr<Object> object = apNodes.Get(i);
        Ptr<MobilityModel> model = object->GetObject<MobilityModel>();
        Vector pos = model->GetPosition();
        Ssid ssid = wifi_dev->GetMac()->GetSsid();

        if (appType == "setup-done")
        {
            std::string configString = configuration[apNodes.Get(i)->GetId()];
            std::vector<std::string> configValues = csv_split(configString, ',');
            double m_ccaSensitivity = std::stoi(configValues[1]);
            double m_txPower = std::stoi(configValues[2]);
            // Formula to draw radius of circle
            double max_loss = -(m_ccaSensitivity - m_txPower); // TODO: fix to specific tx power
            maxDistance =
                (max_loss - 40.05 - 20 * std::log10(5e9 / 2.4e9)) / (5 - 4 * std::log10(5));
        }
        outFile << "AP," << pos.x << "," << pos.y << "," << ssid.PeekString() << "-"
                << apNodes.Get(i)->GetId() << "-"
                << "HeMcs" << nodeMcs[apNodes.Get(i)->GetId()] << "," << maxDistance << std::endl;
    }
    for (uint32_t i = 0; i < staNodes.GetN(); i++)
    {
        Ptr<NetDevice> dev = staNodes.Get(i)->GetDevice(0);
        Ptr<WifiNetDevice> wifi_dev = DynamicCast<WifiNetDevice>(dev);
        Ptr<Object> object = staNodes.Get(i);
        Ptr<MobilityModel> model = object->GetObject<MobilityModel>();
        Vector pos = model->GetPosition();
        Ssid ssid = wifi_dev->GetMac()->GetSsid();

        if (appType == "setup-done")
        {
            std::string configString = configuration[staNodes.Get(i)->GetId()];

            std::vector<std::string> configValues = csv_split(configString, ',');
            double m_ccaSensitivity = std::stoi(configValues[1]);
            double m_txPower = std::stoi(configValues[2]);
            // Formula to draw radius of circle
            double max_loss = -(m_ccaSensitivity - m_txPower); // TODO: fix to specific tx power
            maxDistance =
                (max_loss - 40.05 - 20 * std::log10(5e9 / 2.4e9)) / (5 - 4 * std::log10(5));
        }
        outFile << "STA," << pos.x << "," << pos.y << "," << ssid.PeekString() << "-"
                << staNodes.Get(i)->GetId() << "-"
                << "HeMcs" << nodeMcs[staNodes.Get(i)->GetId()] << "," << maxDistance << std::endl;
    }
}

void
AssociatedSta(uint16_t aid, Mac48Address addy /* addr */)
{
    associatedStas++;
    std::cout << "Node " << MacAddressToNodeId(addy)
              << " associated at T=" << Simulator::Now().GetSeconds() << std::endl;
}

void
DeAssociatedSta(uint16_t aid, Mac48Address /* addr */)
{
    deassociatedStas++;
}

std::string
AddressToString(const Address& addr)
{
    std::stringstream addressStr;
    addressStr << InetSocketAddress::ConvertFrom(addr).GetIpv4() << ":"
               << InetSocketAddress::ConvertFrom(addr).GetPort();
    return addressStr.str();
}

// Works by reading the full file into a map that relates a node to a string to later be parsed
// in main
std::map<int, std::string>
readConfigFile(const std::string& filename)
{
    std::map<int, std::string> config;

    std::ifstream configFile(filename);
    if (!configFile)
    {
        std::cerr << "Error opening configuration file: " << filename << std::endl;
        return config;
    }

    std::string line;
    std::string ready;
    while (std::getline(configFile, line))
    {
        if (!line.find('#'))
        {
            continue;
        }
        size_t delimiterPos = line.find(':');
        if (delimiterPos != std::string::npos)
        {
            int node = std::stoi(line.substr(0, delimiterPos));
            std::string configLine = line.substr(delimiterPos + 1);
            config[node] = configLine;
        }
    }

    configFile.close();
    return config;
}

void
CreateTrafficConfigurationTemplate(std::string filename)
{
    std::ofstream outFile;
    outFile.open(filename.c_str(), std::ios_base::trunc);
    if (!outFile.is_open())
    {
        NS_LOG_ERROR("Can't open file " << filename);
        return;
    }
    outFile << "#NodeId:TrafficType,CcaSensitivity,TxPower,ChannelWidth,ChannelNumber,"
               "ChannelIndex\n"
            << std::endl;
    for (uint32_t i = 0; i < apNodes.GetN(); i++)
    {
        outFile << "#BSS-" << i << "\n#AP\n"
                << i << ":"
                << "\n#STA" << std::endl;
        for (uint32_t x = 0; x < staNodes.GetN(); x += apNodes.GetN())
        {
            outFile << staNodes.Get(x + i)->GetId() << ":" << std::endl;
        }
        outFile << std::endl;
    }
    outFile.close();
}

void
PlotTxTimes(std::vector<overlappingPackets> txList)
{
    std::ofstream outFile;
    outFile.open("test-plot.csv", std::ofstream::out | std::ofstream::trunc);
    outFile << "Source Node,PacketId,bool,Start Time,End Time,RSSI" << std::endl;

    std::vector<overlappingPackets> droppedTxList;

    // std::cout << "TxList size " << txList.size() << std::endl;

    for (const auto& packet : txList)
    {
        Ptr<Object> object1 = wifiNodes.Get(packet.nodeID);
        Ptr<MobilityModel> model1 = object1->GetObject<MobilityModel>();

        Ptr<Object> object2 = wifiNodes.Get(packet.rxNodeID);
        Ptr<MobilityModel> model2 = object2->GetObject<MobilityModel>();
        double distance = model1->GetDistanceFrom(model2);
        /**
         * The formula is:
         * rx = 10 * log (Pr0(tx)) - n * 10 * log (d/d0)
         *
         * Pr0: rx power at reference distance d0 (W)
         * d0: reference distance: 1.0 (m)
         * d: distance (m)
         * tx: tx power (dB)
         * rx: dB
         *
         * Which, in our case is:
         *
         * rx = rx0(tx) - 10 * n * log (d/d0)
         */
        double pathLossDb = 10 * 3.5 * std::log10(distance / 1);
        double rxc = -50 - pathLossDb + txPower;

        if (drops)
        {
            for (auto packetReasTime : nodeFailureCount)
            {
                auto failTime = packetReasTime.second[packet.packet];
                for (const auto& reasTime : failTime)
                {
                    overlappingPackets oPackets;
                    oPackets = packet;
                    // oPackets.rxNodeID = packetReasTime.first;
                    // oPackets.reason = reasTime.first;
                    // oPackets.phyDropTime = reasTime.second;
                    if (packet.startTime <= reasTime.second && packet.endTime > reasTime.second)
                    {
                        droppedTxList.push_back(oPackets);

                        // outFile << packet.nodeID << "," << packet.packet << "," <<
                        // reasTime.first
                        //         << "," << packet.startTime.GetSeconds() << ","
                        //         << packet.endTime.GetSeconds() << std::endl;
                        if (reasTime.first == WifiPhyRxfailureReason(RXING))
                        {
                            outFile << packet.nodeID << "," << packet.packet << ","
                                    << reasTime.first << "," << packet.startTime.GetSeconds() << ","
                                    << packet.endTime.GetSeconds() << "," << rxc << std::endl;
                        }
                        else
                        {
                            outFile << packet.nodeID << "," << packet.packet << ",blue,"
                                    << packet.startTime.GetSeconds() << ","
                                    << packet.endTime.GetSeconds() << "," << rxc << std::endl;
                        }
                    }
                }
            }
        }
        else
        {
            outFile << packet.nodeID << "," << packet.packet << ",green,"
                    << packet.startTime.GetSeconds() << "," << packet.endTime.GetSeconds() << ","
                    << rxc << std::endl;
        }
    }
    if (drops)
    {
        for (auto dropped : droppedTxList)
        {
            txList.erase(std::remove(txList.begin(), txList.end(), dropped), txList.end());
        }
        std::cout << "TxList size " << txList.size() << std::endl;
        for (const auto& packet : txList)
        {
            Ptr<Object> object1 = wifiNodes.Get(packet.nodeID);
            Ptr<MobilityModel> model1 = object1->GetObject<MobilityModel>();

            Ptr<Object> object2 = wifiNodes.Get(packet.rxNodeID);
            Ptr<MobilityModel> model2 = object2->GetObject<MobilityModel>();
            double distance = model1->GetDistanceFrom(model2);
            /**
             * The formula is:
             * rx = 10 * log (Pr0(tx)) - n * 10 * log (d/d0)
             *
             * Pr0: rx power at reference distance d0 (W)
             * d0: reference distance: 1.0 (m)
             * d: distance (m)
             * tx: tx power (dB)
             * rx: dB
             *
             * Which, in our case is:
             *
             * rx = rx0(tx) - 10 * n * log (d/d0)
             */
            double pathLossDb = 10 * 3.5 * std::log10(distance / 1);
            double rxc = -50 - pathLossDb + txPower;

            outFile << packet.nodeID << "," << packet.packet << ",green,"
                    << packet.startTime.GetSeconds() << "," << packet.endTime.GetSeconds() << ","
                    << rxc << std::endl;
        }
    }
    outFile.close();
}

void
createPacketPairs()
{
    std::vector<overlappingPackets> packetPossibleOverlapList;
    // packetPossibleOverlapList.reserve(nodePacketTxTime.size() * average_packets_per_node);

    for (const auto& nodePacketTime : nodePacketTxTime)
    {
        uint32_t nodeID = nodePacketTime.first;

        for (const auto& packetTime : nodePacketTime.second)
        {
            uint32_t packetID = packetTime.first;

            const auto& txEndTimes = nodePacketTxEndTime[nodeID][packetID];
            const size_t overlapCount = std::min(packetTime.second.size(), txEndTimes.size());

            for (size_t i = 0; i < overlapCount; i++)
            {
                overlappingPackets oPackets;
                oPackets.nodeID = nodeID;
                oPackets.packet = packetID;
                oPackets.startTime = packetTime.second[i].first;
                oPackets.rxNodeID = packetTime.second[i].second;
                oPackets.endTime = txEndTimes[i];
                packetPossibleOverlapList.push_back(oPackets);
            }
        }
    }

    // PlotTxTimes(packetPossibleOverlapList);

    std::vector<overlappingPackets> packetOverlapList2;
    packetOverlapList2.reserve(packetPossibleOverlapList.size());

    for (const auto& packet : packetPossibleOverlapList)
    {
        for (const auto& ifPacket : packetPossibleOverlapList)
        {
            if (packet.endTime >= ifPacket.startTime && packet.startTime <= ifPacket.endTime)
            {
                overlappingPackets oPackets;
                oPackets = packet;
                oPackets.ifNodeID = ifPacket.nodeID;
                oPackets.ifPacket = ifPacket.packet;
                oPackets.ifStartTime = ifPacket.startTime;
                oPackets.ifEndTime = ifPacket.endTime;
                oPackets.sync = (std::abs(packet.startTime.GetMicroSeconds() -
                                          ifPacket.startTime.GetMicroSeconds()) < 4)
                                    ? "synchronously"
                                    : "asynchronously";
                packetOverlapList2.push_back(oPackets);
            }
        }
    }

    for (const auto& packet : packetOverlapList2)
    {
        for (const auto& packetReasTime : nodeFailureCount)
        {
            auto iter = packetReasTime.second.find(packet.packet);
            if (iter != packetReasTime.second.end())
            {
                for (const auto& reasTime : iter->second)
                {
                    if (packet.startTime <= reasTime.second && packet.endTime > reasTime.second)
                    {
                        overlappingPackets oPackets;
                        oPackets = packet;
                        oPackets.rxNodeID = packetReasTime.first;
                        oPackets.reason = reasTime.first;
                        oPackets.phyDropTime = reasTime.second;
                        // Skip adding overlap if source node is the same as interfering node or
                        // the interfering packet is the same as the tx packet
                        if (!((packet.nodeID == packet.ifNodeID) ||
                              (packet.packet == packet.ifPacket)))
                        {
                            // Skip adding if the drop reason is TXING and the ifNode is not the
                            // rxNode (how could you be txing if the interferer is not the node
                            // that noticed the txing? <-basically)
                            if (((oPackets.reason == WifiPhyRxfailureReason(TXING)) ||
                                 oPackets.reason ==
                                     WifiPhyRxfailureReason(RECEPTION_ABORTED_BY_TX)) &&
                                (packet.ifNodeID != oPackets.rxNodeID))
                            {
                                continue;
                            }
                            // Skip adding if the drop reason is RXING or BUSY_DECODING_PREAMBLE
                            // and the interferer node is the receiving node
                            else if (((oPackets.reason == WifiPhyRxfailureReason(RXING)) ||
                                      (oPackets.reason ==
                                       WifiPhyRxfailureReason(BUSY_DECODING_PREAMBLE)) ||
                                      (oPackets.reason ==
                                       WifiPhyRxfailureReason(PREAMBLE_DETECT_FAILURE))) &&
                                     (packet.ifNodeID == oPackets.rxNodeID))
                            {
                                continue;
                            }
                            // Skip adding overlapping packets that were received at the same
                            // time but got dropped due to RXING because it means a previous
                            // packet was already being decoded when this two additional signals
                            // colided due to the same backoff
                            else if (oPackets.reason == WifiPhyRxfailureReason(RXING) &&
                                     oPackets.sync == "synchronously")
                            {
                                continue;
                            }
                            else
                            {
                                packetOverlapList.emplace_back(oPackets);
                            }
                        }
                        else
                        {
                            continue;
                        }
                    }
                }
            }
        }
    }

    for (const auto& packetSTime : nodeSuccessCount)
    {
        for (const auto& packet : packetOverlapList2)
        {
            auto iter = packetSTime.second.find(packet.packet);
            if (iter != packetSTime.second.end())
            {
                if (!((packet.nodeID == packet.ifNodeID) || (packet.packet == packet.ifPacket)))
                {
                    if (packet.ifEndTime.GetSeconds() != 0)
                    {
                        if (std::abs(iter->second.GetNanoSeconds() -
                                     packet.endTime.GetNanoSeconds()) <= 30)
                        {
                            overlappingPackets oPackets;
                            oPackets = packet;
                            oPackets.rxNodeID = packetSTime.first;
                            oPackets.phyDropTime = iter->second;
                            packetOverlapSuccessList.emplace_back(oPackets);
                        }
                    }
                }
            }
        }
    }
}

struct Point
{
    double x;
    double y;
};

Point
generateRandomPointInCircle(double radius, Point origin)
{
    Point result;

    double randomRadius = sqrt(radius * radius * randomAngle->GetValue(0.0, 1.0));
    double randomAngleInRadians = 2 * M_PI * randomAngle->GetValue(0.0, 1.0);

    result.x = origin.x + randomRadius * cos(randomAngleInRadians);
    result.y = origin.y + randomRadius * sin(randomAngleInRadians);

    return result;
}

int
main(int argc, char* argv[])
{
    duration = 100;    ///< duration (in seconds)
    bool pcap = false; ///< Flag to enable/disable PCAP files generation
    uint32_t seedNumber = 1;

    double frequency = 5;       ///< The operating frequency band in GHz: 2.4, 5 or 6
    uint16_t channelWidth = 20; ///< The constant channel width in MHz (only for 11n/ac/ax)
    uint16_t gi = 3200;         ///< The guard interval in nanoseconds (800 or 400 for
                                ///< 11n/ac, 800 or 1600 or 3200 for 11 ax)
    uint16_t pktInterval =
        1000; ///< The socket packet interval in microseconds (a higher value is needed to reach
    ///< saturation conditions as the channel bandwidth or the MCS increases)

    txPower = 16; ///< The transmit power of all nodes in dBm (or if --app=setup-done, custom
                  ///< txPowers)
    ccaSensitivity = -82;
    std::string standard("11ax"); ///< the 802.11 standard

    int mcs = -1;

    networkSize = 0;
    // Disable fragmentation and RTS/CTS
    Config::SetDefault("ns3::WifiRemoteStationManager::FragmentationThreshold",
                       StringValue("22000"));
    Config::SetDefault("ns3::WifiRemoteStationManager::RtsCtsThreshold", StringValue("22000"));
    // Disable short retransmission failure (make retransmissions persistent)
    Config::SetDefault("ns3::WifiRemoteStationManager::MaxSlrc",
                       UintegerValue(std::numeric_limits<uint32_t>::max()));
    Config::SetDefault("ns3::WifiRemoteStationManager::MaxSsrc",
                       UintegerValue(std::numeric_limits<uint32_t>::max()));
    // Set maximum queue size to the largest value and set maximum queue delay to be larger than
    // the simulation time
    Config::SetDefault("ns3::WifiMacQueue::MaxSize",
                       QueueSizeValue(QueueSize(QueueSizeUnit::PACKETS,
                                                100))); // TODO: set to a smaller value. 100?
    Config::SetDefault("ns3::WifiMacQueue::MaxDelay", TimeValue(Seconds(20 * duration)));
    bool calculateStats = false;
    int ring = 0;
    std::string topology = "square";
    bool bssColor = true;

    double edThreshold = -62;
    CommandLine cmd(__FILE__);
    cmd.AddValue("pktSize", "The packet size in bytes", pktSize);

    cmd.AddValue("ed", "edThreshold for all secondary channels", edThreshold);
    cmd.AddValue("rng", "The seed run number", seedNumber);
    cmd.AddValue("app",
                 "The type of application to set. (constant,bursty,bursty-trace,setup,setup-done)",
                 appType);
    cmd.AddValue("prop", "The propagation loss model", propagationModel);
    cmd.AddValue("obssPd", "Use OBSS-PD", obssPd);
    cmd.AddValue("ring", "Set ring topology or not", ring);
    cmd.AddValue("ccaSensitivity", "The cca sensitivity (-82dBm)", ccaSensitivity);
    cmd.AddValue("duration", "Time duration for each trial in seconds", duration);
    cmd.AddValue("pcap", "Enable/disable PCAP tracing", pcap);

    cmd.AddValue("networkSize", "Number of stations per bss", networkSize);
    cmd.AddValue("standard", "Set the standard (11a, 11b, 11g, 11n, 11ac, 11ax)", standard);
    cmd.AddValue("apNodes", "Number of APs", apNodeCount);
    cmd.AddValue("phyMode", "Set the constant PHY mode string used to transmit frames", phyMode);
    cmd.AddValue("frequency", "Set the operating frequency band in GHz: 2.4, 5 or 6", frequency);
    cmd.AddValue("overlapStats",
                 "Enable the calculation of overlapping packets and their source",
                 calculateStats);
    cmd.AddValue("channelWidth",
                 "Set the constant channel width in MHz (only for 11n/ac/ax)",
                 channelWidth);
    cmd.AddValue("gi",
                 "Set the the guard interval in nanoseconds (800 or 400 for 11n/ac, 800 or 1600 or "
                 "3200 for 11 ax)",
                 gi);
    cmd.AddValue("maxMpdus",
                 "Set the maximum number of MPDUs in A-MPDUs (0 to disable MPDU aggregation)",
                 maxMpdus);
    cmd.AddValue("radius", "Set the radius in meters between the AP and the STAs", radius);
    cmd.AddValue("txPower", "Set the transmit power of all nodes in dBm", txPower);
    cmd.AddValue("pktInterval", "Set the socket packet interval in microseconds", pktInterval);
    cmd.AddValue("distanceAps", "Set the size of the box in meters", distanceAps);
    cmd.AddValue("bssColor", "Enable BSS Color", bssColor);

    cmd.AddValue("topology", "Set the type of topology", topology);

    cmd.Parse(argc, argv);

    RngSeedManager::SetSeed(seedNumber);
    RngSeedManager::SetRun(seedNumber);

    // Populates a map that relates datarate to MCS
    for (int i = 0; i < 12; i++)
    {
        dataRateToMcs[HePhy::GetDataRate(i, channelWidth, gi, 1)] = i;
    }
    // If not default get value from command line "HeMcs10"
    if ((phyMode != "OfdmRate54Mbps") && (phyMode != "auto") && (phyMode != "ideal"))
    {
        mcs = std::stoi(phyMode.substr(phyMode.find("s") + 1));
    }

    apNodes.Create(apNodeCount);
    staNodes.Create(apNodeCount * networkSize);

    // Generate "config.txt" if setup not done
    if (appType == "setup")
    {
        CreateTrafficConfigurationTemplate("config.txt");
        std::cout << "Created config files for traffic based on current topology. Specify each "
                     "traffic type and run --app=setup-done. Traffic "
                     "types(none,constant,bursty,bursty-trace-TRACELOCATION)"
                  << std::endl;
        return 0;
    }
    // Use configuration found in "config.txt"
    else if (appType == "setup-done")
    {
        configuration = readConfigFile("config.txt");
    }

    WifiStandard wifiStandard;
    if (standard == "11a")
    {
        wifiStandard = WIFI_STANDARD_80211a;
        frequency = 5;
        channelWidth = 20;
    }
    else if (standard == "11b")
    {
        wifiStandard = WIFI_STANDARD_80211b;
        frequency = 2.4;
        channelWidth = 22;
    }
    else if (standard == "11g")
    {
        wifiStandard = WIFI_STANDARD_80211g;
        frequency = 2.4;
        channelWidth = 20;
    }
    else if (standard == "11n")
    {
        if (frequency == 2.4)
        {
            wifiStandard = WIFI_STANDARD_80211n;
        }
        else if (frequency == 5)
        {
            wifiStandard = WIFI_STANDARD_80211n;
        }
        else
        {
            NS_FATAL_ERROR("Unsupported frequency band " << frequency << " GHz for standard "
                                                         << standard);
        }
    }
    else if (standard == "11ac")
    {
        wifiStandard = WIFI_STANDARD_80211ac;
        frequency = 5;
    }
    else if (standard == "11ax")
    {
        if (frequency == 2.4)
        {
            wifiStandard = WIFI_STANDARD_80211ax;
        }
        else if (frequency == 5)
        {
            wifiStandard = WIFI_STANDARD_80211ax;
        }
        else if (frequency == 6)
        {
            wifiStandard = WIFI_STANDARD_80211ax;
        }
        else
        {
            NS_FATAL_ERROR("Unsupported frequency band " << frequency << " GHz for standard "
                                                         << standard);
        }
    }
    else
    {
        NS_FATAL_ERROR("Unsupported standard: " << standard);
    }

    if (appType != "setup-done")
    {
        std::string channelStr = "{0, " + std::to_string(channelWidth) + ", BAND_" +
                                 (frequency == 2.4 ? "2_4" : (frequency == 5 ? "5" : "6")) +
                                 "GHZ, 0}";
        Config::SetDefault("ns3::WifiPhy::ChannelSettings", StringValue(channelStr));
    }

    Ptr<MultiModelSpectrumChannel> spectrumChannel = CreateObject<MultiModelSpectrumChannel>();

    if (frequency == 6)
    {
        if (propagationModel == "log")
        {
            // Reference Loss for Friss at 1 m with 6.0 GHz
            Ptr<LogDistancePropagationLossModel> lossModel =
                CreateObject<LogDistancePropagationLossModel>();
            lossModel->SetAttribute("Exponent", DoubleValue(2.0));
            lossModel->SetAttribute("ReferenceDistance", DoubleValue(1.0));
            lossModel->SetAttribute("ReferenceLoss", DoubleValue(49.013));
            spectrumChannel->AddPropagationLossModel(lossModel);
        }
        else if (propagationModel == "tgax")
        {
            Ptr<TgaxResidentialPropagationLossModel> lossModel =
                CreateObject<TgaxResidentialPropagationLossModel>();
            lossModel->SetAttribute("Frequency", DoubleValue(6e9));
            lossModel->SetAttribute("ShadowSigma", DoubleValue(5.0));
        }
        else if (propagationModel == "fixed")
        {
            Ptr<FixedRssLossModel> lossModel = CreateObject<FixedRssLossModel>();
            lossModel->SetAttribute("Rss", DoubleValue(-80));
        }
    }
    else if (frequency == 5)
    {
        if (propagationModel == "log")
        {
            // Reference Loss for Friss at 1 m with 5.15 GHz
            Ptr<LogDistancePropagationLossModel> lossModel =
                CreateObject<LogDistancePropagationLossModel>();
            lossModel->SetAttribute("Exponent", DoubleValue(3.5));
            lossModel->SetAttribute("ReferenceDistance", DoubleValue(1.0));
            lossModel->SetAttribute("ReferenceLoss", DoubleValue(50));
            spectrumChannel->AddPropagationLossModel(lossModel);
        }
        else if (propagationModel == "tgax")
        {
            Ptr<TgaxResidentialPropagationLossModel> lossModel =
                CreateObject<TgaxResidentialPropagationLossModel>();
            lossModel->SetAttribute("Frequency", DoubleValue(5e9));
            lossModel->SetAttribute("ShadowSigma", DoubleValue(5.0));
        }
        else if (propagationModel == "fixed")
        {
            Ptr<FixedRssLossModel> lossModel = CreateObject<FixedRssLossModel>();
            lossModel->SetAttribute("Rss", DoubleValue(-80));
        }
    }
    else
    {
        // Reference Loss for Friss at 1 m with 2.4 GHz
        if (propagationModel == "log")
        {
            Ptr<LogDistancePropagationLossModel> lossModel =
                CreateObject<LogDistancePropagationLossModel>();
            lossModel->SetAttribute("Exponent", DoubleValue(2.0));
            lossModel->SetAttribute("ReferenceDistance", DoubleValue(1.0));
            lossModel->SetAttribute("ReferenceLoss", DoubleValue(40.046));
        }
        else if (propagationModel == "tgax")
        {
            Ptr<TgaxResidentialPropagationLossModel> lossModel =
                CreateObject<TgaxResidentialPropagationLossModel>();
            lossModel->SetAttribute("Frequency", DoubleValue(2.4e9));
            lossModel->SetAttribute("ShadowSigma", DoubleValue(5.0));
        }
        else if (propagationModel == "fixed")
        {
            Ptr<FixedRssLossModel> lossModel = CreateObject<FixedRssLossModel>();
            lossModel->SetAttribute("Rss", DoubleValue(-80));
        }
    }

    WifiHelper wifi;
    wifi.SetStandard(wifiStandard);
    if (phyMode == "ideal")
    {
        wifi.SetRemoteStationManager("ns3::IdealWifiManager");
    }
    else if (phyMode == "auto")
    {
        std::cout << "Using Distance Based Manager" << std::endl;
        wifi.SetRemoteStationManager("ns3::DistanceBasedWifiManager",
                                     "DataMode",
                                     StringValue("HeMcs0"),
                                     "ControlMode",
                                     StringValue("OfdmRate54Mbps"));
    }
    else
    {
        wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                     "DataMode",
                                     StringValue(phyMode),
                                     "ControlMode",
                                     StringValue("OfdmRate54Mbps"));
    }

    SpectrumWifiPhyHelper phy;
    phy.SetErrorRateModel("ns3::TableBasedErrorRateModel");
    // Ptr<SimpleFrameCaptureModel> frameCaptureModel = CreateObject<SimpleFrameCaptureModel>();
    // phy.SetFrameCaptureModel("ns3::SimpleFrameCaptureModel");

    phy.SetChannel(spectrumChannel);
    phy.SetPcapDataLinkType(WifiPhyHelper::DLT_IEEE802_11_RADIO);

    if (appType != "setup-done")
    {
        if (obssPd)
        {
            phy.Set("CcaSensitivity", DoubleValue(-82));
            phy.SetPreambleDetectionModel("ns3::ThresholdPreambleDetectionModel",
                                          "MinimumRssi",
                                          DoubleValue(-82));
            wifi.SetObssPdAlgorithm("ns3::ConstantObssPdAlgorithm",
                                    "ObssPdLevel",
                                    DoubleValue(ccaSensitivity));
        }
        else
        {
            phy.Set("CcaSensitivity", DoubleValue(ccaSensitivity));
            phy.SetPreambleDetectionModel("ns3::ThresholdPreambleDetectionModel",
                                          "MinimumRssi",
                                          DoubleValue(ccaSensitivity));
        }
        phy.Set("TxPowerStart", DoubleValue(txPower));
        phy.Set("TxPowerEnd", DoubleValue(txPower));
        // phy.Set("RxSensitivity", DoubleValue(-300));
    }
    uint64_t beaconInterval = 100 * 1024;

    WifiMacHelper mac;
    for (int i = 0; i < apNodeCount; ++i)
    {
        if (appType == "setup-done")
        {
            std::string configString = configuration[apNodes.Get(i)->GetId()];
            std::vector<std::string> configValues = csv_split(configString, ',');
            double m_ccaSensitivity = std::stoi(configValues[1]);
            double m_txPower = std::stoi(configValues[2]);
            txPower = m_txPower;
            if (obssPd)
            {
                phy.Set("CcaSensitivity", DoubleValue(-82));
                phy.SetPreambleDetectionModel("ns3::ThresholdPreambleDetectionModel",
                                              "MinimumRssi",
                                              DoubleValue(-82));
                wifi.SetObssPdAlgorithm("ns3::ConstantObssPdAlgorithm",
                                        "ObssPdLevel",
                                        DoubleValue(m_ccaSensitivity));
            }
            else
            {
                phy.Set("CcaSensitivity", DoubleValue(m_ccaSensitivity));
                ccaSensitivity = m_ccaSensitivity;
                phy.SetPreambleDetectionModel("ns3::ThresholdPreambleDetectionModel",
                                              "MinimumRssi",
                                              DoubleValue(m_ccaSensitivity));
            }
            // std::cout << "TxPower: " << m_txPower << std::endl;
            phy.Set("TxPowerStart", DoubleValue(m_txPower));
            phy.Set("TxPowerEnd", DoubleValue(m_txPower));
            std::string chStr = "{" + configValues[4] + "," + configValues[3] + ", BAND_5GHZ, " +
                                configValues[5] + "}";

            phy.Set("ChannelSettings", StringValue(chStr));
        }
        std::string ssi = "BSS-" + std::to_string(i);
        Ssid ssid = Ssid(ssi);
        bssNode[apNodes.Get(i)->GetId()] = i;
        mac.SetType("ns3::ApWifiMac",
                    "BeaconInterval",
                    TimeValue(MicroSeconds(beaconInterval)),
                    "Ssid",
                    SsidValue(ssid));

        NetDeviceContainer tmp = wifi.Install(phy, mac, apNodes.Get(i));

        apDevices.Add(tmp.Get(0));
        devices.Add(tmp.Get(0));
        wifiNodes.Add(apNodes.Get(i));
        std::cout << "AP MAC: " << tmp.Get(0)->GetAddress() << "," << ssi << std::endl;
    }

    for (uint32_t i = 0; i < (apNodeCount * networkSize); ++i)
    {
        if (appType == "setup-done")
        {
            std::string configString = configuration[staNodes.Get(i)->GetId()];

            std::vector<std::string> configValues = csv_split(configString, ',');
            double m_ccaSensitivity = std::stoi(configValues[1]);
            double m_txPower = std::stoi(configValues[2]);

            if (obssPd)
            {
                phy.Set("CcaSensitivity", DoubleValue(-82));
                phy.SetPreambleDetectionModel("ns3::ThresholdPreambleDetectionModel",
                                              "MinimumRssi",
                                              DoubleValue(-82));
                wifi.SetObssPdAlgorithm("ns3::ConstantObssPdAlgorithm",
                                        "ObssPdLevel",
                                        DoubleValue(m_ccaSensitivity));
            }
            else
            {
                phy.Set("CcaSensitivity", DoubleValue(m_ccaSensitivity));
                ccaSensitivity = m_ccaSensitivity;
                phy.SetPreambleDetectionModel("ns3::ThresholdPreambleDetectionModel",
                                              "MinimumRssi",
                                              DoubleValue(m_ccaSensitivity));
            }

            phy.Set("TxPowerStart", DoubleValue(m_txPower));
            phy.Set("TxPowerEnd", DoubleValue(m_txPower));

            std::string chStr = "{" + configValues[4] + "," + configValues[3] + ", BAND_5GHZ, " +
                                configValues[5] + "}";
            phy.Set("ChannelSettings", StringValue(chStr));
        }
        // i % apNodeCount makes it so you can give each sta of the appropiate AP the correct
        // SSID
        std::string ssi = "BSS-" + std::to_string(i % apNodeCount);
        Ssid ssid = Ssid(ssi);
        bssNode[staNodes.Get(i)->GetId()] = i % apNodeCount;
        mac.SetType("ns3::StaWifiMac",
                    "MaxMissedBeacons",
                    UintegerValue(std::numeric_limits<uint32_t>::max()),
                    "Ssid",
                    SsidValue(ssid));
        NetDeviceContainer tmp = wifi.Install(phy, mac, staNodes.Get(i));

        devices.Add(tmp.Get(0));
        staDevices.Add(tmp.Get(0));
        wifiNodes.Add(staNodes.Get(i));
        std::cout << "STA: " << i << std::endl;
        std::cout << "STA MAC: " << tmp.Get(0)->GetAddress() << "," << ssi << std::endl;
    }
    wifi.AssignStreams(devices, 0);

    // Set guard interval
    Config::Set("/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/HeConfiguration/"
                "GuardInterval",
                TimeValue(NanoSeconds(gi)));

    // Config::Set("/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Mac/$ns3::WifiMac/BE_Txop/MaxCw",
    //             UintegerValue(2000));

    // Config::Set("/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Mac/$ns3::WifiMac/BE_Txop/MinCw",
    //             UintegerValue(1500));

    std::tuple<double, double, double> edThresholds{edThreshold, edThreshold, edThreshold};
    // Configure AP aggregation and ED-Thresholds
    for (int i = 0; i < apNodeCount; ++i)
    {
        Ptr<NetDevice> dev = apNodes.Get(i)->GetDevice(0);

        Ptr<WifiNetDevice> wifi_dev = DynamicCast<WifiNetDevice>(dev);

        Ptr<HeConfiguration> heConfiguration = wifi_dev->GetHeConfiguration();
        if (bssColor)
        {
            std::cout << "Bss color: " << i + 1 << std::endl;
            heConfiguration->SetAttribute("BssColor", UintegerValue(i + 1));
        }

        wifi_dev->GetVhtConfiguration()->SetSecondaryCcaSensitivityThresholds(edThresholds);
        wifi_dev->GetMac()->SetAttribute("BE_MaxAmpduSize",
                                         UintegerValue(maxMpdus * (pktSize + 50)));
        wifi_dev->GetMac()->SetAttribute("BK_MaxAmpduSize",
                                         UintegerValue(maxMpdus * (pktSize + 50)));
        wifi_dev->GetMac()->SetAttribute("VO_MaxAmpduSize",
                                         UintegerValue(maxMpdus * (pktSize + 50)));
        wifi_dev->GetMac()->SetAttribute("VI_MaxAmpduSize",
                                         UintegerValue(maxMpdus * (pktSize + 50)));

        // count associations
        wifi_dev->GetMac()->TraceConnectWithoutContext("AssociatedSta",
                                                       MakeCallback(&AssociatedSta));
        // count Desassociations
        wifi_dev->GetMac()->TraceConnectWithoutContext("DeAssociatedSta",
                                                       MakeCallback(&DeAssociatedSta));
    }
    // Configure STA aggregation
    for (uint32_t i = 0; i < (apNodeCount * networkSize); ++i)
    {
        Ptr<NetDevice> dev = staNodes.Get(i)->GetDevice(0);

        Ptr<WifiNetDevice> wifi_dev = DynamicCast<WifiNetDevice>(dev);
        wifi_dev->GetVhtConfiguration()->SetSecondaryCcaSensitivityThresholds(edThresholds);
        Ptr<HeConfiguration> heConfiguration = wifi_dev->GetHeConfiguration();

        if (bssColor)
        {
            std::cout << "Bss color: " << (i % apNodeCount) + 1 << std::endl;
            heConfiguration->SetAttribute("BssColor", UintegerValue((i % apNodeCount) + 1));
        }
        wifi_dev->GetMac()->SetAttribute("BE_MaxAmpduSize",
                                         UintegerValue(maxMpdus * (pktSize + 50)));
        wifi_dev->GetMac()->SetAttribute("BK_MaxAmpduSize",
                                         UintegerValue(maxMpdus * (pktSize + 50)));
        wifi_dev->GetMac()->SetAttribute("VO_MaxAmpduSize",
                                         UintegerValue(maxMpdus * (pktSize + 50)));
        wifi_dev->GetMac()->SetAttribute("VI_MaxAmpduSize",
                                         UintegerValue(maxMpdus * (pktSize + 50)));
    }

    MobilityHelper mobility;
    Ptr<ListPositionAllocator> positionAlloc = CreateObject<ListPositionAllocator>();
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    randomX->SetAttribute("Stream", IntegerValue(seedNumber));
    randomX->SetAttribute("Max", DoubleValue(distanceAps));
    randomX->SetAttribute("Min", DoubleValue(0.0));

    randomY->SetAttribute("Stream", IntegerValue(seedNumber + 1));
    randomY->SetAttribute("Max", DoubleValue(distanceAps));
    randomY->SetAttribute("Min", DoubleValue(0.0));

    randomAngle->SetAttribute("Stream", IntegerValue(seedNumber + 2));
    randomAngle->SetAttribute("Max", DoubleValue(360));
    randomAngle->SetAttribute("Min", DoubleValue(0.0));

    // create a set of rooms in a building

    double xRoomCount = apNodeCount;
    double yRoomCount = 1;
    if (apNodeCount >= 3)
    {
        xRoomCount = 2;
        yRoomCount = 2;
    }

    double floorCount = 1;

    double buildingSizeX = distanceAps * xRoomCount; // m
    double buildingSizeY = distanceAps * yRoomCount; // m
    double buildingHeight = 3 * floorCount;          // m

    Ptr<Building> building;
    building = CreateObject<Building>();

    building->SetBoundaries(Box(0, buildingSizeX, 0, buildingSizeY, 0, buildingHeight));
    building->SetNRoomsX(xRoomCount);
    building->SetNRoomsY(yRoomCount);
    building->SetNFloors(floorCount); // Set postion for APs
    std::vector<Point> apPositions;
    for (uint32_t i = 0; i < apNodes.GetN(); i++)
    {
        if (ring)
        {
            double x = (distanceAps / 2.0);
            double y = (distanceAps / 2.0);
            if (i == 1)
            {
                x = (distanceAps / 2.0) + (distanceAps);
            }
            if (i == 2)
            {
                x = (distanceAps / 2.0);
                y = (distanceAps / 2.0) + (distanceAps);
            }
            else if (i == 3)
            {
                x = (distanceAps / 2.0) + (distanceAps);
                y = (distanceAps / 2.0) + (distanceAps);
            }
            Vector l1(x, y, 1.5);
            positionAlloc->Add(l1);
            Point apPos;
            apPos.x = x;
            apPos.y = y;
            apPositions.push_back(apPos);
            std::cout << "AP" << i << " " << x << "," << y << std::endl;
        }
        else
        {
            // Ap random position or same position
            // double x = randomX->GetValue();
            // double y = randomY->GetValue();

            // if (i == 1)
            // {
            //     x = x + (distanceAps);
            // }
            // if (i == 2)
            // {
            //     y = y + (distanceAps);
            // }
            // else if (i == 3)
            // {
            //     x = x + (distanceAps);
            //     y = y + (distanceAps);
            // }
            double x = (distanceAps / 2.0);
            double y = (distanceAps / 2.0);
            if (i == 1)
            {
                x = (distanceAps / 2.0) + (distanceAps);
            }
            if (i == 2)
            {
                x = (distanceAps / 2.0);
                y = (distanceAps / 2.0) + (distanceAps);
            }
            else if (i == 3)
            {
                x = (distanceAps / 2.0) + (distanceAps);
                y = (distanceAps / 2.0) + (distanceAps);
            }
            Vector l1(x, y, 1.5);
            positionAlloc->Add(l1);
            Point apPos;
            apPos.x = x;
            apPos.y = y;
            apPositions.push_back(apPos);
            std::cout << "AP" << i << " " << x << "," << y << std::endl;
        }
    }
    if (topology == "square")
    {
        // Set postion for STAs
        std::vector<Vector> ringPos;
        std::vector<Vector> ringPosInv;
        if (ring)
        {
            // Generate Ring positions and later move them accordingly to match inside the
            // correct apartment
            for (uint32_t i = 0; i < networkSize; i++)
            {
                double angle = (static_cast<double>(360) / (networkSize));
                double x = (distanceAps / 2.0) + (radius * cos(((i * angle * PI) / 180)));
                double y = (distanceAps / 2.0) + (radius * sin(((i * angle * PI) / 180)));
                Vector l1(x, y, 1.5);
                ringPos.push_back(l1);
            }
            // Generate Inverse Ring positions and later move them accordingly to match inside
            // the correct apartment
            for (uint32_t i = 0; i < networkSize; i++)
            {
                double angle = (static_cast<double>(360) / (networkSize));
                double x = (distanceAps / 2.0) - (radius * cos(((i * angle * PI) / 180)));
                double y = (distanceAps / 2.0) - (radius * sin(((i * angle * PI) / 180)));
                Vector l1(x, y, 1.5);
                ringPosInv.push_back(l1);
            }
            int invC = 0;
            for (auto it : ringPos)
            {
                for (int i = 0; i < apNodeCount; i++)
                {
                    double x = it.x;
                    double y = it.y;
                    if (i == 0)
                    {
                        x = ringPosInv[invC].x;
                    }
                    if (i == 1)
                    {
                        x = x + (distanceAps);
                        y = y;
                    }
                    if (i == 2)
                    {
                        x = ringPosInv[invC].x;
                        y = y + (distanceAps);
                    }
                    else if (i == 3)
                    {
                        x = x + (distanceAps);
                        y = y + (distanceAps);
                    }
                    Vector l1(x, y, 1.5);
                    positionAlloc->Add(l1);
                    std::cout << "STA" << i << " " << x << "," << y << std::endl;
                }
                invC++;
            }
        }
        else
        {
            for (uint32_t i = 0; i < staNodes.GetN(); i++)
            {
                double x = randomX->GetValue();
                double y = randomY->GetValue();
                double currentAp = bssNode[staNodes.Get(i)->GetId()];
                if (currentAp == 1)
                {
                    x = x + (distanceAps);
                    y = y;
                }
                if (currentAp == 2)
                {
                    x = x;
                    y = y + (distanceAps);
                }
                else if (currentAp == 3)
                {
                    x = x + (distanceAps);
                    y = y + (distanceAps);
                }
                Vector l1(x, y, 1.5);
                positionAlloc->Add(l1);
                std::cout << "STA" << i << " " << x << "," << y << std::endl;
            }
        }
    }
    else
    {
        for (uint32_t i = 0; i < staNodes.GetN(); i++)
        {
            double currentAp = bssNode[staNodes.Get(i)->GetId()];
            Point apPos = apPositions[currentAp];
            Point staPos = generateRandomPointInCircle(radius, apPos);
            Vector l1(staPos.x, staPos.y, 1.5);
            positionAlloc->Add(l1);
            std::cout << "STA" << i << " " << staPos.x << "," << staPos.y << std::endl;
        }
    }

    mobility.SetPositionAllocator(positionAlloc);
    mobility.Install(wifiNodes);
    BuildingsHelper::Install(wifiNodes);

    std::vector<double> distances;

    std::vector<WifiMode> modes;
    for (uint8_t mcs = 0; mcs < 12; mcs++)
    {
        modes.push_back(WifiMode("HeMcs" + std::to_string(mcs)));
    }

    if (phyMode == "auto")
    { // Configure STA AUTOMCS
        Ptr<TableBasedErrorRateModel> table = CreateObject<TableBasedErrorRateModel>();
        WifiTxVector txVector;
        for (uint32_t i = 0; i < (apNodeCount * networkSize); ++i)
        {
            // distanceManager->SetMcs(WifiMode("HeMcs0"));
            Ptr<WifiNetDevice> wifi_dev = staNodes.Get(i)->GetDevice(0)->GetObject<WifiNetDevice>();
            Ptr<DistanceBasedWifiManager> distanceManagerSta =
                wifi_dev->GetRemoteStationManager(0)->GetObject<DistanceBasedWifiManager>();

            // distanceManagerSta->SetMcs();
            // Ptr<WifiNetDevice> wifi_dev = DynamicCast<WifiNetDevice>(dev);
            Ptr<WifiNetDevice> wifi_dev_ap =
                apNodes.Get(i % apNodeCount)->GetDevice(0)->GetObject<WifiNetDevice>();
            Ptr<DistanceBasedWifiManager> distanceManagerAp =
                wifi_dev_ap->GetRemoteStationManager(0)->GetObject<DistanceBasedWifiManager>();

            // Ptr<WifiNetDevice> wifi_dev_ap = DynamicCast<WifiNetDevice>(apDev);
            // if (int(i) < apNodeCount)
            // {

            Ptr<Object> object1 = staNodes.Get(i);
            Ptr<MobilityModel> model1 = object1->GetObject<MobilityModel>();

            Ptr<Object> object2 = apNodes.Get(i % apNodeCount);
            Ptr<MobilityModel> model2 = object2->GetObject<MobilityModel>();
            double distance = model1->GetDistanceFrom(model2);
            distances.push_back(distance);
            /**
             * The formula is:
             * rx = 10 * log (Pr0(tx)) - n * 10 * log (d/d0)
             *
             * Pr0: rx power at reference distance d0 (W)
             * d0: reference distance: 1.0 (m)
             * d: distance (m)
             * tx: tx power (dB)
             * rx: dB
             *
             * Which, in our case is:
             *
             * rx = rx0(tx) - 10 * n * log (d/d0)
             */
            double pathLossDb = 10 * 3.5 * std::log10(distance / 1);
            double rxc = -50 - pathLossDb + txPower;
            double snr = rxc + 93.966;
            WifiMode bestMode = WifiMode("HeMcs0");
            std::cout << "RSSI: " << rxc << std::endl;
            std::cout << "SNR: " << rxc + 93.966 << std::endl;

            for (uint32_t b = 0; b < 12; b++)
            {
                txVector.SetMode(modes[b]);
                double ps = table->GetChunkSuccessRate(modes[b],
                                                       txVector,
                                                       std::pow(10.0, snr / 10.0),
                                                       pktSize);
                // if (ps < 0 || ps > 1)
                // {
                //     // error
                //     exit(1);
                // }
                if (1 - ps < 1e-6)
                {
                    bestMode = modes[b];
                }
            }
            std::cout << "STA " << staNodes.Get(i)->GetId() << " Best Mode " << bestMode << " AP "
                      << apNodes.Get(i % apNodeCount)->GetId() << std::endl;
            nodeTxVector[staNodes.Get(i)->GetId()] = txVector;

            nodeMcs[staNodes.Get(i)->GetId()] = int(bestMode.GetMcsValue());
            distanceManagerSta->SetMcs(bestMode);
            distanceManagerAp->SetMcs(bestMode);

            // wifi_dev->SetRemoteStationManager(distanceManager);
            // wifi_dev_ap->SetRemoteStationManager(distanceManager);
        }
    }

    if (appType == "constant")
    {
        PacketSocketHelper packetSocket;
        packetSocket.Install(wifiNodes);

        ApplicationContainer apps;
        Ptr<UniformRandomVariable> startTime = CreateObject<UniformRandomVariable>();

        startTime->SetAttribute("Stream", IntegerValue(0));
        startTime->SetAttribute("Min", DoubleValue(6));
        startTime->SetAttribute("Max", DoubleValue(8));

        double start = 0;
        for (int i = 0; i < apNodeCount; i++)
        {
            Ptr<WifiNetDevice> wifi_apDev = DynamicCast<WifiNetDevice>(apDevices.Get(i));
            Ptr<ApWifiMac> ap_mac = DynamicCast<ApWifiMac>(wifi_apDev->GetMac());
            Ptr<PacketSocketServer> server = CreateObject<PacketSocketServer>();
            server->TraceConnectWithoutContext("Rx", MakeCallback(&NotifyAppRx));

            for (uint32_t x = 0; x < staNodes.GetN(); x += apNodeCount)
            {
                Ptr<WifiNetDevice> wifi_staDev = DynamicCast<WifiNetDevice>(staDevices.Get(x + i));
                Ptr<StaWifiMac> sta_mac = DynamicCast<StaWifiMac>(wifi_staDev->GetMac());

                std::cout << "Sta: " << staNodes.Get(x + i)->GetId() << " AP: " << i << std::endl;
                PacketSocketAddress socketAddr;
                socketAddr.SetSingleDevice(staDevices.Get((x + i))->GetIfIndex());
                socketAddr.SetPhysicalAddress(apDevices.Get(i)->GetAddress());
                socketAddr.SetProtocol(1);

                Ptr<PacketSocketClient> client = CreateObject<PacketSocketClient>();
                client->SetRemote(socketAddr);

                client->TraceConnectWithoutContext("Tx", MakeCallback(&NotifyAppTx));

                staNodes.Get(x + i)->AddApplication(client);
                client->SetAttribute("PacketSize", UintegerValue(pktSize));
                client->SetAttribute("MaxPackets", UintegerValue(0));
                client->SetAttribute("Interval", TimeValue(Time(MicroSeconds(pktInterval))));
                start = startTime->GetValue();
                client->SetStartTime(Seconds(start));
                std::cout << "APP START: " << start << std::endl;

                server->SetLocal(socketAddr);
            }
            apNodes.Get(i)->AddApplication(server);
        }
    }
    else if (appType == "setup-done")
    {
        Ptr<UniformRandomVariable> startTime = CreateObject<UniformRandomVariable>();
        startTime->SetAttribute("Stream", IntegerValue(0));
        startTime->SetAttribute("Min", DoubleValue(6));
        startTime->SetAttribute("Max", DoubleValue(8));

        ApplicationContainer apps;

        InternetStackHelper stack;
        stack.Install(wifiNodes);

        Ipv4AddressHelper address;
        address.SetBase("10.1.1.0", "255.255.255.0");

        Ipv4InterfaceContainer staInterfaces = address.Assign(staDevices);
        Ipv4InterfaceContainer apInterfaces = address.Assign(apDevices);

        for (int i = 0; i < apNodeCount; i++)
        {
            for (uint32_t x = 0; x < staNodes.GetN(); x += apNodeCount)
            {
                std::string trafficType = configuration[staNodes.Get(x + i)->GetId()];
                size_t pos = trafficType.find(',');
                trafficType = trafficType.substr(0, pos);
                std::cout << "Sta: " << staNodes.Get(x + i)->GetId() << " Traffic " << trafficType
                          << std::endl;
                if (trafficType == "constant")
                {
                    Ptr<WifiNetDevice> wifi_apDev = DynamicCast<WifiNetDevice>(apDevices.Get(i));
                    Ptr<ApWifiMac> ap_mac = DynamicCast<ApWifiMac>(wifi_apDev->GetMac());
                    Ptr<PacketSocketServer> server = CreateObject<PacketSocketServer>();
                    server->TraceConnectWithoutContext("Rx", MakeCallback(&NotifyAppRx));
                    Ptr<WifiNetDevice> wifi_staDev =
                        DynamicCast<WifiNetDevice>(staDevices.Get(x + i));
                    Ptr<StaWifiMac> sta_mac = DynamicCast<StaWifiMac>(wifi_staDev->GetMac());

                    PacketSocketAddress socketAddr;
                    socketAddr.SetSingleDevice(staDevices.Get((x + i))->GetIfIndex());
                    socketAddr.SetPhysicalAddress(apDevices.Get(i)->GetAddress());
                    socketAddr.SetProtocol(1);

                    Ptr<PacketSocketClient> client = CreateObject<PacketSocketClient>();
                    client->SetRemote(socketAddr);

                    client->TraceConnectWithoutContext("Tx", MakeCallback(&NotifyAppTx));

                    staNodes.Get(x + i)->AddApplication(client);
                    client->SetAttribute("PacketSize", UintegerValue(pktSize));
                    client->SetAttribute("MaxPackets", UintegerValue(0));
                    client->SetAttribute("Interval", TimeValue(Time(MicroSeconds(pktInterval))));

                    client->SetStartTime(Seconds(startTime->GetValue()));

                    server->SetLocal(socketAddr);
                    if (x == 0)
                    {
                        apNodes.Get(i)->AddApplication(server);
                    }
                }
                else if (trafficType == "none")
                {
                    continue;
                }
            }
        }
    }

    Simulator::Schedule(Seconds(0), &StartStatistics);
    // populate m_staMacAddressToNodeId map
    for (auto it = staDevices.Begin(); it != staDevices.End(); it++)
    {
        m_staMacAddressToNodeId[Mac48Address::ConvertFrom((*it)->GetAddress())] =
            (*it)->GetNode()->GetId();
    }
    for (int i = 0; i < apNodeCount; ++i)
    {
        // Log packet receptions
        std::string configPath = "/NodeList/" + std::to_string(apNodes.Get(i)->GetId()) +
                                 "/DeviceList/*/$ns3::WifiNetDevice/Phys/*/$ns3::WifiPhy/"
                                 "MonitorSnifferRx";
        Config::Connect(configPath, MakeCallback(&TracePacketReception));

        //     // Log packet drops
        //     configPath = "/NodeList/" + std::to_string(apNodes.Get(i)->GetId()) +
        //                  "/DeviceList/*/$ns3::WifiNetDevice/Phys/*/$ns3::WifiPhy/"
        //                  "PhyRxDrop";
        //     Config::Connect(configPath, MakeCallback(&PhyDrop));

        //     // Log packet reception
        //     configPath = "/NodeList/" + std::to_string(apNodes.Get(i)->GetId()) +
        //                  "/DeviceList/*/$ns3::WifiNetDevice/Phys/*/$ns3::WifiPhy/"
        //                  "PhyRxEnd";
        //     Config::Connect(configPath, MakeCallback(&PhyEnd));
    }

    if (phyMode != "auto")
    {
        for (size_t i = 0; i < wifiNodes.GetN(); i++)
        {
            nodeMcs[wifiNodes.Get(i)->GetId()] = mcs;
        }
    }

    // Sniff Tx
    std::string configPath = "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phys/*/$ns3::WifiPhy/"
                             "MonitorSnifferTx";
    Config::Connect(configPath, MakeCallback(&TracePacketTransmission));

    // // Trace PHY Rx start events for RSSI
    Config::Connect("/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phy/$ns3::WifiPhy/PhyRxBegin",
                    MakeCallback(&PhyRxTrace));

    // Trace CW evolution

    Config::Connect(
        "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Mac/$ns3::WifiMac/BE_Txop/CwTrace",
        MakeCallback(&CwTrace));
    // Trace backoff evolution

    Config::Connect(
        "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Mac/$ns3::WifiMac/BE_Txop/BackoffTrace",
        MakeCallback(&BackoffTrace));

    // Trace PHY Tx begin events
    Config::Connect("/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phy/$ns3::WifiPhy/PhyTxBegin",
                    MakeCallback(&NotifyPhyTxBegin));

    // Trace PHY Tx end events
    Config::Connect("/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phy/$ns3::WifiPhy/PhyTxEnd",
                    MakeCallback(&PhyTxDoneTrace));

    // Trace PHY Tx drop events
    Config::Connect("/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phy/$ns3::WifiPhy/PhyTxDrop",
                    MakeCallback(&PhyTxDropTrace));

    // // Trace Spectrum Rx events
    Config::Connect(
        "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phy/$ns3::SpectrumWifiPhy/SignalArrival",
        MakeCallback(&SpectrumRxTrace));

    // Log packet drops
    configPath = "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phys/*/$ns3::WifiPhy/"
                 "PhyRxDrop";
    Config::Connect(configPath, MakeCallback(&PhyDrop));

    // Log packet reception
    configPath = "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phys/*/$ns3::WifiPhy/"
                 "PhyRxEnd";
    Config::Connect(configPath, MakeCallback(&PhyEnd));

    Simulator::Schedule(Seconds(1.5), &CheckAssociation);
    Simulator::Schedule(Seconds(10), &RestartCalc);
    Simulator::Schedule(Seconds(10), &TrackTime);
    Simulator::Stop(Seconds((10) + duration));
    Simulator::Run();

    std::ostream& os = std::cout;

    // for (auto it : nodeBackoff)
    // {
    //     double backoff = 0;
    //     int count = 0;
    //     for (auto value : it.second)
    //     {
    //         backoff += value;
    //         count++;
    //     }
    //     os << "Node" << it.first << "AVG Backoff: " << backoff / count << std::endl;
    // }

    // for (auto it : nodeCw)
    // {
    //     double cwT = 0;
    //     int count = 0;
    //     for (auto value : it.second)
    //     {
    //         cwT += value;
    //         count++;
    //     }
    //     os << "Node" << it.first << "AVG ContentionWindow: " << cwT / count << std::endl;
    // }

    double throughput = 0;
    double rPackets = 0;

    for (auto it = timeFirstReceived.begin(); it != timeFirstReceived.end(); it++)
    {
        Time first = it->second;
        Time last = timeLastReceived.find(it->first)->second;
        Time dataTransferDuration = last - first;
        if (dataTransferDuration.GetSeconds() <= 0)
        {
            os << "Link " << MacAddressToNodeId(it->first) << " Throughput: 0" << std::endl;
            continue;
        }
        double node_thru = (bytesReceived.find(it->first)->second * 8) /
                           static_cast<double>(dataTransferDuration.GetMicroSeconds());
        rPackets += packetsReceived.find(it->first)->second;

        throughput += node_thru;

        os << "Node " << MacAddressToNodeId(it->first) << " Aggregated Throughput: " << node_thru
           << std::endl;
    }
    std::cout << "\n" << std::endl;
    std::vector<Time> overlapDelta;
    std::vector<double> packetDuration;
    if (calculateStats)
    {
        createPacketPairs();
        overlappingPackets other;
        int interBssCollissionsFails = 0;
        int intraBssCollissionsFails = 0;
        for (auto packet : packetOverlapList)
        {
            // Skip two entries that share everything except the interferer packet and
            // interferer node. It is possible that the ifPacket are different but it is the
            // same entry
            if ((packet.nodeID == other.nodeID) && (packet.rxNodeID == other.rxNodeID) &&
                (packet.packet == other.packet) && (packet.reason == other.reason) &&
                (packet.phyDropTime == other.phyDropTime))
            {
                continue;
            }
            other = packet;
            int bss1 = bssNode[packet.nodeID];
            int bss2 = bssNode[packet.ifNodeID];
            if (bss1 != bss2)
            {
                interBssCollissionsFails++;
            }
            else
            {
                intraBssCollissionsFails++;
            }
            typeOverlapCount[packet.reason] += 1;
            totalDropsByOverlap++;

            overlapDelta.push_back(packet.startTime - packet.ifStartTime);
            packetDuration.push_back(packet.endTime.GetSeconds() - packet.startTime.GetSeconds());
            // std::cout << "Packet duration "
            //           << packet.endTime.GetSeconds() - packet.startTime.GetSeconds() <<
            //           std::endl;
            // std::cout << "Packet start: " << packet.startTime << "Packet interfere"
            //           << packet.ifStartTime << std::endl;
            // std::cout << "Node " << packet.nodeID << " Tx to Node " << packet.rxNodeID
            //           << " the packet " << packet.packet << " and it overlapped " <<
            //           packet.sync
            //           << " with packet " << packet.ifPacket << " from Node " <<
            //           packet.ifNodeID
            //           << "\nCausing the first packet to drop due to " << packet.reason
            //           << " at T= " << packet.phyDropTime.GetSeconds() << "\n"
            //           << std::endl;
        }
        int sucessfullSimulTx = 0;
        int interBssCollissionsSuccess = 0;
        int intraBssCollissionsSuccess = 0;
        overlappingPackets other2;
        for (auto packet : packetOverlapSuccessList)
        {
            if ((packet.packet == other2.packet) && (packet.nodeID == other2.nodeID) &&
                (packet.startTime == other2.startTime))
            {
                continue;
            }
            other2 = packet;
            int bss1 = bssNode[packet.nodeID];
            int bss2 = bssNode[packet.ifNodeID];
            // std::cout << "Tx Node BSS" << bss1 << " IF Node BSS" << bss2 << std::endl;
            if (bss1 != bss2)
            {
                interBssCollissionsSuccess++;
            }
            else
            {
                intraBssCollissionsSuccess++;
            }
            overlapDelta.push_back(packet.startTime - packet.ifStartTime);
            // std::cout << "Node " << other.nodeID << " Tx the packet " << other.packet
            //           << " and it overlapped " << other.sync << " with packet " <<
            //           other.ifPacket
            //           << " from Node " << other.ifNodeID
            //           << "\n but the first packet did not get dropped "
            //           << ".It was succesfully received at T= " <<
            //           other.phyDropTime.GetSeconds()
            //           << "\n"
            //           << std::endl;
            sucessfullSimulTx++;
        }

        int totalDrops = 0;
        for (auto fails : typeFailCount)
        {
            std::cout << "Failure Reason " << fails.first << " count " << fails.second << std::endl;
            totalDrops += fails.second;
        }
        // double maxDelta = 0;
        // double minDelta = 999999999999;
        // double avgDelta = 0;

        // for (auto deltaTime : overlapDelta)
        // {
        //     double delta = std::abs(deltaTime.GetSeconds());
        //     if (delta > maxDelta)
        //     {
        //         maxDelta = delta;
        //     }
        //     if (delta < minDelta)
        //     {
        //         minDelta = delta;
        //     }
        //     avgDelta += delta;
        // }
        // avgDelta = avgDelta / overlapDelta.size();

        // // Find the minimum value
        // double minDur = *std::min_element(packetDuration.begin(), packetDuration.end());

        // // Find the maximum value
        // double maxDur = *std::max_element(packetDuration.begin(), packetDuration.end());

        // // Calculate the average value
        // double sum = std::accumulate(packetDuration.begin(), packetDuration.end(), 0.0);
        // double avgDur = sum / packetDuration.size();

        // std::cout << "\nDelta Max " << maxDelta << " Min " << minDelta << " Average " <<
        // avgDelta
        //           << std::endl;

        // std::cout << "\nOverlap Packet Duration Max " << maxDur << " Min " << minDur << "
        // Average
        // "
        //           << avgDur << std::endl;

        double percetangePayload = 0;
        double percetangePreamble = 0;
        int countPayload = 0;
        int countPreamble = 0;
        for (auto fails : typeOverlapCount)
        {
            std::cout << "\nOverlap Reason " << fails.first << " "
                      << (fails.second * 100.0) / (totalDropsByOverlap + sucessfullSimulTx) << "%"
                      << " Count " << fails.second << std::endl;

            if (fails.first == WifiPhyRxfailureReason(RXING))
            {
                percetangePayload =
                    (fails.second * 100.0) / (totalDropsByOverlap + sucessfullSimulTx);
                countPayload = fails.second;
            }
            if (fails.first == WifiPhyRxfailureReason(PREAMBLE_DETECT_FAILURE) ||
                fails.first == WifiPhyRxfailureReason(BUSY_DECODING_PREAMBLE) ||
                fails.first == WifiPhyRxfailureReason(SIG_A_FAILURE) ||
                fails.first == WifiPhyRxfailureReason(SIG_B_FAILURE) ||
                fails.first == WifiPhyRxfailureReason(L_SIG_FAILURE))
            {
                percetangePreamble +=
                    (fails.second * 100.0) / (totalDropsByOverlap + sucessfullSimulTx);
                countPreamble += fails.second;
            }
        }
        std::cout << "Total Tx: " << totalTx << std::endl;
        std::cout << "Total Simultaneus Tx: " << totalDropsByOverlap + sucessfullSimulTx << " "
                  << ((totalDropsByOverlap + sucessfullSimulTx) * 100) / totalTx << "%"
                  << std::endl;
        std::cout << "Total Succesful Simultaneus Tx: " << sucessfullSimulTx << std::endl;
        std::cout << "Total Failed Simultaneus Tx: " << totalDropsByOverlap << " "
                  << (totalDropsByOverlap * 100.0) / (totalDropsByOverlap + sucessfullSimulTx)
                  << "%" << std::endl;

        std::cout << "Succesfull \nIntraBss Collisions: " << intraBssCollissionsSuccess << " "
                  << (intraBssCollissionsSuccess * 100.0) /
                         (totalDropsByOverlap + sucessfullSimulTx)
                  << "%"
                  << "\nInterBss Collisions: " << interBssCollissionsSuccess << " "
                  << (interBssCollissionsSuccess * 100.0) /
                         (totalDropsByOverlap + sucessfullSimulTx)
                  << "%" << std::endl;
        std::cout << "Failures \nIntraBss Collisions: " << intraBssCollissionsFails
                  << "\nInterBss Collisions: " << interBssCollissionsFails << std::endl;

        // Specify the file name you want to check
        std::string filename = "collision-stats.csv";
        // Create an ifstream object to check if the file exists
        std::ifstream file_check(filename);
        std::ofstream outFile;
        outFile.open("collision-stats.csv", std::ofstream::app);

        int simultTx = totalDropsByOverlap + sucessfullSimulTx;
        int singleTx = totalTx - simultTx;
        int singleFailureTx = totalDrops - totalDropsByOverlap;
        int singleSuccessTx = singleTx - singleFailureTx;
        int intraSimultTx = intraBssCollissionsFails + intraBssCollissionsSuccess;
        int interSimultTx = interBssCollissionsFails + interBssCollissionsSuccess;
        double maxDistance = 0;
        double maxDistance2 = 0;

        double max_loss =
            -(ccaSensitivity -
              txPower); // TODO: fix to specific tx power
                        // Calculate the maximum distance (d_max) when rx equals CCA sensitivity
        // Path loss parameters
        const double n = 3.5;    // Path loss exponent
        const double d0 = 1.0;   // Reference distance (m)
        const double Pr0 = 50.0; // Reference power (dB)
        double W = 0;

        // if (file_check.good())
        // {
        //     outFile << ccaSensitivity << std::setprecision(2) << std::fixed << "," <<
        //     maxDistance
        //             << "," << maxDistance2 << "," << totalTx << "," << singleTx << " "
        //             << (singleTx * 100) / totalTx << "%"
        //             << "," << singleSuccessTx << " " << (singleSuccessTx * 100.0) /
        //             (singleTx)
        //             << "%"
        //             << "," << simultTx << " " << (simultTx * 100.0) / (totalTx) << "%"
        //             << "," << intraSimultTx << " " << (intraSimultTx * 100.0) / (simultTx) <<
        //             "%"
        //             << "," << intraBssCollissionsSuccess << " "
        //             << (intraBssCollissionsSuccess * 100.0) / (intraSimultTx) << "%"
        //             << "," << interSimultTx << " " << (interSimultTx * 100.0) / (simultTx) <<
        //             "%"
        //             << "," << interBssCollissionsSuccess << " "
        //             << (interBssCollissionsSuccess * 100.0) / (interSimultTx) << "%"
        //             << "," << countPreamble << " " << percetangePreamble << "%"
        //             << "," << countPayload << " " << percetangePayload << "%"
        //             << "," << throughput << std::endl;
        // }
        // else
        // {
        //     outFile << "CCA (dBm),Intra CCA Range (m),Inter CCA Range (m),Total Tx,Total
        //     Single Tx "
        //                "('%' over Total Tx),Total "
        //                "Single "
        //                "Tx Success ('%' over Total Single Tx),Total Simultaneos Tx ('%' over
        //                Total " "Tx),Intra-BSS Simultaneos Tx ('%' over Total Simult
        //                Tx),Intra-BSS Success " "Tx ('%' over " "Total " "Intra-BSS
        //                Tx),Inter-BSS Simultaneos Tx
        //                ('%' over Total Simult " "Tx),Inter-BSS Success Tx "
        //                "('%' "
        //                "over Total Inter-BSS Tx),Data Collision During He Preamble('%' over
        //                Total " "Simult " "Tx),Data Collision During Payload('%' over Total
        //                Simult Tx),Aggregated " "Throughput (Mbps)"
        //             << std::endl;
        //     outFile << ccaSensitivity << std::setprecision(2) << std::fixed << "," <<
        //     maxDistance
        //             << "," << maxDistance2 << "," << totalTx << "," << singleTx << " "
        //             << (singleTx * 100) / totalTx << "%"
        //             << "," << singleSuccessTx << " " << (singleSuccessTx * 100.0) /
        //             (singleTx)
        //             << "%"
        //             << "," << simultTx << " " << (simultTx * 100.0) / (totalTx) << "%"
        //             << "," << intraSimultTx << " " << (intraSimultTx * 100.0) / (simultTx) <<
        //             "%"
        //             << "," << intraBssCollissionsSuccess << " "
        //             << (intraBssCollissionsSuccess * 100.0) / (intraSimultTx) << "%"
        //             << "," << interSimultTx << " " << (interSimultTx * 100.0) / (simultTx) <<
        //             "%"
        //             << "," << interBssCollissionsSuccess << " "
        //             << (interBssCollissionsSuccess * 100.0) / (interSimultTx) << "%"
        //             << "," << countPreamble << " " << percetangePreamble << "%"
        //             << "," << countPayload << " " << percetangePayload << "%"
        //             << "," << throughput << std::endl;
        // }

        if (propagationModel == "tgax")
        {
            // maxDistance =
            //     (max_loss - 40.05 - 20 * std::log10(5e9 / 2.4e9)) / (5 - 4 * std::log10(5));

            maxDistance =
                5 *
                pow(10, (max_loss - 40.05 - 20 * log10(5e9 / 2.4e9) - 20 * log10(5) - 5 * W) / 35);
            maxDistance2 =
                5 *
                pow(10, (max_loss - 40.05 - 20 * log10(5e9 / 2.4e9) - 20 * log10(5) - 5 * 1) / 35);
            std::cout << "\nMax intra distance " << maxDistance << std::endl;
            std::cout << "\nMax inter distance " << maxDistance2 << std::endl;
        }
        else
        {
            double targetPrx = (ccaSensitivity - txPower);
            double logTerm = (targetPrx + Pr0) / (n * 10.0);
            maxDistance = d0 * std::pow(10, -logTerm);
        }

        if (!obssPd)
        {
            if (file_check.good())
            {
                outFile << ccaSensitivity << std::setprecision(2) << std::fixed << ","
                        << maxDistance << "," << totalTx << "," << singleTx << " "
                        << (singleTx * 100) / totalTx << "%"
                        << "," << singleSuccessTx << " " << (singleSuccessTx * 100.0) / (singleTx)
                        << "%"
                        << "," << simultTx << " " << (simultTx * 100.0) / (totalTx) << "%"
                        << "," << intraSimultTx << " " << (intraSimultTx * 100.0) / (simultTx)
                        << "%"
                        << "," << intraBssCollissionsSuccess << " "
                        << (intraBssCollissionsSuccess * 100.0) / (intraSimultTx) << "%"
                        << "," << interSimultTx << " " << (interSimultTx * 100.0) / (simultTx)
                        << "%"
                        << "," << interBssCollissionsSuccess << " "
                        << (interBssCollissionsSuccess * 100.0) / (interSimultTx) << "%"
                        << "," << countPreamble << " " << percetangePreamble << "%"
                        << "," << countPayload << " " << percetangePayload << "%"
                        << "," << throughput << std::endl;
            }
            else
            {
                outFile << "CCA-PD (dBm),Intra CCA Range (m),Total Tx,Total Single Tx "
                           "('%' over Total Tx),Total "
                           "Single "
                           "Tx Success ('%' over Total Single Tx),Total Simultaneos Tx ('%' over "
                           "Total "
                           "Tx),Intra-BSS Simultaneos Tx ('%' over Total Simult Tx),Intra-BSS "
                           "Success "
                           "Tx ('%' over "
                           "Total "
                           "Intra-BSS Tx),Inter-BSS Simultaneos Tx ('%' over Total Simult "
                           "Tx),Inter-BSS Success Tx "
                           "('%' "
                           "over Total Inter-BSS Tx),Data Collision During He Preamble('%' over "
                           "Total "
                           "Simult "
                           "Tx),Data Collision During Payload('%' over Total Simult Tx),Aggregated "
                           "Throughput (Mbps)"
                        << std::endl;
                outFile << ccaSensitivity << std::setprecision(2) << std::fixed << ","
                        << maxDistance << "," << totalTx << "," << singleTx << " "
                        << (singleTx * 100) / totalTx << "%"
                        << "," << singleSuccessTx << " " << (singleSuccessTx * 100.0) / (singleTx)
                        << "%"
                        << "," << simultTx << " " << (simultTx * 100.0) / (totalTx) << "%"
                        << "," << intraSimultTx << " " << (intraSimultTx * 100.0) / (simultTx)
                        << "%"
                        << "," << intraBssCollissionsSuccess << " "
                        << (intraBssCollissionsSuccess * 100.0) / (intraSimultTx) << "%"
                        << "," << interSimultTx << " " << (interSimultTx * 100.0) / (simultTx)
                        << "%"
                        << "," << interBssCollissionsSuccess << " "
                        << (interBssCollissionsSuccess * 100.0) / (interSimultTx) << "%"
                        << "," << countPreamble << " " << percetangePreamble << "%"
                        << "," << countPayload << " " << percetangePayload << "%"
                        << "," << throughput << std::endl;
            }
        }
        else
        {
            if (file_check.good())
            {
                outFile << ccaSensitivity << std::setprecision(2) << std::fixed << ","
                        << maxDistance << "," << totalTx << "," << singleTx << " "
                        << (singleTx * 100) / totalTx << "%"
                        << "," << singleSuccessTx << " " << (singleSuccessTx * 100.0) / (singleTx)
                        << "%"
                        << "," << simultTx << " " << (simultTx * 100.0) / (totalTx) << "%"
                        << "," << intraSimultTx << " " << (intraSimultTx * 100.0) / (simultTx)
                        << "%"
                        << "," << intraBssCollissionsSuccess << " "
                        << (intraBssCollissionsSuccess * 100.0) / (intraSimultTx) << "%"
                        << "," << interSimultTx << " " << (interSimultTx * 100.0) / (simultTx)
                        << "%"
                        << "," << interBssCollissionsSuccess << " "
                        << (interBssCollissionsSuccess * 100.0) / (interSimultTx) << "%"
                        << "," << countPreamble << " " << percetangePreamble << "%"
                        << "," << countPayload << " " << percetangePayload << "%"
                        << "," << throughput << std::endl;
            }
            else
            {
                outFile << "OBSS-PD (dBm),OBSS-PD Range (m),Total Tx,Total Single Tx "
                           "('%' over Total Tx),Total "
                           "Single "
                           "Tx Success ('%' over Total Single Tx),Total Simultaneos Tx ('%' over "
                           "Total "
                           "Tx),Intra-BSS Simultaneos Tx ('%' over Total Simult Tx),Intra-BSS "
                           "Success "
                           "Tx ('%' over "
                           "Total "
                           "Intra-BSS Tx),Inter-BSS Simultaneos Tx ('%' over Total Simult "
                           "Tx),Inter-BSS Success Tx "
                           "('%' "
                           "over Total Inter-BSS Tx),Data Collision During He Preamble('%' over "
                           "Total "
                           "Simult "
                           "Tx),Data Collision During Payload('%' over Total Simult Tx),Aggregated "
                           "Throughput (Mbps)"
                        << std::endl;
                outFile << ccaSensitivity << std::setprecision(2) << std::fixed << ","
                        << maxDistance << "," << totalTx << "," << singleTx << " "
                        << (singleTx * 100) / totalTx << "%"
                        << "," << singleSuccessTx << " " << (singleSuccessTx * 100.0) / (singleTx)
                        << "%"
                        << "," << simultTx << " " << (simultTx * 100.0) / (totalTx) << "%"
                        << "," << intraSimultTx << " " << (intraSimultTx * 100.0) / (simultTx)
                        << "%"
                        << "," << intraBssCollissionsSuccess << " "
                        << (intraBssCollissionsSuccess * 100.0) / (intraSimultTx) << "%"
                        << "," << interSimultTx << " " << (interSimultTx * 100.0) / (simultTx)
                        << "%"
                        << "," << interBssCollissionsSuccess << " "
                        << (interBssCollissionsSuccess * 100.0) / (interSimultTx) << "%"
                        << "," << countPreamble << " " << percetangePreamble << "%"
                        << "," << countPayload << " " << percetangePayload << "%"
                        << "," << throughput << std::endl;
            }
        }

        // Close the ifstream object
        file_check.close();
    }
    std::cout << "\n" << std::endl;

    os << "MCS value"
       << "\t\t"
       << "GI"
       << "\t\t\t"
       << "Throughput" << '\n';
    if (phyMode != "auto")
    {
        os << mcs << "\t\t\t" << gi << " ns\t\t\t" << throughput << " Mbit/s" << std::endl;
    }
    else
    {
        os << "auto\t\t\t" << gi << " ns\t\t\t" << throughput << " Mbit/s" << std::endl;
    }

    for (auto it : edcaHolSample)
    {
        uint32_t srcNodeId = it.first;
        double sum1 = 0;
        double sum2 = 0;
        double sum3 = 0;
        double sum4 = 0;

        for (double i = 0; i < it.second.size(); i += 4)
        {
            sum1 += it.second[i];
            sum2 += it.second[i + 1];
            sum3 += it.second[i + 2];
            sum4 += it.second[i + 3];
        }

        os << "NodeID: " << srcNodeId << " \n Average HoLd: " << sum1 / (it.second.size() / 4)
           << "ms"
           << " \n Average Queuing Delay: " << sum2 / (it.second.size() / 4) << "ms"
           << " \n Average Access Delay: " << sum3 / (it.second.size() / 4) << "ms"
           << " \n Average Tx Delay: " << sum4 / (it.second.size() / 4) << "ms" << std::endl;
    }
    os << "\n";
    std::cout << "Total Data Transmissions: " << totalTx << std::endl;
    std::cout << "Total Data Drops (Tracesource): " << drops << std::endl;
    std::cout << "Total Data Drops counted as overlap: " << totalDropsByOverlap << std::endl;
    // std::cout << "ReceivedPackets: " << rPackets << std::endl;
    std::cout << "Received Data Frames: " << appTxrec << std::endl;
    std::cout << "Data Drops + Received DataFrames: " << appTxrec + drops << std::endl;

    std::cout << "Aggregated Throughput: " << throughput << std::endl;

    os << "\n";

    // for (auto node : nodeWidthTxTime)
    // {
    //     std::cout << "\nNode:" << node.first << std::endl;
    //     for (auto it : node.second)
    //     {
    //         int wideChanCount = 0;
    //         std::cout << "Transmitted packets using a Channel width of: " << it.first <<
    //         std::endl; for (auto times : it.second)
    //         {
    //             // std::cout << "at T: " << times.GetSeconds() << std::endl;
    //             wideChanCount++;
    //         }
    //         std::cout << "Times used this channel width: " << wideChanCount << std::endl;
    //     }
    // }

    // for (auto node : nodeWidthRxTime)
    // {
    //     std::cout << "\nNode:" << node.first << std::endl;
    //     for (auto it : node.second)
    //     {
    //         int wideChanCount = 0;
    //         std::cout << "Received packets using a Channel width of: " << it.first <<
    //         std::endl; for (auto times : it.second)
    //         {
    //             // std::cout << "at T: " << times.GetSeconds() << std::endl;
    //             wideChanCount++;
    //         }
    //         std::cout << "Times used this channel width: " << wideChanCount << std::endl;
    //     }
    // }
    std::ofstream outFile2;
    std::map<double, int> uniqueRssi;
    outFile2.open("cdf-rssi.csv", std::ofstream::out | std::ofstream::trunc);
    bool first = true;
    for (auto node : nodeRssi)
    {
        for (auto rssi : node.second)
        {
            auto iter = uniqueRssi.find(rssi);
            if (iter == uniqueRssi.end())
            {
                uniqueRssi.insert(std::make_pair(rssi, node.first));
            }
            if (first)
            {
                first = false;
                outFile2 << rssi;
            }
            else
            {
                outFile2 << "," << rssi;
            }
        }
    }
    // for (auto iter : uniqueRssi)
    // {
    //     // This doesn't really show the node the rssi belongs to but only shows all unique
    //     // RSSI
    //     //         values in the scenario
    //     std::cout << "Rssi: " << iter.first << " Node: " << iter.second << std::endl;
    // }
    outFile2.close();
    for (uint32_t i = 0; i < wifiNodes.GetN(); ++i)
    {
        Ptr<Object> object1 = wifiNodes.Get(i);
        Ptr<MobilityModel> model1 = object1->GetObject<MobilityModel>();
        for (uint32_t y = 0; y < (apNodeCount * networkSize); ++y)
        {
            Ptr<Object> object2 = wifiNodes.Get(y);
            Ptr<MobilityModel> model2 = object2->GetObject<MobilityModel>();
            double distance = model1->GetDistanceFrom(model2);
            if (distance == 0)
            {
                continue;
            }
            distances.push_back(distance);
        }
    }
    outFile2.open("cdf-distance.csv", std::ofstream::out | std::ofstream::trunc);
    std::cout << "Distances size: " << distances.size() << std::endl;
    int cCount = 0;
    for (auto dis : distances)
    {
        if (topology == "circle" && (dis > (radius + distanceAps + radius)))
        {
            NS_ABORT_MSG("There was a distance greater than radius^2 + distance between aps");
        }
        // std::cout << dis << std::endl;
        if (cCount == distances.size() - 1)
        {
            outFile2 << dis;
            break;
        }
        outFile2 << dis << ",";
        cCount++;
    }
    outFile2.close();

    std::ifstream file_check("cca-mcs-throughput.csv");
    std::ofstream outFile;
    outFile.open("cca-mcs-throughput.csv", std::ofstream::app);
    if (file_check.good())
    {
        outFile << ccaSensitivity << "," << phyMode << "," << throughput << std::endl;
    }
    else
    {
        outFile << "cca,mcs,throughput" << std::endl;
        outFile << ccaSensitivity << "," << phyMode << "," << throughput << std::endl;
    }

    if (deassociatedStas > 0)
    {
        NS_ABORT_MSG("There was a station dessasociated");
    }
    PrintPythonPlotCSV("box.csv");

    // Doesn't work
    //  for (int i = 0; i < 2; i++)
    //  {
    //      double distance = 72.25;

    //     if (distance == 0)
    //     {
    //         continue;
    //     }

    //     double pathlossDb = 0;
    //     double breakpointDistance = 5; // meters
    //     double fc = 2.4e9;             // carrier frequency, Hz
    //     uint16_t floors = 0;
    //     uint16_t walls = 1;

    //     pathlossDb = 40.05 + 20 * std::log10(5e9 / fc) +
    //                  20 * std::log10(std::min(distance, breakpointDistance));
    //     if (distance > breakpointDistance)
    //     {
    //         pathlossDb += 35 * std::log10(distance / 5);
    //     }
    //     if (floors)
    //     {
    //         pathlossDb +=
    //             18.3 * std::pow((distance / floors),
    //                             ((distance / floors) + 2.0) / ((distance / floors) + 1.0) -
    //                             0.46);
    //     }
    //     if (walls)
    //     {
    //         pathlossDb += 5.0 * (walls); // Changed (distance/walls) to only (walls) because
    //         the
    //                                      // pathloss would isolate the rooms
    //     }

    //     // std::cout << "Distance " << distance << " Pathloss " << pathlossDb << " Floor " <<
    //     // floors
    //     //           << " walls " << walls << std::endl;
    //     std::ofstream outFile;
    //     outFile.open("tgax.csv", std::ofstream::app);
    //     outFile << distance << "," << pathlossDb << std::endl;
    //     outFile.close();
    // }

    // for (int i = 0; i < 101; i++)
    // {
    //     double distance = i;
    //     std::ofstream outFile;
    //     outFile.open("log.csv", std::ofstream::app);
    //     if (distance <= 1)
    //     {
    //         continue;
    //     }
    //     /**
    //      * The formula is:
    //      * rx = 10 * log (Pr0(tx)) - n * 10 * log (d/d0)
    //      *
    //      * Pr0: rx power at reference distance d0 (W)
    //      * d0: reference distance: 1.0 (m)
    //      * d: distance (m)
    //      * tx: tx power (dB)
    //      * rx: dB
    //      *
    //      * Which, in our case is:
    //      *
    //      * rx = rx0(tx) - 10 * n * log (d/d0)
    //      */
    //     double pathLossDb = 10 * 3.5 * std::log10(distance / 1);
    //     double rxc = -50 - pathLossDb;

    //     outFile << distance << "," << rxc << std::endl;
    //     outFile.close();
    // }

    // for (int i = 0; i < 101; i++)
    // {
    //     double distance = i;
    //     double loss = 0;
    //     double d_BP = 10;  // this is enterprise scenario
    //     double fc = 2.4e9; // It is given in GHz in the documents above
    //     double walls = 0;
    //     loss = 40.05 + 20 * std::log10(5e9 / fc) + 20 * std::log10(std::min(distance, d_BP))
    //     +
    //            7.0 * (walls);
    //     if (distance > d_BP)
    //     {
    //         loss += 35 * std::log10(distance / d_BP);
    //     }

    //     std::ofstream outFile;
    //     outFile.open("tgax-enterprise1.csv", std::ofstream::app);
    //     outFile << distance << "," << loss << std::endl;
    //     outFile.close();
    // }

    // for (int i = 62; i < 95; i++)
    // {
    //     double targetPrx = (-(i)-20);
    //     double logTerm = (targetPrx + 50) / (3.5 * 10.0);
    //     double maxDistance = 1 * std::pow(10, -logTerm);
    //     std::cout << -i << "," << maxDistance << std::endl;
    // }
    double avgTxPower = 0;
    int countTx = 0;
    for (double power : usedTxPower)
    {
        avgTxPower += power;
        countTx += 1;
    }

    avgTxPower = avgTxPower / countTx;
    std::cout << "Average TxPower: " << avgTxPower << std::endl;
    // std::cout << "Total Tx Finished " << totalTxFinished << std::endl;
    // std::ofstream outFile3;
    // outFile3.open("txPower-cca.csv", std::ofstream::app);
    // outFile3 << ccaSensitivity << "," << avgTxPower << std::endl;
    // outFile3.close();

    // int interBssOverlaps = 0;
    // int intraBssOverlaps = 0;
    // int overlaps = 0;
    // int singleRxs = 0;
    // int totalDrops = 0;
    // int totalSuccess = 0;
    // int maxOverlappingTxs = 0;      // Most amount of transmissions that overlapped in time
    // std::set<uint64_t> uniqueTxIds; // A set to store unique txId values
    // bool overlapData = false;
    // bool overlapManagement = false;

    // for (auto it : allPackets)
    // {
    //     // std::cout << "Node: " << it.first << std::endl;
    //     for (auto iter : it.second)
    //     {
    //         overlapData = false;
    //         overlapManagement = false;
    //         // if (iter.second.startTime.GetSeconds() >= 10 && iter.second.hdr.IsData())
    //         // {
    //         uniqueTxIds.insert(iter.second.txId);
    //         int bss1 = bssNode[it.first];
    //         std::cout << "\nReceived Tranmission: " << iter.second.rxId
    //                   << " Sender: " << iter.second.senderNodeID
    //                   << " Intended Receiver:" << iter.second.receiverNodeID
    //                   << " Actual Recepient:" << iter.second.rxNodeID
    //                   << " startTime:" << iter.second.startTime.GetSeconds()
    //                   << " endTime:" << iter.second.endTime.GetSeconds()
    //                   << " txPower:" << iter.second.txPower << " rssi:" << iter.second.rssi
    //                   << std::endl;

    //         // Check if there is overlap
    //         if (iter.second.ifPackets.size() > 0)
    //         {
    //             std::cout << "Overlapped with received transmissions:" << std::endl;
    //             overlaps++;
    //             int max = 0;
    //             for (auto iterB : iter.second.ifPackets)
    //             {
    //                 std::cout << iterB.rxId << std::endl;
    //                 int bss2 = bssNode[iterB.senderNodeID];
    //                 if (iterB.hdr.IsData())
    //                 {
    //                     overlapData = true;
    //                 }
    //                 else
    //                 {
    //                     overlapManagement = true;
    //                 }
    //                 if (bss1 != bss2)
    //                 {
    //                     interBssOverlaps++;
    //                 }
    //                 else
    //                 {
    //                     intraBssOverlaps++;
    //                 }
    //                 max++;
    //             }
    //             if (max > maxOverlappingTxs)
    //             {
    //                 maxOverlappingTxs = max;
    //             }
    //         }
    //         else
    //         {
    //             singleRxs++;
    //         }
    //         if (iter.second.phyDropTime.GetSeconds() != 0)
    //         {
    //             if (iter.second.hdr.IsData())
    //             {
    //                 if (overlapManagement && !overlapData)
    //                 {
    //                     std::cout << "Data Frame Collided with Ack/Beacon" << std::endl;
    //                 }
    //                 else if (overlapData && !overlapManagement)
    //                 {
    //                     std::cout << "Data Frame overlapped with a data frame" << std::endl;
    //                 }
    //                 else if (overlapData && !overlapManagement)
    //                 {
    //                     std::cout << "Data Frame overlapped with Data and Beacon/Ack frame"
    //                               << std::endl;
    //                 }
    //             }
    //             else
    //             {
    //                 if (overlapManagement && !overlapData)
    //                 {
    //                     std::cout << "Beacon/Ack Collided with Ack/Beacon" << std::endl;
    //                 }
    //                 else if (overlapData && !overlapManagement)
    //                 {
    //                     std::cout << "Beacon/Ack overlapped with data frame" << std::endl;
    //                 }
    //                 else if (overlapData && !overlapManagement)
    //                 {
    //                     std::cout << "Beacon/Ack overlapped with Data and Beacon/Ack frame"
    //                               << std::endl;
    //                 }
    //             }
    //             std::cout << "And was Dropped due to " << iter.second.reason << " at "
    //                       << iter.second.phyDropTime.GetSeconds() << std::endl;
    //             totalDrops++;
    //         }
    //         else
    //         {
    //             if (iter.second.hdr.IsData())
    //             {
    //                 if (overlapManagement && !overlapData)
    //                 {
    //                     std::cout << "Data Frame overlapped with Ack/Beacon" << std::endl;
    //                 }
    //                 else if (overlapData && !overlapManagement)
    //                 {
    //                     std::cout << "Data Frame overlapped with a data frame" << std::endl;
    //                 }
    //                 else if (overlapData && !overlapManagement)
    //                 {
    //                     std::cout << "Data Frame overlapped with Data and Beacon/Ack frame"
    //                               << std::endl;
    //                 }
    //             }
    //             else
    //             {
    //                 if (overlapManagement && !overlapData)
    //                 {
    //                     std::cout << "Beacon/Ack overlapped with Ack/Beacon" << std::endl;
    //                 }
    //                 else if (overlapData && !overlapManagement)
    //                 {
    //                     std::cout << "Beacon/Ack overlapped with data frame" << std::endl;
    //                 }
    //                 else if (overlapData && !overlapManagement)
    //                 {
    //                     std::cout << "Beacon/Ack overlapped with Data and Beacon/Ack frame"
    //                               << std::endl;
    //                 }
    //             }

    //             std::cout << "And was Succesfully decoded" << std::endl;
    //             totalSuccess++;
    //         }
    //     }
    // }
    // std::cout << "Total Tx: " << uniqueTxIds.size() << std::endl;
    // std::cout << "Total Tx that Overlap: " << overlaps << std::endl;
    // std::cout << "Total Transmissions Failed: " << totalDrops << std::endl;
    // std::cout << "Total Receptions with no overlap: " << singleRxs << std::endl;
    // std::cout << "Total Transmission Succeded: " << totalSuccess << std::endl;
    // std::cout << "Largest amount of overlapping Txs at any time: " << maxOverlappingTxs + 1
    //           << std::endl;
    // std::cout << "Total Inter-BSS Overlapping Rx: " << interBssOverlaps << std::endl;
    // std::cout << "Total Intra-BSS Overlapping Rx: " << intraBssOverlaps << std::endl;

    // int interBssOverlaps = 0;
    // int intraBssOverlaps = 0;
    // int overlaps = 0;
    // int singleRxs = 0;
    // int totalDrops = 0;
    // int totalSuccess = 0;
    // int maxOverlappingTxs = 0;      // Most amount of transmissions that overlapped in time
    // std::set<uint64_t> uniqueTxIds; // A set to store unique txId values

    // for (auto it : allPackets)
    // {
    //     // std::cout << "Node: " << it.first << std::endl;
    //     for (auto iter : it.second)
    //     {
    //         if (iter.second.startTime.GetSeconds() >= 10 && iter.second.hdr.IsData())
    //         {
    //             uniqueTxIds.insert(iter.second.txId);
    //             int bss1 = bssNode[it.first];
    //             if (iter.second.rxNodeID == 0 && iter.second.hdr.IsData())
    //             {
    //                 std::cout << "\nReceived Tranmission: " << iter.second.rxId
    //                           << " Sender: " << iter.second.senderNodeID
    //                           << " Intended Receiver:" << iter.second.receiverNodeID
    //                           << " Actual Recepient:" << iter.second.rxNodeID
    //                           << " startTime:" << iter.second.startTime.GetSeconds()
    //                           << " endTime:" << iter.second.endTime.GetSeconds()
    //                           << " txPower:" << iter.second.txPower << " rssi:" <<
    //                           iter.second.rssi
    //                           << std::endl;

    //                 // Check if there is overlap
    //                 if (iter.second.ifPackets.size() > 0)
    //                 {
    //                     std::cout << "Overlapped with received transmissions:" << std::endl;

    //                     int max = 0;
    //                     bool data = false;

    //                     for (auto iterB : iter.second.ifPackets)
    //                     {
    //                         std::cout << iterB.rxId << std::endl;
    //                         int bss2 = bssNode[iterB.senderNodeID];
    //                         if (iterB.hdr.IsData())
    //                         {
    //                             data = true;
    //                             intraBssOverlaps++; // This is where you need to add that
    //                             logic
    //                         }
    //                         max++;
    //                     }
    //                     if (data)
    //                     {
    //                         overlaps++;
    //                     }

    //                     if (max > maxOverlappingTxs)
    //                     {
    //                         maxOverlappingTxs = max;
    //                     }
    //                 }
    //                 else
    //                 {
    //                     singleRxs++;
    //                 }
    //                 // Check if they were dropped
    //                 if (iter.second.phyDropTime.GetSeconds() != 0)
    //                 {
    //                     std::cout << "And was Dropped due to " << iter.second.reason << " at
    //                     "
    //                               << iter.second.phyDropTime.GetSeconds() << std::endl;
    //                     totalDrops++;
    //                 }
    //                 else
    //                 {
    //                     std::cout << "And was Succesfully decoded" << std::endl;
    //                     totalSuccess++;
    //                 }
    //             }
    //         }
    //     }
    // }
    // std::cout << "Total Tx: " << uniqueTxIds.size() << std::endl;
    // std::cout << "Total Tx that Overlap: " << overlaps << std::endl;
    // std::cout << "Total Transmissions Failed: " << totalDrops << std::endl;
    // std::cout << "Total Receptions with no overlap: " << singleRxs << std::endl;
    // std::cout << "Total Transmission Succeded: " << totalSuccess << std::endl;
    // std::cout << "Largest amount of overlapping Txs at any time: " << maxOverlappingTxs + 1
    //           << std::endl;
    // std::cout << "Total Inter-BSS Overlapping Rx: " << interBssOverlaps << std::endl;
    // std::cout << "Total Intra-BSS Overlapping Rx: " << intraBssOverlaps << std::endl;

    // int interBssOverlaps = 0;
    // int intraBssOverlaps = 0;
    // int overlaps = 0;
    // int singleRxs = 0;
    // int totalDrops = 0;
    // int totalSuccess = 0;
    // int maxOverlappingTxs = 0;      // Most amount of transmissions that overlapped in time
    // std::set<uint64_t> uniqueTxIds; // A set to store unique txId values
    // bool markInter = false;
    // bool markIntra = false;

    // for (auto it : allPackets)
    // {
    //     // std::cout << "Node: " << it.first << std::endl;
    //     markInter = false;
    //     markIntra = false;
    //     for (auto iter : it.second)
    //     {
    //         if (iter.second.startTime.GetSeconds() >= 10)
    //         {
    //             if (iter.second.hdr.IsData())
    //             {
    //                 uniqueTxIds.insert(iter.second.txId);
    //                 int bss1 = bssNode[iter.second.rxNodeID];
    //                 std::cout << "\nReceived Tranmission: " << iter.second.txId
    //                           << " Sender: " << iter.second.senderNodeID
    //                           << " Intended Receiver:" << iter.second.receiverNodeID
    //                           << " Actual Recepient:" << iter.second.rxNodeID
    //                           << " startTime:" << iter.second.startTime.GetSeconds()
    //                           << " endTime:" << iter.second.endTime.GetSeconds()
    //                           << " txPower:" << iter.second.txPower << " rssi:" <<
    //                           iter.second.rssi
    //                           << std::endl;
    //                 std::cout << "Overlapped with transmissions:" << std::endl;

    //                 // Check if there is overlap
    //                 if (iter.second.ifPacketIds.size() > 0)
    //                 {
    //                     overlaps++;
    //                     int max = 0;
    //                     for (auto iterB : iter.second.ifPacketIds)
    //                     {
    //                         if (uniqueIdToPacket[iterB].hdr.IsData())
    //                         {
    //                             std::cout << iterB << std::endl;
    //                             int bss2 = bssNode[uniqueIdToPacket[iterB].senderNodeID];
    //                             if (bss1 != bss2)
    //                             {
    //                                 markInter = true;
    //                             }
    //                             else
    //                             {
    //                                 markIntra = true;
    //                             }
    //                             max++;
    //                         }
    //                     }
    //                     if (max > maxOverlappingTxs)
    //                     {
    //                         maxOverlappingTxs = max;
    //                     }
    //                 }
    //                 else
    //                 {
    //                     singleRxs++;
    //                 }
    //                 if (iter.second.phyDropTime.GetSeconds() != 0)
    //                 {
    //                     std::cout << "And was Dropped due to " << iter.second.reason << " at
    //                     "
    //                               << iter.second.phyDropTime.GetSeconds() << std::endl;
    //                     totalDrops++;
    //                 }
    //                 else
    //                 {
    //                     std::cout << "And was Succesfully decoded" << std::endl;
    //                     totalSuccess++;
    //                 }
    //                 if (markInter)
    //                 {
    //                     interBssOverlaps++;
    //                 }
    //                 else if (markIntra)
    //                 {
    //                     intraBssOverlaps++;
    //                 }
    //             }
    //         }
    //     }
    // }
    // std::cout << "Total Tx: " << uniqueTxIds.size() << std::endl;
    // std::cout << "Total Tx that Overlap: " << overlaps << std::endl;
    // std::cout << "Total Transmissions Failed: " << totalDrops << std::endl;
    // std::cout << "Total Receptions with no overlap: " << singleRxs << std::endl;
    // std::cout << "Total Transmission Succeded: " << totalSuccess << std::endl;
    // std::cout << "Largest amount of overlapping Txs at any time: " << maxOverlappingTxs + 1
    //           << std::endl;
    // std::cout << "Total Inter-BSS Overlapping Rx: " << interBssOverlaps << std::endl;
    // std::cout << "Total Intra-BSS Overlapping Rx: " << intraBssOverlaps << std::endl;

    // for (auto it : allPackets)
    // {
    //     std::cout << "Node: " << it.first << std::endl;
    //     for (auto iter : it.second)
    //     {
    //         std::cout << "\nReceived Tranmission: " << iter.second.txId
    //                   << " Sender: " << iter.second.senderNodeID
    //                   << " Intended Receiver:" << iter.second.receiverNodeID
    //                   << " Actual Recepient:" << iter.second.rxNodeID
    //                   << " startTime:" << iter.second.startTime.GetSeconds()
    //                   << " endTime:" << iter.second.endTime.GetSeconds()
    //                   << " txPower:" << iter.second.txPower << " rssi:" << iter.second.rssi
    //                   << std::endl;
    //         if (iter.second.ifPacketIds.size() > 0)
    //         {
    //             std::cout << "Overlapped with transmissions:" << std::endl;
    //             for (auto iterB : iter.second.ifPacketIds)
    //             {
    //                 std::cout << iterB << std::endl;
    //             }
    //         }
    //         if (iter.second.phyDropTime.GetSeconds() != 0)
    //         {
    //             std::cout << "And was Dropped due to " << iter.second.reason << " at "
    //                       << iter.second.phyDropTime.GetSeconds() << std::endl;
    //         }
    //         else
    //         {
    //             std::cout << "And was Succesfully decoded" << std::endl;
    //         }
    //     }
    // }
    // for (auto it : allPackets)
    // {
    // std::cout << "\nUnique Transmission ID: " << it.second.txId
    //           << " Sender: " << it.second.senderNodeID
    //           << " Intended Receiver:" << it.second.receiverNodeID
    //           << " Actual Recepient:" << it.second.rxNodeID
    //           << " startTime:" << it.second.startTime.GetSeconds()
    //           << " endTime:" << it.second.endTime.GetSeconds()
    //           << " txPower:" << it.second.txPower << " rssi:" << it.second.rssi <<
    //           std::endl;
    // if (it.second.ifPacketIds.size() > 0)
    // {
    //     std::cout << "Overlapped with transmissions:" << std::endl;
    //     for (auto it : it.second.ifPacketIds)
    //     {
    //         std::cout << it << std::endl;
    //     }
    // }
    // if (it.second.phyDropTime.GetSeconds() != 0)
    // {
    //     std::cout << "And was Dropped due to " << it.second.reason << " at "
    //               << it.second.phyDropTime.GetSeconds() << std::endl;
    // }
    // else
    // {
    //     std::cout << "And was Succesfully decoded" << std::endl;
    // }
    // }

    // for (auto it : allPackets)
    // {
    //     // std::cout << "Node: " << it.first << std::endl;
    //     for (auto iter : it.second)
    //     {
    //         std::cout << "\nReceived Tranmission: " << iter.second.rxId
    //                   << " Sender: " << iter.second.senderNodeID
    //                   << " Intended Receiver:" << iter.second.receiverNodeID
    //                   << " Actual Recepient:" << iter.second.rxNodeID
    //                   << " startTime:" << iter.second.startTime.GetSeconds()
    //                   << " endTime:" << iter.second.endTime.GetSeconds()
    //                   << " txPower:" << iter.second.txPower << " rssi:" << iter.second.rssi
    //                   << std::endl;

    //         // Check if there is overlap
    //         if (iter.second.ifPacketIds.size() > 0)
    //         {
    //             std::cout << "Overlapped with received transmissions:" << std::endl;
    //             for (auto iterB : iter.second.ifPacketIds)
    //             {
    //                 std::cout << iterB << std::endl;
    //             }
    //         }
    //         else
    //         {
    //             std::cout << "Did not overlap with any frame:" << std::endl;
    //         }
    //         if (iter.second.phyDropTime.GetSeconds() != 0)
    //         {
    //             std::cout << "And was Dropped due to " << iter.second.reason << " at "
    //                       << iter.second.phyDropTime.GetSeconds() << std::endl;
    //         }
    //         else
    //         {
    //             std::cout << "And was Succesfully decoded" << std::endl;
    //         }
    //     }
    // }

    int interBssOverlaps = 0;
    int intraBssOverlaps = 0;
    int overlaps = 0;
    int singleRxs = 0;
    int totalReceptions = 0;
    int totalDrops = 0;
    int totalSuccess = 0;
    int maxOverlappingTxs = 0;
    std::map<std::string, std::map<std::string, int>> overlapCount;

    int preambleCollisions = 0;
    int payloadCollisions = 0;
    int unknownCollisions = 0;

    std::set<uint64_t> uniqueTxIds;
    std::ofstream outFiles;
    outFiles.open("test-plot.csv", std::ofstream::out | std::ofstream::trunc);
    outFiles << "Source Node,PacketId,DropReason,Start Time,End Time,RSSI" << std::endl;

    // Print for plotting
    for (const auto& nodePackets : allNodesPackets)
    {
        int nodeId = nodePackets.first;

        for (const AirPacket& packet : nodePackets.second)
        {
            if (packet.rxNodeID == packet.receiverNodeID || packet.receiverNodeID == 99999)
            {
                if (packet.phyDropTime.GetSeconds() != 0)
                {
                    outFiles << packet.senderNodeID << "," << packet.txId << "," << packet.reason
                             << "," << packet.startTime.GetMicroSeconds() << ","
                             << packet.endTime.GetMicroSeconds() << "," << packet.rssi
                             << std ::endl;
                }
                else
                {
                    outFiles << packet.senderNodeID << "," << packet.txId << ",Success,"
                             << packet.startTime.GetMicroSeconds() << ","
                             << packet.endTime.GetMicroSeconds() << "," << packet.rssi
                             << std ::endl;
                }
            }
        }
    }
    outFiles.close();

    for (const auto& nodePackets : allNodesPackets)
    {
        int nodeId = nodePackets.first;

        for (const AirPacket& packet : nodePackets.second)
        {
            if (packet.startTime.GetSeconds() > 10 && packet.hdr.IsData() &&
                (packet.rxNodeID == packet.receiverNodeID || packet.receiverNodeID == 99999))
            {
                // Unique txId
                uniqueTxIds.insert(packet.txId);
                totalReceptions++;
                int bss1 = bssNode[packet.rxNodeID];

                // Check if the packet had overlaps
                if (!packet.ifPackets.empty())
                {
                    overlaps++;

                    int numOverlappingTxs = packet.ifPackets.size();
                    if (numOverlappingTxs > maxOverlappingTxs)
                    {
                        maxOverlappingTxs = numOverlappingTxs;
                    }

                    // Check if overlaps are inter-BSS or intra-BSS
                    for (const AirPacket& overlapPackets : packet.ifPackets)
                    {
                        AirPacket overlapPacket = uniqueIdToPacket[overlapPackets.rxId];

                        // May be larger than receptions because if overlpas with more than 1
                        // then it adds additional counts
                        overlapCount[packet.hdr.GetTypeString()]
                                    [overlapPacket.hdr.GetTypeString()]++;
                    }
                }
                else
                {
                    singleRxs++;
                }

                // Check if the packet was dropped or successfully received
                if (packet.phyDropTime.GetSeconds() != 0)
                {
                    totalDrops++;
                    // Check if collisions happened during the preamble (preamble detection
                    // failures)
                    if (packet.reason == WifiPhyRxfailureReason(PREAMBLE_DETECT_FAILURE) ||
                        packet.reason == WifiPhyRxfailureReason(BUSY_DECODING_PREAMBLE) ||
                        packet.reason == WifiPhyRxfailureReason(TXING) ||
                        packet.reason == WifiPhyRxfailureReason(L_SIG_FAILURE) ||
                        packet.reason == WifiPhyRxfailureReason(HT_SIG_FAILURE) ||
                        packet.reason == WifiPhyRxfailureReason(SIG_A_FAILURE) ||
                        packet.reason == WifiPhyRxfailureReason(SIG_B_FAILURE) ||
                        packet.reason == WifiPhyRxfailureReason(EHT_SIG_FAILURE))
                    {
                        preambleCollisions++;
                    }
                    // Check if collisions happened during payload (RXING)
                    else if (packet.reason == WifiPhyRxfailureReason::RXING)
                    {
                        payloadCollisions++;
                    }
                    else
                    {
                        unknownCollisions++;
                    }
                }
                else
                {
                    totalSuccess++;
                    // Check if a succesfull transmission had any overlaps
                    if (!packet.ifPackets.empty())
                    {
                        std::cout << "\nSuccesfully Received Overlapping Tranmission: "
                                  << packet.txId << " Sender: " << packet.senderNodeID
                                  << " Intended Receiver: " << packet.receiverNodeID
                                  << " Actual Recepient: " << packet.rxNodeID
                                  << " startTime: " << packet.startTime.GetMicroSeconds()
                                  << " endTime: " << packet.endTime.GetMicroSeconds()
                                  << " txPower: " << packet.txPower << " rssi:" << packet.rssi
                                  << " Type: " << packet.hdr.GetTypeString() << std::endl;
                        // Check if overlaps are inter-BSS or intra-BSS
                        for (const AirPacket& overlapPackets : packet.ifPackets)
                        {
                            AirPacket overlapPacket = uniqueIdToPacket[overlapPackets.rxId];

                            if (!overlapPacket.transmission)
                            {
                                if (overlapPacket.phyDropTime.GetSeconds() != 0)
                                {
                                    std::cout
                                        << "Overlapped with Failed Tranmission: "
                                        << overlapPacket.txId
                                        << " Sender: " << overlapPacket.senderNodeID
                                        << " Intended Receiver: " << overlapPacket.receiverNodeID
                                        << " Actual Recepient: " << overlapPacket.rxNodeID
                                        << " startTime: "
                                        << overlapPacket.startTime.GetMicroSeconds()
                                        << " endTime: " << overlapPacket.endTime.GetMicroSeconds()
                                        << " txPower: " << overlapPacket.txPower
                                        << " rssi: " << overlapPacket.rssi
                                        << " Type: " << overlapPacket.hdr.GetTypeString()
                                        << " Reason: " << overlapPacket.reason << " Delta: "
                                        << (packet.startTime - overlapPacket.startTime)
                                               .GetMicroSeconds()
                                        << std::endl;
                                }
                                else
                                {
                                    std::cout
                                        << "Overlapped with Succesfull Tranmission: "
                                        << overlapPacket.txId
                                        << " Sender: " << overlapPacket.senderNodeID
                                        << " Intended Receiver: " << overlapPacket.receiverNodeID
                                        << " Actual Recepient: " << overlapPacket.rxNodeID
                                        << " startTime: "
                                        << overlapPacket.startTime.GetMicroSeconds()
                                        << " endTime: " << overlapPacket.endTime.GetMicroSeconds()
                                        << " txPower: " << overlapPacket.txPower
                                        << " rssi: " << overlapPacket.rssi
                                        << " Type: " << overlapPacket.hdr.GetTypeString()
                                        << " Delta: "
                                        << (packet.startTime - overlapPacket.startTime)
                                               .GetMicroSeconds()
                                        << std::endl;
                                }
                            }
                        }
                    }
                }
            }
            if (packet.startTime.GetSeconds() > 10 && packet.hdr.IsData())
            {
                int bss1 = bssNode[packet.rxNodeID];
                int bss2 = bssNode[packet.senderNodeID];

                if (bss1 != bss2)
                {
                    interBssOverlaps++;
                }
                else
                {
                    intraBssOverlaps++;
                }
            }
        }
    }

    // Print the calculated statistics
    std::cout << "\nTotal Transmissions: " << uniqueTxIds.size() << std::endl;
    std::cout << "Total Receptions at Intended Receiver: " << totalReceptions << std::endl;
    std::cout << "Total Overlapping Receptions: " << overlaps << std::endl;
    std::cout << "Total Failed Receptions: " << totalDrops << std::endl;
    std::cout << "Total Non-Overlapping Reception: " << singleRxs << std::endl;
    std::cout << "Total Successful Receptionss: " << totalSuccess << std::endl;
    std::cout << "Max amount of Simultaneous Transmissions: " << maxOverlappingTxs + 1 << std::endl;
    std::cout << "Total Inter-BSS Overlapping Rx: " << interBssOverlaps << std::endl;
    std::cout << "Total Intra-BSS Overlapping Rx: " << intraBssOverlaps << std::endl;
    std::cout << "Total Preamble Collisions: " << preambleCollisions << std::endl;
    std::cout << "Total Payload Collisions: " << payloadCollisions << std::endl;
    // std::cout << "Total Unknown Collisions: " << unknownCollisions << std::endl;

    // for (auto it : overlapCount)
    // {
    //     for (auto it2 : it.second)
    //     {
    //         std::cout << "Count of times a " << it.first << " frame overlapped in time with a
    //         "
    //                   << it2.first << ": " << it2.second << std::endl;
    //     }
    // }
    Simulator::Destroy();
    return 0;
}