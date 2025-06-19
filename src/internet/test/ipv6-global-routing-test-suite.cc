/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ns3/test.h"
#include "ns3/node.h"
#include "ns3/node-container.h"
#include "ns3/internet-stack-helper.h"
#include "ns3/ipv6-address-helper.h"
#include "ns3/ipv6-global-routing-helper.h"
#include "ns3/global-routing-helper.h"
#include "ns3/point-to-point-helper.h"
#include "ns3/csma-helper.h"
#include "ns3/ipv6-global-routing.h"
#include "ns3/ipv6.h"
#include "ns3/address-global-routing.h"
#include "ns3/simulator.h"
#include "ns3/log.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("Ipv6GlobalRoutingTestSuite");

/**
 * \ingroup internet-test
 * \ingroup tests
 *
 * \brief IPv6 Global Routing Test Suite
 */
class Ipv6GlobalRoutingTestSuite : public TestSuite
{
public:
    Ipv6GlobalRoutingTestSuite();
};

/**
 * \ingroup internet-test
 * \ingroup tests
 *
 * \brief Basic IPv6 Global Routing Test
 */
class Ipv6GlobalRoutingBasicTest : public TestCase
{
public:
    Ipv6GlobalRoutingBasicTest();
    virtual ~Ipv6GlobalRoutingBasicTest();

private:
    void DoRun() override;
};

/**
 * \ingroup internet-test
 * \ingroup tests
 *
 * \brief IPv6 Global Routing ECMP Test
 */
class Ipv6GlobalRoutingEcmpTest : public TestCase
{
public:
    Ipv6GlobalRoutingEcmpTest();
    virtual ~Ipv6GlobalRoutingEcmpTest();

private:
    void DoRun() override;
};

/**
 * \ingroup internet-test
 * \ingroup tests
 *
 * \brief IPv6 Global Routing Network Test
 */
class Ipv6GlobalRoutingNetworkTest : public TestCase
{
public:
    Ipv6GlobalRoutingNetworkTest();
    virtual ~Ipv6GlobalRoutingNetworkTest();

private:
    void DoRun() override;
};

/**
 * \ingroup internet-test
 * \ingroup tests
 *
 * \brief Unified Address Global Routing Test
 */
class AddressGlobalRoutingTest : public TestCase
{
public:
    AddressGlobalRoutingTest();
    virtual ~AddressGlobalRoutingTest();

private:
    void DoRun() override;
};

// Test Suite Implementation

Ipv6GlobalRoutingTestSuite::Ipv6GlobalRoutingTestSuite()
    : TestSuite("ipv6-global-routing", UNIT)
{
    AddTestCase(new Ipv6GlobalRoutingBasicTest, TestCase::QUICK);
    AddTestCase(new Ipv6GlobalRoutingEcmpTest, TestCase::QUICK);
    AddTestCase(new Ipv6GlobalRoutingNetworkTest, TestCase::QUICK);
    AddTestCase(new AddressGlobalRoutingTest, TestCase::QUICK);
}

static Ipv6GlobalRoutingTestSuite ipv6GlobalRoutingTestSuite;

// Basic IPv6 Global Routing Test Implementation

Ipv6GlobalRoutingBasicTest::Ipv6GlobalRoutingBasicTest()
    : TestCase("Basic IPv6 Global Routing")
{
}

Ipv6GlobalRoutingBasicTest::~Ipv6GlobalRoutingBasicTest()
{
}

