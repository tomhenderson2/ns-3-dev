/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

// Network topology
//
//       2001:db8:0:1::/64       2001:db8:0:2::/64
// n0 -------------- n1 -------------- n2
//    point-to-point    point-to-point
//
// - IPv6 flow from n0 to n2 via IPv6 global routing
// - Tracing of IPv6 packets using Ascii and pcap tracing

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/internet-apps-module.h"
#include "ns3/ipv6-global-routing-helper.h"
#include "ns3/global-routing-helper.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("SimpleIpv6GlobalRouting");

int
main(int argc, char* argv[])
{
    bool verbose = true;
    uint32_t packetSize = 1024;
    uint32_t maxPacketCount = 1;
    
    CommandLine cmd(__FILE__);
    cmd.AddValue("verbose", "Tell echo applications to log if true", verbose);
    cmd.AddValue("packetSize", "Size of ping packets", packetSize);
    cmd.AddValue("maxPacketCount", "Number of ping packets", maxPacketCount);
    cmd.Parse(argc, argv);

    if (verbose)
    {
        LogComponentEnable("SimpleIpv6GlobalRouting", LOG_LEVEL_INFO);
        LogComponentEnable("Ipv6GlobalRouting", LOG_LEVEL_INFO);
        LogComponentEnable("PingApplication", LOG_LEVEL_INFO);
    }

    NS_LOG_INFO("Create nodes.");
    NodeContainer c;
    c.Create(3);
    NodeContainer n0n1 = NodeContainer(c.Get(0), c.Get(1));
    NodeContainer n1n2 = NodeContainer(c.Get(1), c.Get(2));

    // Enable IPv6 global routing on all nodes
    NS_LOG_INFO("Install internet stack with IPv6 global routing.");
    InternetStackHelper internet;
    Ipv6GlobalRoutingHelper ipv6GlobalRouting;
    Ipv6ListRoutingHelper listRouting;
    listRouting.Add(ipv6GlobalRouting, 0);
    internet.SetRoutingHelper(listRouting);
    internet.Install(c);

    // We create the channels first without any IP addressing information
    NS_LOG_INFO("Create channels.");
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    p2p.SetChannelAttribute("Delay", StringValue("2ms"));
    NetDeviceContainer d0d1 = p2p.Install(n0n1);

    NetDeviceContainer d1d2 = p2p.Install(n1n2);

    // Later, we add IP addresses.
    NS_LOG_INFO("Assign IPv6 Addresses.");
    Ipv6AddressHelper ipv6;

    ipv6.SetBase("2001:db8:0:1::", Ipv6Prefix(64));
    Ipv6InterfaceContainer i0i1 = ipv6.Assign(d0d1);

    ipv6.SetBase("2001:db8:0:2::", Ipv6Prefix(64));
    Ipv6InterfaceContainer i1i2 = ipv6.Assign(d1d2);

    NS_LOG_INFO("Setup IPv6 Global Routing.");
    // Note: In a full implementation, this would call a function similar to
    // Ipv4GlobalRoutingHelper::PopulateRoutingTables() for IPv6
    // For this example, we'll manually add routes to demonstrate the concept
    
    // Get the routing objects for manual route setup
    Ptr<Ipv6> ipv6_n0 = c.Get(0)->GetObject<Ipv6>();
    Ptr<Ipv6> ipv6_n1 = c.Get(1)->GetObject<Ipv6>();
    Ptr<Ipv6> ipv6_n2 = c.Get(2)->GetObject<Ipv6>();

    Ptr<Ipv6GlobalRouting> routing_n0 = ipv6_n0->GetRoutingProtocol()->GetObject<Ipv6GlobalRouting>();
    Ptr<Ipv6GlobalRouting> routing_n1 = ipv6_n1->GetRoutingProtocol()->GetObject<Ipv6GlobalRouting>();
    Ptr<Ipv6GlobalRouting> routing_n2 = ipv6_n2->GetRoutingProtocol()->GetObject<Ipv6GlobalRouting>();

    // Manually add routes for demonstration
    // Route from n0 to n2 network via n1
    Ipv6Address net2 = i1i2.GetAddress(1, 1); // n2's address
    Ipv6Address gw01 = i0i1.GetAddress(1, 1); // n1's address on n0-n1 link
    routing_n0->AddHostRouteTo(net2, gw01, 1);

    // Route from n2 to n0 network via n1
    Ipv6Address net0 = i0i1.GetAddress(0, 1); // n0's address
    Ipv6Address gw12 = i1i2.GetAddress(0, 1); // n1's address on n1-n2 link
    routing_n2->AddHostRouteTo(net0, gw12, 1);

    NS_LOG_INFO("Create Applications.");
    
    // Create a ping application from n0 to n2
    Ipv6Address destination = i1i2.GetAddress(1, 1);
    PingHelper ping(destination);
    ping.SetAttribute("Count", UintegerValue(maxPacketCount));
    ping.SetAttribute("Size", UintegerValue(packetSize));
    ping.SetAttribute("InterfaceAddress", AddressValue(i0i1.GetAddress(0, 1)));

    ApplicationContainer apps = ping.Install(c.Get(0));
    apps.Start(Seconds(2.0));
    apps.Stop(Seconds(10.0));

    NS_LOG_INFO("Configure Tracing.");
    AsciiTraceHelper ascii;
    p2p.EnableAsciiAll(ascii.CreateFileStream("simple-ipv6-global-routing.tr"));
    p2p.EnablePcapAll("simple-ipv6-global-routing", false);

    NS_LOG_INFO("Run Simulation.");
    Simulator::Stop(Seconds(11));
    Simulator::Run();
    Simulator::Destroy();
    NS_LOG_INFO("Done.");

    return 0;
}