/*
 * Copyright (c) 2009 The Boeing Company
 * Copyright (c) 2024 University of Washington (updated to 802.11ax standard)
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

// The purpose of this example is to illustrate basic use of the
// WifiPhyReceptionTraceHelper on a simple example program.
//
// This script configures two 802.11ax Wi-Fi nodes on a YansWifiChannel,
// with devices in infrastructure mode, and by default, the station sends
// one packet of 1000 (application) bytes to the access point.  A simple
// free-space path loss (Friis) propagation loss model is configured.
// The lowest MCS ("HeMcs0") value is configured.
//
// The first packet is sent at time 1 sec.  If more packets are configured
// to be sent, they are separated in time by the 'interval' parameter, which
// defaults to 1 sec.  The simulation ends 1 sec. after the last packet is sent.
//
// This script can also be used to put the Wifi layer into full
// logging mode; this command will turn on all logging in the wifi module:
//
// ./ns3 run "wifi-phy-reception-trace-example --logging=1"
//
// Logging is enabled by default in this program; to turn off the printing
// of packet send and receive events, disable the verbose mode:
//
// ./ns3 run "wifi-phy-reception-trace-example --verbose=0"
//
// When you are done, you will notice two pcap trace files in your directory.
// If you have tcpdump installed, you can try this:
//
// tcpdump -r wifi-phy-reception-trace-example-0-0.pcap -nn -tt
//
// The STA is indexed as node 0, the AP is indexed as node 1
//

#include "ns3/command-line.h"
#include "ns3/config.h"
#include "ns3/double.h"
#include "ns3/internet-stack-helper.h"
#include "ns3/ipv4-address-helper.h"
#include "ns3/log.h"
#include "ns3/mobility-helper.h"
#include "ns3/mobility-model.h"
#include "ns3/ssid.h"
#include "ns3/string.h"
#include "ns3/wifi-phy-reception-trace-helper.h"
#include "ns3/yans-wifi-channel.h"
#include "ns3/yans-wifi-helper.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("WifiPhyReceptionTraceExample");

/**
 * Function called when a packet is received.
 *
 * \param socket The receiving socket.
 */
void
ReceivePacket(Ptr<Socket> socket)
{
    Ptr<Packet> p;
    while ((p = socket->Recv()))
    {
        NS_LOG_INFO("Received packet with size " << p->GetSize());
    }
}

/**
 * Generate traffic.
 *
 * \param socket The sending socket.
 * \param pktSize The packet size.
 * \param pktCount The packet count.
 * \param pktInterval The interval between two packets.
 */
static void
GeneratePacket(Ptr<Socket> socket, uint32_t pktSize, uint32_t pktCount, Time pktInterval)
{
    if (pktCount > 0)
    {
        NS_LOG_INFO("Generating packet of size " << pktSize);
        socket->Send(Create<Packet>(pktSize));
        Simulator::Schedule(pktInterval,
                            &GeneratePacket,
                            socket,
                            pktSize,
                            pktCount - 1,
                            pktInterval);
    }
    else
    {
        socket->Close();
    }
}