void
Ipv6GlobalRoutingBasicTest::DoRun()
{
    NS_LOG_FUNCTION(this);

    // Create simple point-to-point topology: n0 -- n1
    NodeContainer nodes;
    nodes.Create(2);

    // Install internet stack with IPv6 global routing
    InternetStackHelper internet;
    Ipv6GlobalRoutingHelper ipv6GlobalRouting;
    Ipv6ListRoutingHelper listRouting;
    listRouting.Add(ipv6GlobalRouting, 0);
    internet.SetRoutingHelper(listRouting);
    internet.Install(nodes);

    // Create point-to-point link
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("10Mbps"));
    p2p.SetChannelAttribute("Delay", StringValue("1ms"));
    NetDeviceContainer devices = p2p.Install(nodes);

    // Assign IPv6 addresses
    Ipv6AddressHelper addresses;
    addresses.SetBase("2001:db8:0:1::", Ipv6Prefix(64));
    Ipv6InterfaceContainer interfaces = addresses.Assign(devices);

    // Test IPv6 global routing object creation
    Ptr<Ipv6> ipv6_0 = nodes.Get(0)->GetObject<Ipv6>();
    Ptr<Ipv6> ipv6_1 = nodes.Get(1)->GetObject<Ipv6>();
    
    NS_TEST_ASSERT_MSG_NE(ipv6_0, 0, "IPv6 object should exist on node 0");
    NS_TEST_ASSERT_MSG_NE(ipv6_1, 0, "IPv6 object should exist on node 1");

    Ptr<Ipv6GlobalRouting> globalRouting0 = 
        ipv6_0->GetRoutingProtocol()->GetObject<Ipv6GlobalRouting>();
    Ptr<Ipv6GlobalRouting> globalRouting1 = 
        ipv6_1->GetRoutingProtocol()->GetObject<Ipv6GlobalRouting>();

    NS_TEST_ASSERT_MSG_NE(globalRouting0, 0, "IPv6GlobalRouting should exist on node 0");
    NS_TEST_ASSERT_MSG_NE(globalRouting1, 0, "IPv6GlobalRouting should exist on node 1");

    // Add manual host routes for testing
    Ipv6Address dest("2001:db8:0:1:200:ff:fe00:2");
    Ipv6Address gateway("2001:db8:0:1:200:ff:fe00:1");
    globalRouting0->AddHostRouteTo(dest, gateway, 1);

    // Test route lookup
    uint32_t numRoutes = globalRouting0->GetNRoutes();
    NS_TEST_ASSERT_MSG_EQ(numRoutes, 1, "Should have 1 route installed");

    // Test route retrieval
    Ipv6RoutingTableEntry route = globalRouting0->GetRoute(0);
    NS_TEST_ASSERT_MSG_EQ(route.GetDest(), dest, "Route destination should match");
    NS_TEST_ASSERT_MSG_EQ(route.GetGateway(), gateway, "Route gateway should match");

    NS_LOG_INFO("Basic IPv6 Global Routing test passed");
}

// ECMP Test Implementation

Ipv6GlobalRoutingEcmpTest::Ipv6GlobalRoutingEcmpTest()
    : TestCase("IPv6 Global Routing ECMP")
{
}

Ipv6GlobalRoutingEcmpTest::~Ipv6GlobalRoutingEcmpTest()
{
}

void
Ipv6GlobalRoutingEcmpTest::DoRun()
{
    NS_LOG_FUNCTION(this);

    // Create node
    Ptr<Node> node = CreateObject<Node>();

    // Install internet stack
    InternetStackHelper internet;
    Ipv6GlobalRoutingHelper ipv6GlobalRouting;
    Ipv6ListRoutingHelper listRouting;
    listRouting.Add(ipv6GlobalRouting, 0);
    internet.SetRoutingHelper(listRouting);
    internet.Install(node);

    Ptr<Ipv6> ipv6 = node->GetObject<Ipv6>();
    Ptr<Ipv6GlobalRouting> globalRouting = 
        ipv6->GetRoutingProtocol()->GetObject<Ipv6GlobalRouting>();

    // Test ECMP attribute setting
    globalRouting->SetRandomEcmpRouting(true);
    NS_TEST_ASSERT_MSG_EQ(globalRouting->GetRandomEcmpRouting(), true, 
                         "Random ECMP should be enabled");

    globalRouting->SetRandomEcmpRouting(false);
    NS_TEST_ASSERT_MSG_EQ(globalRouting->GetRandomEcmpRouting(), false,
                         "Random ECMP should be disabled");

    // Add multiple routes to same destination (ECMP scenario)
    Ipv6Address dest("2001:db8:0:2::");
    Ipv6Prefix prefix(64);
    Ipv6Address gateway1("2001:db8:0:1::1");
    Ipv6Address gateway2("2001:db8:0:1::2");

    globalRouting->AddNetworkRouteTo(dest, prefix, gateway1, 1);
    globalRouting->AddNetworkRouteTo(dest, prefix, gateway2, 2);

    uint32_t numRoutes = globalRouting->GetNRoutes();
    NS_TEST_ASSERT_MSG_EQ(numRoutes, 2, "Should have 2 ECMP routes");

    NS_LOG_INFO("IPv6 Global Routing ECMP test passed");
}

