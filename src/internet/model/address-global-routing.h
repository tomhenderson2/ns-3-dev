/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#ifndef ADDRESS_GLOBAL_ROUTING_H
#define ADDRESS_GLOBAL_ROUTING_H

#include "ns3/address.h"
#include "ns3/object.h"
#include "ns3/packet.h"
#include "ns3/socket.h"
#include "ns3/random-variable-stream.h"
#include "ns3/ipv4-address.h"
#include "ns3/ipv6-address.h"
#include "ns3/net-device.h"
#include <unordered_map>
#include <vector>

namespace ns3
{

/**
 * \ingroup globalrouting
 * \brief Unified routing table entry supporting multiple address families
 *
 * This class provides a unified representation for routing table entries
 * that can work with IPv4, IPv6, or any other address type. It uses
 * the polymorphic Address class for protocol independence while maintaining
 * performance through template specializations.
 */
class AddressRoutingTableEntry
{
public:
    /**
     * \brief Default constructor
     */
    AddressRoutingTableEntry();

    /**
     * \brief Create a directly connected route entry
     * \param dest Destination address/network
     * \param prefixLength Prefix length for the destination
     * \param interface Output interface for this route
     */
    AddressRoutingTableEntry(const Address& dest, uint8_t prefixLength, uint32_t interface);

    /**
     * \brief Create a route entry via gateway
     * \param dest Destination address/network
     * \param prefixLength Prefix length for the destination
     * \param gateway Gateway address for this route
     * \param interface Output interface for this route
     */
    AddressRoutingTableEntry(const Address& dest, uint8_t prefixLength, 
                            const Address& gateway, uint32_t interface);

    /**
     * \brief Create IPv4 routing table entry (convenience method)
     * \param dest IPv4 destination address
     * \param mask IPv4 network mask
     * \param gateway IPv4 gateway address (or Ipv4Address::GetAny() for direct)
     * \param interface Output interface
     * \return AddressRoutingTableEntry configured for IPv4
     */
    static AddressRoutingTableEntry CreateIPv4Route(Ipv4Address dest, Ipv4Mask mask,
                                                    Ipv4Address gateway, uint32_t interface);

    /**
     * \brief Create IPv6 routing table entry (convenience method)
     * \param dest IPv6 destination address
     * \param prefix IPv6 network prefix
     * \param gateway IPv6 gateway address (or Ipv6Address::GetAny() for direct)
     * \param interface Output interface
     * \return AddressRoutingTableEntry configured for IPv6
     */
    static AddressRoutingTableEntry CreateIPv6Route(Ipv6Address dest, Ipv6Prefix prefix,
                                                    Ipv6Address gateway, uint32_t interface);

    // Accessors
    Address GetDest() const;
    uint8_t GetPrefixLength() const;
    Address GetGateway() const;
    uint32_t GetInterface() const;
    uint8_t GetAddressType() const;

    /**
     * \brief Check if this route matches the given destination
     * \param dest Destination address to check
     * \return true if the destination matches this route's prefix
     */
    bool Matches(const Address& dest) const;

    /**
     * \brief Check if this is a host route (full prefix length)
     * \return true if this is a host route
     */
    bool IsHost() const;

    /**
     * \brief Check if this is a gateway route
     * \return true if route uses a gateway, false if directly connected
     */
    bool IsGateway() const;

private:
    Address m_dest;              //!< Destination address/network
    uint8_t m_prefixLength;      //!< Prefix length (universal concept)
    Address m_gateway;           //!< Gateway address (empty for direct routes)
    uint32_t m_interface;        //!< Output interface index
    uint8_t m_addressType;       //!< Cached address type for performance
};

/**
 * \ingroup globalrouting
 * \brief Unified global routing protocol supporting multiple address families
 *
 * This class provides a single implementation that can handle IPv4, IPv6,
 * and potentially other address types. It uses Address polymorphism for
 * flexibility while providing template specializations for performance
 * in critical hot paths.
 */
class AddressGlobalRouting : public Object
{
public:
    /**
     * \brief Get the type ID.
     * \return the object TypeId
     */
    static TypeId GetTypeId();

    AddressGlobalRouting();
    virtual ~AddressGlobalRouting();

