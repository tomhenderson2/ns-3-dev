/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#ifndef IPV6_GLOBAL_ROUTING_H
#define IPV6_GLOBAL_ROUTING_H

#include "address-global-routing.h"
#include "ns3/ipv6-routing-protocol.h"
#include "ns3/ipv6-address.h"
#include "ns3/ipv6-header.h"
#include "ns3/ipv6-route.h"
#include "ns3/ipv6-routing-table-entry.h"
#include "ns3/ptr.h"
#include "ns3/ipv6.h"
#include "ns3/boolean.h"

namespace ns3
{

class Ipv6Route;
class NetDevice;
class Packet;

/**
 * \ingroup ipv6Routing
 * \brief IPv6 global routing protocol using unified address infrastructure
 *
 * This class implements IPv6 global routing by extending the unified
 * AddressGlobalRouting infrastructure. It provides the standard IPv6
 * routing protocol interface while leveraging the protocol-agnostic
 * route storage and lookup mechanisms.
 */
class Ipv6GlobalRouting : public Ipv6RoutingProtocol
{
public:
    /**
     * \brief Get the type ID.
     * \return the object TypeId
     */
    static TypeId GetTypeId();

    Ipv6GlobalRouting();
    virtual ~Ipv6GlobalRouting();

    // Inherited from Ipv6RoutingProtocol
    Ptr<Ipv6Route> RouteOutput(Ptr<Packet> p, const Ipv6Header& header,
                               Ptr<NetDevice> oif, Socket::SocketErrno& sockerr) override;

    bool RouteInput(Ptr<const Packet> p, const Ipv6Header& header,
                    Ptr<const NetDevice> idev,
                    const UnicastForwardCallback& ucb, const MulticastForwardCallback& mcb,
                    const LocalDeliverCallback& lcb, const ErrorCallback& ecb) override;

    void NotifyInterfaceUp(uint32_t interface) override;
    void NotifyInterfaceDown(uint32_t interface) override;
    void NotifyAddAddress(uint32_t interface, Ipv6InterfaceAddress address) override;
    void NotifyRemoveAddress(uint32_t interface, Ipv6InterfaceAddress address) override;
    void NotifyAddRoute(Ipv6Address dst, Ipv6Prefix mask, Ipv6Address nextHop,
                       uint32_t interface, Ipv6Address prefixToUse = Ipv6Address::GetZero()) override;
    void NotifyRemoveRoute(Ipv6Address dst, Ipv6Prefix mask, Ipv6Address nextHop,
                          uint32_t interface, Ipv6Address prefixToUse = Ipv6Address::GetZero()) override;
    void SetIpv6(Ptr<Ipv6> ipv6) override;
    void PrintRoutingTable(Ptr<OutputStreamWrapper> stream, Time::Unit unit = Time::S) const override;

    /**
     * \brief Add a host route to the global routing table
     * \param dest IPv6 destination address
     * \param interface Outgoing interface index
     */
    void AddHostRouteTo(Ipv6Address dest, uint32_t interface);

    /**
     * \brief Add a host route to the global routing table via gateway
     * \param dest IPv6 destination address  
     * \param nextHop IPv6 address of next hop gateway
     * \param interface Outgoing interface index
     */
    void AddHostRouteTo(Ipv6Address dest, Ipv6Address nextHop, uint32_t interface);

    /**
     * \brief Add a network route to the global routing table
     * \param network IPv6 network address
     * \param networkPrefix IPv6 network prefix
     * \param interface Outgoing interface index
     */
    void AddNetworkRouteTo(Ipv6Address network, Ipv6Prefix networkPrefix, uint32_t interface);

    /**
     * \brief Add a network route to the global routing table via gateway
     * \param network IPv6 network address
     * \param networkPrefix IPv6 network prefix  
     * \param nextHop IPv6 address of next hop gateway
     * \param interface Outgoing interface index
     */
    void AddNetworkRouteTo(Ipv6Address network, Ipv6Prefix networkPrefix,
                          Ipv6Address nextHop, uint32_t interface);

    /**
     * \brief Add an external AS route to the global routing table
     * \param network IPv6 network address
     * \param networkPrefix IPv6 network prefix
     * \param nextHop IPv6 address of next hop gateway
     * \param interface Outgoing interface index
     */
    void AddASExternalRouteTo(Ipv6Address network, Ipv6Prefix networkPrefix,
                             Ipv6Address nextHop, uint32_t interface);

    /**
     * \brief Get the number of individual unicast routes  
     * \return number of entries in the routing table
     */
    uint32_t GetNRoutes() const;

    /**
     * \brief Get a route from the global unicast routing table
     * \param i index of route to retrieve (< GetNRoutes())
     * \return IPv6 routing table entry indexed by i
     */
    Ipv6RoutingTableEntry GetRoute(uint32_t i) const;

    /**
     * \brief Remove a route from the global unicast routing table
     * \param i index of route to remove
     */
    void RemoveRoute(uint32_t i);

    /**
     * \brief Set the random ECMP routing mode
     * \param randomEcmpRouting true for random ECMP, false for deterministic
     */
    void SetRandomEcmpRouting(bool randomEcmpRouting);

    /**
     * \brief Get the random ECMP routing mode
     * \return true if random ECMP is enabled
     */
    bool GetRandomEcmpRouting() const;

protected:
    void DoDispose() override;

private:
    /**
     * \brief Lookup in the forwarding table for destination
     * \param dest destination address
     * \param oif output interface to restrict search to (optional)
     * \return IPv6 route entry for the destination
     */
    Ptr<Ipv6Route> LookupGlobal(Ipv6Address dest, Ptr<NetDevice> oif = 0);

    /**
     * \brief Convert unified route entry to IPv6 route
     * \param entry Unified route entry from address global routing
     * \param dest Destination address for the route
     * \return IPv6 route object
     */
    Ptr<Ipv6Route> CreateRoute(const AddressRoutingTableEntry& entry, Ipv6Address dest);

    Ptr<AddressGlobalRouting> m_globalRouting;  //!< Unified routing table
    Ptr<Ipv6> m_ipv6;                          //!< IPv6 protocol instance
    bool m_respondToInterfaceEvents;            //!< Respond to interface up/down events
};

} // namespace ns3

#endif /* IPV6_GLOBAL_ROUTING_H */