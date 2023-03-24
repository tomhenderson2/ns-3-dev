/* -*-  Mode: C++; c-file-style: "gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright 2019 Remy Grunblatt
 * Copyright 2023 University of Washington (adapted from original)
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
 * Original program is based on a contribution from Remy Grunblatt:
 * https://theses.hal.science/INSA-LYON-THESES/tel-03126953v1
 */
#include "ns3/athstats-helper.h"
#include "ns3/boolean.h"
#include "ns3/box.h"
#include "ns3/command-line.h"
#include "ns3/config.h"
#include "ns3/double.h"
#include "ns3/flow-monitor-helper.h"
#include "ns3/flow-monitor.h"
#include "ns3/internet-stack-helper.h"
#include "ns3/ipv4-address-helper.h"
#include "ns3/ipv4-flow-classifier.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/log.h"
#include "ns3/mobility-helper.h"
#include "ns3/mobility-model.h"
#include "ns3/neighbor-cache-helper.h"
#include "ns3/on-off-helper.h"
#include "ns3/packet-sink-helper.h"
#include "ns3/packet-sink.h"
#include "ns3/point-to-point-helper.h"
#include "ns3/point-to-point-module.h"
#include "ns3/pointer.h"
#include "ns3/propagation-loss-model.h"
#include "ns3/ssid.h"
#include "ns3/string.h"
#include "ns3/trace-helper.h"
#include "ns3/udp-client-server-helper.h"
#include "ns3/uinteger.h"
#include "ns3/waypoint-mobility-model.h"
#include "ns3/waypoint.h"
#include "ns3/wifi-mac-header.h"
#include "ns3/wifi-net-device.h"
#include "ns3/wifi-phy.h"
#include "ns3/yans-wifi-channel.h"
#include "ns3/yans-wifi-helper.h"

#include <iomanip>
#include <iostream>
#include <map>
#include <math.h>
#include <tuple>

#define PI 3.14159265

std::vector<double> frameTxPower;
std::set<ns3::WifiMode> mcs_used;

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("distance");

/*
 * Function used to dump the mobility of the node on stdout.
 */

void
MobilityPrint(Ptr<Node> node)
{
    Ptr<MobilityModel> mobility = node->GetObject<MobilityModel>();
    Vector pos = mobility->GetPosition();
    std::cout << "position," << pos.x << "\n";
}

/*
 * Functions used to dump informations about frames on stdout
 */

void
DevMonitorSnifferRx(Ptr<const Packet> packet,
                    uint16_t channelFreqMhz,
                    WifiTxVector txVector,
                    struct MpduInfo aMpdu,
                    struct SignalNoiseDbm signalNoise,
                    uint16_t staId)
{
    frameTxPower.push_back((signalNoise.noise * (-1)) + signalNoise.signal);
}

void
DevMonitorSnifferTx(Ptr<const Packet> packet,
                    uint16_t channelFreqMhz,
                    WifiTxVector txVector,
                    struct MpduInfo aMpdu,
                    uint16_t staId)
{
    ns3::WifiMode mcsRate = txVector.GetMode();
    if (mcs_used.find(mcsRate) == mcs_used.end())
    {
        mcs_used.insert(mcsRate);
    }
}

void
configureChannel(YansWifiPhyHelper* wifiPhy)
{
    YansWifiChannelHelper helper;
    PointerValue ptr;
    Ptr<YansWifiChannel> channel;
    // Delay
    helper.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
    // Fast Fading
    // helper.AddPropagationLoss("ns3::NakagamiPropagationLossModel");
    // Slow Fading
    // helper.AddPropagationLoss("ns3::FriisPropagationLossModel");
    helper.AddPropagationLoss("ns3::LogDistancePropagationLossModel");

    channel = helper.Create();
    wifiPhy->SetPcapDataLinkType(YansWifiPhyHelper::DLT_IEEE802_11_RADIO);
    wifiPhy->SetChannel(channel);
}

YansWifiPhyHelper
configurePhy()
{
    YansWifiPhyHelper wifiPhy;
    configureChannel(&wifiPhy);
    return wifiPhy;
}

WifiMacHelper
configureMac(bool sta)
{
    WifiMacHelper wifiMac;
    uint32_t BE_MaxAmpduSize = 65535;
    if (sta)
    {
        wifiMac.SetType("ns3::StaWifiMac",
                        "Ssid",
                        SsidValue(Ssid("AP")),
                        "BE_MaxAmpduSize",
                        UintegerValue(BE_MaxAmpduSize));
    }
    else
    {
        wifiMac.SetType("ns3::ApWifiMac",
                        "Ssid",
                        SsidValue(Ssid("AP")),
                        "BE_MaxAmpduSize",
                        UintegerValue(BE_MaxAmpduSize));
    }
    return wifiMac;
}