// Network Test Implementation

Ipv6GlobalRoutingNetworkTest::Ipv6GlobalRoutingNetworkTest()
    : TestCase("IPv6 Global Routing Network")
{
}

Ipv6GlobalRoutingNetworkTest::~Ipv6GlobalRoutingNetworkTest()
{
}

void
Ipv6GlobalRoutingNetworkTest::DoRun()
{
    NS_LOG_FUNCTION(this);

    // Create 3-node linear topology: n0 -- n1 -- n2
    NodeContainer nodes;
    nodes.Create(3);

    // Install internet stack
    InternetStackHelper internet;
    Ipv6GlobalRoutingHelper ipv6GlobalRouting;
    Ipv6ListRoutingHelper listRouting;
    listRouting.Add(ipv6GlobalRouting, 0);
    internet.SetRoutingHelper(listRouting);
    internet.Install(nodes);

    // Create links
    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("10Mbps"));
    p2p.SetChannelAttribute("Delay", StringValue("1ms"));

    NetDeviceContainer devices01 = p2p.Install(nodes.Get(0), nodes.Get(1));
    NetDeviceContainer devices12 = p2p.Install(nodes.Get(1), nodes.Get(2));

    // Assign IPv6 addresses
    Ipv6AddressHelper addresses;
    
    addresses.SetBase("2001:db8:0:1::", Ipv6Prefix(64));
    Ipv6InterfaceContainer interfaces01 = addresses.Assign(devices01);
    
    addresses.SetBase("2001:db8:0:2::", Ipv6Prefix(64));
    Ipv6InterfaceContainer interfaces12 = addresses.Assign(devices12);

    // Get routing objects
    Ptr<Ipv6GlobalRouting> globalRouting0 = 
        nodes.Get(0)->GetObject<Ipv6>()->GetRoutingProtocol()->GetObject<Ipv6GlobalRouting>();
    Ptr<Ipv6GlobalRouting> globalRouting1 = 
        nodes.Get(1)->GetObject<Ipv6>()->GetRoutingProtocol()->GetObject<Ipv6GlobalRouting>();
    Ptr<Ipv6GlobalRouting> globalRouting2 = 
        nodes.Get(2)->GetObject<Ipv6>()->GetRoutingProtocol()->GetObject<Ipv6GlobalRouting>();

    NS_TEST_ASSERT_MSG_NE(globalRouting0, 0, "Node 0 should have global routing");
    NS_TEST_ASSERT_MSG_NE(globalRouting1, 0, "Node 1 should have global routing");
    NS_TEST_ASSERT_MSG_NE(globalRouting2, 0, "Node 2 should have global routing");

    // Manually add some network routes for testing
    // Route from n0 to n2 network via n1
    Ipv6Address net2("2001:db8:0:2::");
    Ipv6Prefix prefix64(64);
    Ipv6Address gateway01 = interfaces01.GetAddress(1, 1); // n1's address on link 0-1
    
    globalRouting0->AddNetworkRouteTo(net2, prefix64, gateway01, 1);

    // Verify route installation
    uint32_t numRoutes = globalRouting0->GetNRoutes();
    NS_TEST_ASSERT_MSG_GE(numRoutes, 1, "Should have at least 1 network route");

    NS_LOG_INFO("IPv6 Global Routing Network test passed");
}

