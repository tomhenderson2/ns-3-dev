/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ipv6-global-routing.h"
#include "ns3/log.h"
#include "ns3/simulator.h"
#include "ns3/net-device.h"
#include "ns3/channel.h"
#include "ns3/node.h"
#include "ns3/ipv6-route.h"
#include "ns3/output-stream-wrapper.h"
#include "ns3/names.h"
#include "ns3/ipv6-routing-table-entry.h"
#include "ns3/boolean.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("Ipv6GlobalRouting");

NS_OBJECT_ENSURE_REGISTERED(Ipv6GlobalRouting);

TypeId
Ipv6GlobalRouting::GetTypeId()
{
    static TypeId tid = TypeId("ns3::Ipv6GlobalRouting")
                            .SetParent<Ipv6RoutingProtocol>()
                            .SetGroupName("Internet")
                            .AddConstructor<Ipv6GlobalRouting>()
                            .AddAttribute("RandomEcmpRouting",
                                         "Set to true if packets are randomly routed among ECMP; "
                                         "set to false for deterministic routing",
                                         BooleanValue(false),
                                         MakeBooleanAccessor(&Ipv6GlobalRouting::SetRandomEcmpRouting,
                                                           &Ipv6GlobalRouting::GetRandomEcmpRouting),
                                         MakeBooleanChecker())
                            .AddAttribute("RespondToInterfaceEvents",
                                         "Set to true if you want to dynamically recompute "
                                         "the global routes upon Interface notification events "
                                         "(up/down, or add/remove address)",
                                         BooleanValue(false),
                                         MakeBooleanAccessor(&Ipv6GlobalRouting::m_respondToInterfaceEvents),
                                         MakeBooleanChecker());
    return tid;
}

Ipv6GlobalRouting::Ipv6GlobalRouting()
    : m_respondToInterfaceEvents(false)
{
    NS_LOG_FUNCTION(this);
    m_globalRouting = CreateObject<AddressGlobalRouting>();
}

Ipv6GlobalRouting::~Ipv6GlobalRouting()
{
    NS_LOG_FUNCTION(this);
}

void
Ipv6GlobalRouting::DoDispose()
{
    NS_LOG_FUNCTION(this);
    m_globalRouting = 0;
    m_ipv6 = 0;
    Ipv6RoutingProtocol::DoDispose();
}

Ptr<Ipv6Route>
Ipv6GlobalRouting::RouteOutput(Ptr<Packet> p, const Ipv6Header& header,
                              Ptr<NetDevice> oif, Socket::SocketErrno& sockerr)
{
    NS_LOG_FUNCTION(this << p << &header << oif << &sockerr);

    Ipv6Address destination = header.GetDestination();
    
    NS_LOG_LOGIC("Looking for route for destination " << destination);
    
    Ptr<Ipv6Route> rtentry = LookupGlobal(destination, oif);
    
    if (rtentry)
    {
        sockerr = Socket::ERROR_NOTERROR;
    }
    else
    {
        sockerr = Socket::ERROR_NOROUTETOHOST;
    }
    
    return rtentry;
}

bool
Ipv6GlobalRouting::RouteInput(Ptr<const Packet> p, const Ipv6Header& header,
                             Ptr<const NetDevice> idev,
                             const UnicastForwardCallback& ucb, const MulticastForwardCallback& mcb,
                             const LocalDeliverCallback& lcb, const ErrorCallback& ecb)
{
    NS_LOG_FUNCTION(this << p << &header << &idev << &ucb << &mcb << &lcb << &ecb);
    
    NS_ASSERT(m_ipv6);
    NS_ASSERT(m_ipv6->GetInterfaceForDevice(idev) >= 0);
    
    uint32_t iif = m_ipv6->GetInterfaceForDevice(idev);
    Ipv6Address dst = header.GetDestination();
    
    // Check if this is for local delivery (follow IPv4 global routing pattern)
    if (m_ipv6->GetInterfaceForAddress(dst) >= 0)
    {
        if (!lcb.IsNull())
        {
            NS_LOG_LOGIC("Local delivery to " << dst);
            lcb(p, header, iif);
            return true;
        }
        else
        {
            // The local delivery callback is null.  This may be a multicast
            // or broadcast packet, so return false so that another
            // multicast routing protocol can handle it.
            return false;
        }
    }
    
    // Check if forwarding is enabled for this interface
    if (m_ipv6->IsForwarding(iif) == false)
    {
        NS_LOG_LOGIC("Forwarding disabled for this interface");
        ecb(p, header, Socket::ERROR_NOROUTETOHOST);
        return true;
    }
    
    // Forwarding case
    NS_LOG_LOGIC("Looking for forwarding route for " << dst);
    Ptr<Ipv6Route> rtentry = LookupGlobal(dst);
    
    if (rtentry)
    {
        NS_LOG_LOGIC("Found unicast destination - calling unicast callback");
        ucb(idev, rtentry, p, header);
        return true;
    }
    else
    {
        NS_LOG_LOGIC("Did not find unicast destination - returning false");
        return false; // Let other routing protocols try
    }
}