void
DelayStaticArp(Ipv4InterfaceContainer* all)
{
    NeighborCacheHelper neighborCacheHelper;
    neighborCacheHelper.PopulateNeighborCache(*all);
}

int
main(int argc, char* argv[])
{
    uint32_t rtsThreshold = 65535;
    std::string manager = "ns3::IdealWifiManager";
    std::string dataRate = "200Mb/s";
    uint32_t BeMaxAmpduSize = 65535;
    bool shortGuardInterval = true;
    uint32_t chWidth = 20;
    double distance = 30;
    double simulationTime = 30;
    bool verbose = false;
    bool mobilityPrint = false;
    bool pcap = false;

    CommandLine cmd(__FILE__);
    cmd.AddValue("simulationTime", "Simulation Time", simulationTime);
    cmd.AddValue("pcap", "Pcap output", pcap);
    cmd.AddValue("manager", "PRC Manager of the AP", manager);
    cmd.AddValue("shortGuardInterval",
                 "Enable Short Guard Interval in all stations",
                 shortGuardInterval);
    cmd.AddValue("channelWidth", "Channel width of all the stations", chWidth);
    cmd.AddValue("rtsThreshold", "RTS threshold", rtsThreshold);
    cmd.AddValue("BeMaxAmpduSize", "BE Mac A-MPDU size", BeMaxAmpduSize);
    cmd.AddValue("distance", "Distance between the STA and the AP", distance);
    cmd.AddValue("dataRate", "Velocity of the STA", dataRate);
    cmd.AddValue("verbose", "Verbose output (tx, rx)", verbose);
    cmd.AddValue("mobilityPrint", "Mobility print (Remy's output)", mobilityPrint);
    cmd.Parse(argc, argv);

    NodeContainer wifiStaNodes;
    wifiStaNodes.Create(1);

    NodeContainer wifiApNodes;
    wifiApNodes.Create(1);

    YansWifiPhyHelper phy = configurePhy();
    phy.Set("ChannelSettings", StringValue("{0, " + std::to_string(chWidth) + ", BAND_5GHZ, 0}"));
    phy.SetPcapDataLinkType(WifiPhyHelper::DLT_IEEE802_11_RADIO);
    phy.DisablePreambleDetectionModel();

    WifiHelper wifi;
    NetDeviceContainer wifiStaDevices, wifiApDevices, wifiDevices;

    wifi.SetStandard(WIFI_STANDARD_80211ac);

    WifiMacHelper staMac = configureMac(true);
    wifi.SetRemoteStationManager(manager);
    std::cout << "manager," << manager << "\n";
    wifiStaDevices.Add(wifi.Install(phy, staMac, wifiStaNodes.Get(0)));

    WifiMacHelper apMac = configureMac(false);
    wifi.SetRemoteStationManager(manager);
    wifiApDevices.Add(wifi.Install(phy, apMac, wifiApNodes.Get(0)));

    // Perform post-install configuration from defaults for channel width,
    // guard interval, and nss, if necessary
    // Obtain pointer to the WifiPhy
    Ptr<NetDevice> staDevice = wifiStaDevices.Get(0);
    Ptr<NetDevice> apDevice = wifiApDevices.Get(0);
    Ptr<WifiNetDevice> wstaDevice = staDevice->GetObject<WifiNetDevice>();
    Ptr<WifiNetDevice> wapDevice = apDevice->GetObject<WifiNetDevice>();
    Ptr<WifiPhy> wifiPhyPtrSta = wstaDevice->GetPhy();
    Ptr<WifiPhy> wifiPhyPtrAp = wapDevice->GetPhy();

    uint8_t t_clientNss = 1;
    uint8_t t_serverNss = 1;

    wifiPhyPtrSta->SetNumberOfAntennas(t_clientNss);
    wifiPhyPtrSta->SetMaxSupportedTxSpatialStreams(t_clientNss);
    wifiPhyPtrSta->SetMaxSupportedRxSpatialStreams(t_clientNss);

    wifiPhyPtrAp->SetNumberOfAntennas(t_serverNss);
    wifiPhyPtrAp->SetMaxSupportedTxSpatialStreams(t_serverNss);
    wifiPhyPtrAp->SetMaxSupportedRxSpatialStreams(t_serverNss);

    AthstatsHelper aths_helper;
    aths_helper.EnableAthstats("stats", staDevice);

    Config::Set("/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/HtConfiguration/"
                "ShortGuardIntervalSupported",
                BooleanValue(true));

    /*
     * STA Mobility
     */

    MobilityHelper staMobility;
    Ptr<ListPositionAllocator> staPositionAlloc = CreateObject<ListPositionAllocator>();
    staPositionAlloc->Add(Vector(distance, 0.0, 1.0));

    staMobility.SetPositionAllocator(staPositionAlloc);
    staMobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");

    staMobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    staMobility.Install(wifiStaNodes.Get(0));

    /*
     * AP Mobility
     */
    MobilityHelper apMobility;
    Ptr<ListPositionAllocator> apPositionAlloc = CreateObject<ListPositionAllocator>();
    apPositionAlloc->Add(Vector(0.0, 0.0, 1.0));

    apMobility.SetPositionAllocator(apPositionAlloc);
    apMobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");

    apMobility.Install(wifiApNodes);

    /*
     * Internet stack
     */
    // Configure the IP stack
    InternetStackHelper stack;
    stack.Install(wifiApNodes);
    stack.Install(wifiStaNodes);

    Ipv4AddressHelper address;
    address.SetBase("10.1.1.0", "255.255.255.0");

    Ipv4InterfaceContainer staNodeInterface;
    Ipv4InterfaceContainer apNodeInterface;

    Ipv4InterfaceContainer interfaces;

    staNodeInterface = address.Assign(wifiStaDevices);
    apNodeInterface = address.Assign(wifiApDevices);
    interfaces.Add(staNodeInterface);
    interfaces.Add(apNodeInterface);
    // IMPORTANT this is required to avoid ARP request from timing out and causing no throughput to
    // be observed
    Simulator::Schedule(Seconds(1.1), &DelayStaticArp, &interfaces);

    uint16_t port = 9;

    // Configure the CBR generator
    PacketSinkHelper sink("ns3::UdpSocketFactory",
                          InetSocketAddress(apNodeInterface.GetAddress(0), port));
    ApplicationContainer apps_sink = sink.Install(wifiApNodes.Get(0));

    OnOffHelper onoff("ns3::UdpSocketFactory",
                      InetSocketAddress(apNodeInterface.GetAddress(0), port));
    onoff.SetConstantRate(DataRate(dataRate), 1420);
    onoff.SetAttribute("StartTime", TimeValue(Seconds(1.00000)));
    ApplicationContainer clientApp = onoff.Install(wifiStaNodes.Get(0));

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();
    apps_sink.Start(Seconds(0.5));
    apps_sink.Stop(Seconds(simulationTime));

    /*
     * PCAP Output
     */

    if (false)
    {
        phy.EnablePcap("AP", wifiApNodes);
        phy.EnablePcap("STA", wifiApNodes);
    }

    //
    // Calculate Throughput using Flowmonitor
    //
    FlowMonitorHelper flowmon;
    Ptr<FlowMonitor> monitor = flowmon.InstallAll();

    Packet::EnablePrinting();
    Packet::EnableChecking();

    Simulator::Schedule(Seconds(0), &MobilityPrint, wifiStaNodes.Get(0));

    Config::ConnectWithoutContext(
        "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phy/MonitorSnifferRx",
        MakeCallback(&DevMonitorSnifferRx));
    Config::ConnectWithoutContext(
        "/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phy/MonitorSnifferTx",
        MakeCallback(&DevMonitorSnifferTx));

    Simulator::Stop(Seconds(simulationTime));
    Simulator::Run();

    double avgRxPower = 0;
    for (double i : frameTxPower)
    {
        avgRxPower += i;
    }
    avgRxPower = avgRxPower / frameTxPower.size();

    monitor->CheckForLostPackets();
    Ptr<Ipv4FlowClassifier> classifier = DynamicCast<Ipv4FlowClassifier>(flowmon.GetClassifier());
    FlowMonitor::FlowStatsContainer stats = monitor->GetFlowStats();
    // Trim the program name from the full pathname
    const char* programName = strrchr(argv[0], '/');
    if (programName)
        // skip past the last /
        ++programName;
    else
        programName = argv[0];
    for (std::map<FlowId, FlowMonitor::FlowStats>::const_iterator i = stats.begin();
         i != stats.end();
         ++i)
    {
        std::cout << "summary," << i->second.txPackets << "," << i->second.txBytes << ","
                  << i->second.txBytes * 8.0 / (simulationTime - 1.0) / 1000 / 1000 << ","
                  << i->second.rxPackets << "," << i->second.rxBytes << ","
                  << i->second.rxBytes * 8.0 / (simulationTime - 1.0) / 1000 / 1000 << ","
                  << dataRate << "," << avgRxPower << "\n";
    }

    Simulator::Destroy();
    return 0;
}