int
main(int argc, char* argv[])
{
    uint32_t packetSize = 1000; // bytes
    uint32_t numPackets = 1;
    double distance = 1; // meters
    Time interval = Seconds(1.0);
    bool verbose = true;
    bool logging = false;

    CommandLine cmd(__FILE__);
    cmd.AddValue("packetSize", "size of application packet sent", packetSize);
    cmd.AddValue("numPackets", "number of packets generated", numPackets);
    cmd.AddValue("interval", "interval between packets", interval);
    cmd.AddValue("distance", "distance in meters between nodes", distance);
    cmd.AddValue("logging", "enable all wifi module log components", logging);
    cmd.AddValue("verbose", "enable this program's log components", verbose);
    cmd.Parse(argc, argv);

    if (numPackets == 0)
    {
        std::cout << "No packets configured to be sent; exiting" << std::endl;
        return 0;
    }

    NodeContainer c;
    c.Create(2);

    MobilityHelper mobility;
    Ptr<ListPositionAllocator> positionAlloc = CreateObject<ListPositionAllocator>();
    positionAlloc->Add(Vector(0.0, 0.0, 0.0));
    positionAlloc->Add(Vector(distance, 0.0, 0.0));
    mobility.SetPositionAllocator(positionAlloc);
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.Install(c);

    WifiHelper wifi;
    wifi.SetStandard(WIFI_STANDARD_80211ax);

    YansWifiPhyHelper wifiPhy;
    wifiPhy.SetPcapDataLinkType(WifiPhyHelper::DLT_IEEE802_11_RADIO);

    YansWifiChannelHelper wifiChannel;
    wifiChannel.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
    wifiChannel.AddPropagationLoss("ns3::FriisPropagationLossModel");
    wifiPhy.SetChannel(wifiChannel.Create());

    // Add a mac and disable rate control
    WifiMacHelper wifiMac;
    wifi.SetRemoteStationManager("ns3::ConstantRateWifiManager",
                                 "DataMode",
                                 StringValue("HeMcs0"),
                                 "ControlMode",
                                 StringValue("HeMcs0"));

    // Setup the rest of the MAC
    Ssid ssid = Ssid("wifi-default");
    // setup STA
    wifiMac.SetType("ns3::StaWifiMac", "Ssid", SsidValue(ssid));
    NetDeviceContainer staDevice = wifi.Install(wifiPhy, wifiMac, c.Get(0));
    NetDeviceContainer devices = staDevice;
    // setup AP
    wifiMac.SetType("ns3::ApWifiMac", "Ssid", SsidValue(ssid));
    NetDeviceContainer apDevice = wifi.Install(wifiPhy, wifiMac, c.Get(1));
    devices.Add(apDevice);

    InternetStackHelper internet;
    internet.Install(c);

    Ipv4AddressHelper ipv4;
    ipv4.SetBase("10.1.1.0", "255.255.255.0");
    Ipv4InterfaceContainer i = ipv4.Assign(devices);

    TypeId tid = TypeId::LookupByName("ns3::UdpSocketFactory");
    Ptr<Socket> recvSink = Socket::CreateSocket(c.Get(0), tid);
    InetSocketAddress local = InetSocketAddress(Ipv4Address::GetAny(), 80);
    recvSink->Bind(local);
    recvSink->SetRecvCallback(MakeCallback(&ReceivePacket));

    Ptr<Socket> source = Socket::CreateSocket(c.Get(1), tid);
    InetSocketAddress remote = InetSocketAddress(Ipv4Address("255.255.255.255"), 80);
    source->SetAllowBroadcast(true);
    source->Connect(remote);

    // Tracing
    wifiPhy.EnablePcap("wifi-phy-reception-trace-example", devices);
    AsciiTraceHelper asciiTrace;
    wifiPhy.EnableAsciiAll(asciiTrace.CreateFileStream("wifi-phy-reception-trace-example.tr"));

    // Logging configuration
    if (logging)
    {
#ifdef NOTYET
        // When !1932 is merged, the below can be enabled
        WifiHelper::EnableLogComponents(LOG_LEVEL_INFO); // Turn on all Wifi logging
#endif
        WifiHelper::EnableLogComponents(); // Turn on all Wifi logging
    }
    if (verbose)
    {
        LogComponentEnable(
            "WifiPhyReceptionTraceExample",
            (LogLevel)(LOG_PREFIX_FUNC | LOG_PREFIX_NODE | LOG_PREFIX_TIME | LOG_LEVEL_ALL));
    }
    WifiPhyReceptionTraceHelper rxTraceHelper;
    rxTraceHelper.Enable(c);
    rxTraceHelper.Start(Seconds(1));
    // The last packet will be sent at time 1 sec. + (numPackets - 1) * interval
    // Configure the stop time to be 1 sec. later than this.
    Time stopTime = Seconds(1) + (numPackets - 1) * interval + Seconds(1);
    rxTraceHelper.Stop(stopTime);

    Simulator::ScheduleWithContext(source->GetNode()->GetId(),
                                   Seconds(1.0),
                                   &GeneratePacket,
                                   source,
                                   packetSize,
                                   numPackets,
                                   interval);

    Simulator::Stop(stopTime);
    Simulator::Run();

    std::cout << "*** Print statistics for all nodes using built-in print method:" << std::endl;
    rxTraceHelper.PrintStatistics();
    std::cout << std::endl;

    std::cout << "*** Print statistics for the STA only using built-in print method:" << std::endl;
    rxTraceHelper.PrintStatistics(c.Get(0)->GetId());
    std::cout << std::endl;

    std::cout << "*** Print statistics for the AP only using built-in print method:" << std::endl;
    rxTraceHelper.PrintStatistics(c.Get(1));
    std::cout << std::endl;

    std::cout << "*** Get statistics object and print the fields one-by-one:" << std::endl;
    auto stats = rxTraceHelper.GetStatistics();
    std::cout << "  numOverlapppingPpdu: " << stats.m_numOverlappingPpdu << std::endl;
    std::cout << "  numNonOverlapppingPpdu: " << stats.m_numNonOverlappingPpdu << std::endl;
    std::cout << "  numPpduFailed: " << stats.m_numPpduFailed << std::endl;
    std::cout << "  numPpduSuccess: " << stats.m_numPpduSuccess << std::endl;
    std::cout << "  numMpduSuccess: " << stats.m_numMpduSuccess << std::endl;
    std::cout << "  numMpduFailed: " << stats.m_numMpduFailed << std::endl;
    std::cout << std::endl;

    std::cout << "*** Get vector of reception records and print out some fields:" << std::endl;
    auto records = rxTraceHelper.GetPpduReceptionRecords();
    std::cout << "  size of vector: " << records.size() << std::endl;
    // First record
    std::cout << "  First record:" << std::endl;
    std::cout << "    first PPDU's RSSI (dBm): " << records[0].m_rssi << std::endl;
    std::cout << "    first PPDU's receiver ID: " << records[0].m_receiverId << std::endl;
    std::cout << "    first PPDU's sender ID: " << records[0].m_senderId << std::endl;
    std::cout << "    first PPDU's start time: " << records[0].m_startTime.GetSeconds()
              << std::endl;
    std::cout << "    first PPDU's end time: " << records[0].m_startTime.GetSeconds() << std::endl;
    std::cout << "    first PPDU's number of MPDUs: " << records[0].m_statusPerMpdu.size()
              << std::endl;
    // Second record
    std::cout << "  Second record:" << std::endl;
    std::cout << "    second PPDU's RSSI (dBm): " << records[1].m_rssi << std::endl;
    std::cout << "    second PPDU's receiver ID: " << records[1].m_receiverId << std::endl;
    std::cout << "    second PPDU's sender ID: " << records[1].m_senderId << std::endl;
    std::cout << "    second PPDU's start time: " << records[1].m_startTime.GetSeconds()
              << std::endl;
    std::cout << "    second PPDU's end time: " << records[1].m_startTime.GetSeconds() << std::endl;
    std::cout << "    second PPDU's number of MPDUs: " << records[1].m_statusPerMpdu.size()
              << std::endl;
    std::cout << std::endl;

    Simulator::Destroy();

    return 0;
}