    /**
     * \brief Add a host route to the routing table
     * \param dest Destination host address
     * \param gateway Gateway address (may be empty for direct route)
     * \param interface Output interface index
     */
    void AddHostRouteTo(const Address& dest, const Address& gateway, uint32_t interface);

    /**
     * \brief Add a network route to the routing table
     * \param dest Destination network address
     * \param prefixLength Network prefix length
     * \param gateway Gateway address (may be empty for direct route)
     * \param interface Output interface index
     */
    void AddNetworkRouteTo(const Address& dest, uint8_t prefixLength,
                          const Address& gateway, uint32_t interface);

    /**
     * \brief Add an external AS route to the routing table
     * \param dest Destination network address
     * \param prefixLength Network prefix length
     * \param gateway Gateway address
     * \param interface Output interface index
     */
    void AddASExternalRouteTo(const Address& dest, uint8_t prefixLength,
                             const Address& gateway, uint32_t interface);

    /**
     * \brief Look up a route for the given destination
     * \param dest Destination address
     * \param oif Output interface preference (may be null)
     * \return Route entry, or invalid entry if no route found
     */
    AddressRoutingTableEntry LookupRoute(const Address& dest, Ptr<NetDevice> oif = 0) const;

    /**
     * \brief Template specialization for IPv4 route lookup (hot path optimization)
     * \param dest IPv4 destination address
     * \param oif Output interface preference
     * \return IPv4 routing table entry
     */
    template<typename AddressType>
    AddressRoutingTableEntry LookupRouteFast(const AddressType& dest, Ptr<NetDevice> oif = 0) const;

    /**
     * \brief Get number of routes in the table
     * \return Total number of routes
     */
    uint32_t GetNRoutes() const;

    /**
     * \brief Get route by index
     * \param index Route index
     * \return Route entry at the specified index
     */
    AddressRoutingTableEntry GetRoute(uint32_t index) const;

    /**
     * \brief Clear all routes
     */
    void ClearRoutes();

    /**
     * \brief Enable/disable random ECMP route selection
     * \param enabled true to enable random selection among equal routes
     */
    void SetRandomEcmpRouting(bool enabled);

    /**
     * \brief Get ECMP randomization setting
     * \return true if random ECMP is enabled
     */
    bool GetRandomEcmpRouting() const;

protected:
    /**
     * \brief Internal route lookup with ECMP handling
     * \param dest Destination address
     * \param oif Output interface preference
     * \return Route entry or invalid entry if not found
     */
    AddressRoutingTableEntry LookupGlobal(const Address& dest, Ptr<NetDevice> oif = 0) const;

    /**
     * \brief Select route from multiple equal-cost candidates
     * \param candidates Vector of equal-cost route candidates
     * \return Selected route entry
     */
    AddressRoutingTableEntry SelectEcmpRoute(const std::vector<AddressRoutingTableEntry>& candidates) const;

private:
    // Route storage optimized for different access patterns
    std::vector<AddressRoutingTableEntry> m_hostRoutes;        //!< Host routes (most specific)
    std::vector<AddressRoutingTableEntry> m_networkRoutes;     //!< Network routes
    std::vector<AddressRoutingTableEntry> m_ASexternalRoutes;  //!< External AS routes
    
    // Performance optimization: hash table for common lookups
    mutable std::unordered_map<uint64_t, AddressRoutingTableEntry> m_routeCache;
    mutable bool m_cacheValid;  //!< Cache validity flag

    bool m_randomEcmpRouting;                          //!< Random ECMP route selection
    mutable Ptr<UniformRandomVariable> m_rand;         //!< Random number generator for ECMP
};

/**
 * \brief Template specialization for IPv4 fast lookup
 */
template<>
AddressRoutingTableEntry AddressGlobalRouting::LookupRouteFast<Ipv4Address>(
    const Ipv4Address& dest, Ptr<NetDevice> oif) const;

/**
 * \brief Template specialization for IPv6 fast lookup  
 */
template<>
AddressRoutingTableEntry AddressGlobalRouting::LookupRouteFast<Ipv6Address>(
    const Ipv6Address& dest, Ptr<NetDevice> oif) const;

} // namespace ns3

#endif /* ADDRESS_GLOBAL_ROUTING_H */