Ptr<Ipv6Route>
Ipv6GlobalRouting::LookupGlobal(Ipv6Address dest, Ptr<NetDevice> oif)
{
    NS_LOG_FUNCTION(this << dest << oif);
    
    // Use fast template lookup for IPv6
    AddressRoutingTableEntry entry = m_globalRouting->LookupRouteFast<Ipv6Address>(dest, oif);
    
    if (entry.GetDest().IsInvalid())
    {
        NS_LOG_LOGIC("No route found for " << dest);
        return 0;
    }
    
    return CreateRoute(entry, dest);
}

Ptr<Ipv6Route>
Ipv6GlobalRouting::CreateRoute(const AddressRoutingTableEntry& entry, Ipv6Address dest)
{
    NS_LOG_FUNCTION(this << &entry << dest);
    
    Ptr<Ipv6Route> route = Create<Ipv6Route>();
    
    route->SetDestination(dest);
    route->SetOutputDevice(m_ipv6->GetNetDevice(entry.GetInterface()));
    
    if (entry.IsGateway())
    {
        // Route via gateway
        Ipv6Address gateway = Ipv6Address::ConvertFrom(entry.GetGateway());
        route->SetGateway(gateway);
    }
    else
    {
        // Direct route
        route->SetGateway(Ipv6Address::GetZero());
    }
    
    return route;
}

void
Ipv6GlobalRouting::NotifyInterfaceUp(uint32_t i)
{
    NS_LOG_FUNCTION(this << i);
    
    if (m_respondToInterfaceEvents && Simulator::IsFinished() == false)
    {
        // Trigger global route recomputation
        // This would need to be implemented in the global route manager
        NS_LOG_INFO("Interface " << i << " up - recomputation needed");
    }
}

void
Ipv6GlobalRouting::NotifyInterfaceDown(uint32_t i)
{
    NS_LOG_FUNCTION(this << i);
    
    if (m_respondToInterfaceEvents && Simulator::IsFinished() == false)
    {
        // Trigger global route recomputation
        NS_LOG_INFO("Interface " << i << " down - recomputation needed");
    }
}

void
Ipv6GlobalRouting::NotifyAddAddress(uint32_t interface, Ipv6InterfaceAddress address)
{
    NS_LOG_FUNCTION(this << interface << address);
    
    if (m_respondToInterfaceEvents && Simulator::IsFinished() == false)
    {
        // Trigger global route recomputation
        NS_LOG_INFO("Address added to interface " << interface << " - recomputation needed");
    }
}

void
Ipv6GlobalRouting::NotifyRemoveAddress(uint32_t interface, Ipv6InterfaceAddress address)
{
    NS_LOG_FUNCTION(this << interface << address);
    
    if (m_respondToInterfaceEvents && Simulator::IsFinished() == false)
    {
        // Trigger global route recomputation
        NS_LOG_INFO("Address removed from interface " << interface << " - recomputation needed");
    }
}

void
Ipv6GlobalRouting::NotifyAddRoute(Ipv6Address dst, Ipv6Prefix mask, Ipv6Address nextHop,
                                 uint32_t interface, Ipv6Address prefixToUse)
{
    NS_LOG_FUNCTION(this << dst << mask << nextHop << interface << prefixToUse);
    // Global routing doesn't respond to manual route additions
}

void
Ipv6GlobalRouting::NotifyRemoveRoute(Ipv6Address dst, Ipv6Prefix mask, Ipv6Address nextHop,
                                    uint32_t interface, Ipv6Address prefixToUse)
{
    NS_LOG_FUNCTION(this << dst << mask << nextHop << interface << prefixToUse);
    // Global routing doesn't respond to manual route removals
}

void
Ipv6GlobalRouting::SetIpv6(Ptr<Ipv6> ipv6)
{
    NS_LOG_FUNCTION(this << ipv6);
    NS_ASSERT(m_ipv6 == nullptr);
    m_ipv6 = ipv6;
}

void
Ipv6GlobalRouting::AddHostRouteTo(Ipv6Address dest, uint32_t interface)
{
    NS_LOG_FUNCTION(this << dest << interface);
    Address destAddr = dest.ConvertTo();
    Address gatewayAddr; // Invalid address for direct route
    m_globalRouting->AddHostRouteTo(destAddr, gatewayAddr, interface);
}