// Unified Address Global Routing Test Implementation

AddressGlobalRoutingTest::AddressGlobalRoutingTest()
    : TestCase("Unified Address Global Routing")
{
}

AddressGlobalRoutingTest::~AddressGlobalRoutingTest()
{
}

void
AddressGlobalRoutingTest::DoRun()
{
    NS_LOG_FUNCTION(this);

    // Test the unified address-based routing infrastructure
    Ptr<AddressGlobalRouting> routing = CreateObject<AddressGlobalRouting>();

    // Test IPv4 route addition
    Ipv4Address ipv4Dest("10.1.1.1");
    Ipv4Address ipv4Gateway("10.1.1.254");
    Address dest4 = ipv4Dest.ConvertTo();
    Address gateway4 = ipv4Gateway.ConvertTo();
    
    routing->AddHostRouteTo(dest4, gateway4, 1);

    // Test IPv6 route addition
    Ipv6Address ipv6Dest("2001:db8::1");
    Ipv6Address ipv6Gateway("2001:db8::254");
    Address dest6 = ipv6Dest.ConvertTo();
    Address gateway6 = ipv6Gateway.ConvertTo();
    
    routing->AddHostRouteTo(dest6, gateway6, 2);

    // Test route counting
    uint32_t numRoutes = routing->GetNRoutes();
    NS_TEST_ASSERT_MSG_EQ(numRoutes, 2, "Should have 2 routes (1 IPv4, 1 IPv6)");

    // Test route retrieval
    AddressRoutingTableEntry route0 = routing->GetRoute(0);
    AddressRoutingTableEntry route1 = routing->GetRoute(1);

    NS_TEST_ASSERT_MSG_EQ(route0.GetInterface(), 1, "First route interface should be 1");
    NS_TEST_ASSERT_MSG_EQ(route1.GetInterface(), 2, "Second route interface should be 2");

    // Test route lookup
    AddressRoutingTableEntry foundRoute4 = routing->LookupRoute(dest4);
    AddressRoutingTableEntry foundRoute6 = routing->LookupRoute(dest6);

    NS_TEST_ASSERT_MSG_EQ(foundRoute4.GetInterface(), 1, "IPv4 route should be found");
    NS_TEST_ASSERT_MSG_EQ(foundRoute6.GetInterface(), 2, "IPv6 route should be found");

    // Test template specialization lookup
    AddressRoutingTableEntry fastRoute4 = routing->LookupRouteFast<Ipv4Address>(ipv4Dest);
    AddressRoutingTableEntry fastRoute6 = routing->LookupRouteFast<Ipv6Address>(ipv6Dest);

    NS_TEST_ASSERT_MSG_EQ(fastRoute4.GetInterface(), 1, "IPv4 fast lookup should work");
    NS_TEST_ASSERT_MSG_EQ(fastRoute6.GetInterface(), 2, "IPv6 fast lookup should work");

    // Test ECMP functionality
    routing->SetRandomEcmpRouting(true);
    NS_TEST_ASSERT_MSG_EQ(routing->GetRandomEcmpRouting(), true, "Random ECMP should be enabled");

    // Test network routes
    routing->AddNetworkRouteTo(dest6, 64, gateway6, 3);
    NS_TEST_ASSERT_MSG_EQ(routing->GetNRoutes(), 3, "Should have 3 routes after network route addition");

    // Test route clearing
    routing->ClearRoutes();
    NS_TEST_ASSERT_MSG_EQ(routing->GetNRoutes(), 0, "Should have 0 routes after clearing");

    NS_LOG_INFO("Unified Address Global Routing test passed");
}

} // namespace ns3