void
Ipv6GlobalRouting::AddHostRouteTo(Ipv6Address dest, Ipv6Address nextHop, uint32_t interface)
{
    NS_LOG_FUNCTION(this << dest << nextHop << interface);
    Address destAddr = dest.ConvertTo();
    Address gatewayAddr = nextHop.ConvertTo();
    m_globalRouting->AddHostRouteTo(destAddr, gatewayAddr, interface);
}

void
Ipv6GlobalRouting::AddNetworkRouteTo(Ipv6Address network, Ipv6Prefix networkPrefix, uint32_t interface)
{
    NS_LOG_FUNCTION(this << network << networkPrefix << interface);
    Address networkAddr = network.ConvertTo();
    Address gatewayAddr; // Invalid address for direct route
    m_globalRouting->AddNetworkRouteTo(networkAddr, networkPrefix.GetPrefixLength(), gatewayAddr, interface);
}

void
Ipv6GlobalRouting::AddNetworkRouteTo(Ipv6Address network, Ipv6Prefix networkPrefix,
                                    Ipv6Address nextHop, uint32_t interface)
{
    NS_LOG_FUNCTION(this << network << networkPrefix << nextHop << interface);
    Address networkAddr = network.ConvertTo();
    Address gatewayAddr = nextHop.ConvertTo();
    m_globalRouting->AddNetworkRouteTo(networkAddr, networkPrefix.GetPrefixLength(), gatewayAddr, interface);
}

void
Ipv6GlobalRouting::AddASExternalRouteTo(Ipv6Address network, Ipv6Prefix networkPrefix,
                                       Ipv6Address nextHop, uint32_t interface)
{
    NS_LOG_FUNCTION(this << network << networkPrefix << nextHop << interface);
    Address networkAddr = network.ConvertTo();
    Address gatewayAddr = nextHop.ConvertTo();
    m_globalRouting->AddASExternalRouteTo(networkAddr, networkPrefix.GetPrefixLength(), gatewayAddr, interface);
}

uint32_t
Ipv6GlobalRouting::GetNRoutes() const
{
    NS_LOG_FUNCTION(this);
    return m_globalRouting->GetNRoutes();
}

Ipv6RoutingTableEntry
Ipv6GlobalRouting::GetRoute(uint32_t i) const
{
    NS_LOG_FUNCTION(this << i);
    
    AddressRoutingTableEntry entry = m_globalRouting->GetRoute(i);
    
    // Convert unified entry back to IPv6 entry
    Ipv6Address dest = Ipv6Address::ConvertFrom(entry.GetDest());
    Ipv6Prefix prefix(entry.GetPrefixLength());
    
    if (entry.IsGateway())
    {
        Ipv6Address nextHop = Ipv6Address::ConvertFrom(entry.GetGateway());
        return Ipv6RoutingTableEntry::CreateNetworkRouteTo(dest, prefix, nextHop, entry.GetInterface());
    }
    else
    {
        return Ipv6RoutingTableEntry::CreateNetworkRouteTo(dest, prefix, entry.GetInterface());
    }
}

void
Ipv6GlobalRouting::RemoveRoute(uint32_t i)
{
    NS_LOG_FUNCTION(this << i);
    NS_FATAL_ERROR("Ipv6GlobalRouting::RemoveRoute not implemented");
}

void
Ipv6GlobalRouting::SetRandomEcmpRouting(bool randomEcmpRouting)
{
    NS_LOG_FUNCTION(this << randomEcmpRouting);
    m_globalRouting->SetRandomEcmpRouting(randomEcmpRouting);
}

bool
Ipv6GlobalRouting::GetRandomEcmpRouting() const
{
    return m_globalRouting->GetRandomEcmpRouting();
}

void
Ipv6GlobalRouting::PrintRoutingTable(Ptr<OutputStreamWrapper> stream, Time::Unit unit) const
{
    NS_LOG_FUNCTION(this << stream);
    
    std::ostream* os = stream->GetStream();
    *os << "Node: " << m_ipv6->GetObject<Node>()->GetId()
        << ", Time: " << Now().As(unit)
        << ", Local time: " << GetObject<Node>()->GetLocalTime().As(unit)
        << ", Ipv6GlobalRouting table" << std::endl;
        
    if (GetNRoutes() > 0)
    {
        *os << "Destination                      Gateway                         Interface    Prefix" << std::endl;
        for (uint32_t j = 0; j < GetNRoutes(); j++)
        {
            Ipv6RoutingTableEntry route = GetRoute(j);
            *os << route.GetDest() << "       ";
            *os << route.GetGateway() << "       ";
            *os << route.GetInterface() << "         ";
            *os << route.GetDestNetworkPrefix() << std::endl;
        }
    }
    else
    {
        *os << "  No IPv6 routes" << std::endl;
    }
    *os << std::endl;
}

} // namespace ns3