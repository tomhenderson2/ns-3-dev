/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "address-global-routing.h"
#include "ns3/log.h"
#include "ns3/ipv4-address.h"
#include "ns3/ipv6-address.h"
#include "ns3/assert.h"
#include "ns3/fatal-error.h"
#include "ns3/boolean.h"
#include <algorithm>
#include <functional>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("AddressGlobalRouting");

NS_OBJECT_ENSURE_REGISTERED(AddressGlobalRouting);

//
// AddressRoutingTableEntry Implementation
//

AddressRoutingTableEntry::AddressRoutingTableEntry()
    : m_prefixLength(0),
      m_interface(0),
      m_addressType(0)
{
    NS_LOG_FUNCTION(this);
}

AddressRoutingTableEntry::AddressRoutingTableEntry(const Address& dest, uint8_t prefixLength, uint32_t interface)
    : m_dest(dest),
      m_prefixLength(prefixLength),
      m_interface(interface),
      m_addressType(0)
{
    NS_LOG_FUNCTION(this << dest << (uint32_t)prefixLength << interface);
    
    // Cache address type for performance
    if (Ipv4Address::IsMatchingType(dest))
    {
        m_addressType = 4;
    }
    else if (Ipv6Address::IsMatchingType(dest))
    {
        m_addressType = 6;
    }
    else
    {
        NS_FATAL_ERROR("Unsupported address type in routing entry");
    }
}

AddressRoutingTableEntry::AddressRoutingTableEntry(const Address& dest, uint8_t prefixLength,
                                                  const Address& gateway, uint32_t interface)
    : m_dest(dest),
      m_prefixLength(prefixLength),
      m_gateway(gateway),
      m_interface(interface),
      m_addressType(0)
{
    NS_LOG_FUNCTION(this << dest << (uint32_t)prefixLength << gateway << interface);
    
    // Validate address family consistency
    if (Ipv4Address::IsMatchingType(dest))
    {
        m_addressType = 4;
        if (!gateway.IsInvalid() && !Ipv4Address::IsMatchingType(gateway))
        {
            NS_FATAL_ERROR("IPv4 destination with non-IPv4 gateway");
        }
    }
    else if (Ipv6Address::IsMatchingType(dest))
    {
        m_addressType = 6;
        if (!gateway.IsInvalid() && !Ipv6Address::IsMatchingType(gateway))
        {
            NS_FATAL_ERROR("IPv6 destination with non-IPv6 gateway");
        }
    }
    else
    {
        NS_FATAL_ERROR("Unsupported address type in routing entry");
    }
}

AddressRoutingTableEntry
AddressRoutingTableEntry::CreateIPv4Route(Ipv4Address dest, Ipv4Mask mask,
                                          Ipv4Address gateway, uint32_t interface)
{
    NS_LOG_FUNCTION(dest << mask << gateway << interface);
    
    uint8_t prefixLength = mask.GetPrefixLength();
    Address destAddr = dest.ConvertTo();
    
    if (gateway == Ipv4Address::GetAny())
    {
        return AddressRoutingTableEntry(destAddr, prefixLength, interface);
    }
    else
    {
        Address gatewayAddr = gateway.ConvertTo();
        return AddressRoutingTableEntry(destAddr, prefixLength, gatewayAddr, interface);
    }
}

AddressRoutingTableEntry
AddressRoutingTableEntry::CreateIPv6Route(Ipv6Address dest, Ipv6Prefix prefix,
                                          Ipv6Address gateway, uint32_t interface)
{
    NS_LOG_FUNCTION(dest << prefix << gateway << interface);
    
    uint8_t prefixLength = prefix.GetPrefixLength();
    Address destAddr = dest.ConvertTo();
    
    if (gateway == Ipv6Address::GetAny())
    {
        return AddressRoutingTableEntry(destAddr, prefixLength, interface);
    }
    else
    {
        Address gatewayAddr = gateway.ConvertTo();
        return AddressRoutingTableEntry(destAddr, prefixLength, gatewayAddr, interface);
    }
}

Address
AddressRoutingTableEntry::GetDest() const
{
    return m_dest;
}

uint8_t
AddressRoutingTableEntry::GetPrefixLength() const
{
    return m_prefixLength;
}

Address
AddressRoutingTableEntry::GetGateway() const
{
    return m_gateway;
}

uint32_t
AddressRoutingTableEntry::GetInterface() const
{
    return m_interface;
}

uint8_t
AddressRoutingTableEntry::GetAddressType() const
{
    return m_addressType;
}

bool
AddressRoutingTableEntry::Matches(const Address& dest) const
{
    NS_LOG_FUNCTION(this << dest);
    
    // Quick type check using cached type
    if (m_addressType == 4 && Ipv4Address::IsMatchingType(dest))
    {
        // IPv4 prefix matching
        Ipv4Address ipv4Dest = Ipv4Address::ConvertFrom(dest);
        Ipv4Address ipv4Route = Ipv4Address::ConvertFrom(m_dest);
        std::string maskStr = "/" + std::to_string(m_prefixLength);
        Ipv4Mask mask(maskStr.c_str());
        return mask.IsMatch(ipv4Dest, ipv4Route);
    }
    else if (m_addressType == 6 && Ipv6Address::IsMatchingType(dest))
    {
        // IPv6 prefix matching
        Ipv6Address ipv6Dest = Ipv6Address::ConvertFrom(dest);
        Ipv6Address ipv6Route = Ipv6Address::ConvertFrom(m_dest);
        Ipv6Prefix prefix(m_prefixLength);
        return prefix.IsMatch(ipv6Route, ipv6Dest);
    }
    
    return false;
}

bool
AddressRoutingTableEntry::IsHost() const
{
    if (m_addressType == 4)
    {
        return m_prefixLength == 32;
    }
    else if (m_addressType == 6)
    {
        return m_prefixLength == 128;
    }
    return false;
}

bool
AddressRoutingTableEntry::IsGateway() const
{
    return !m_gateway.IsInvalid();
}

//
// AddressGlobalRouting Implementation
//

TypeId
AddressGlobalRouting::GetTypeId()
{
    static TypeId tid = TypeId("ns3::AddressGlobalRouting")
                            .SetParent<Object>()
                            .SetGroupName("Internet")
                            .AddConstructor<AddressGlobalRouting>()
                            .AddAttribute("RandomEcmpRouting",
                                         "Set to true if packets are randomly routed among ECMP; "
                                         "set to false for deterministic routing",
                                         BooleanValue(false),
                                         MakeBooleanAccessor(&AddressGlobalRouting::m_randomEcmpRouting),
                                         MakeBooleanChecker());
    return tid;
}

AddressGlobalRouting::AddressGlobalRouting()
    : m_cacheValid(false),
      m_randomEcmpRouting(false)
{
    NS_LOG_FUNCTION(this);
    m_rand = CreateObject<UniformRandomVariable>();
}

AddressGlobalRouting::~AddressGlobalRouting()
{
    NS_LOG_FUNCTION(this);
}

void
AddressGlobalRouting::AddHostRouteTo(const Address& dest, const Address& gateway, uint32_t interface)
{
    NS_LOG_FUNCTION(this << dest << gateway << interface);
    
    uint8_t maxPrefix = Ipv4Address::IsMatchingType(dest) ? 32 : 128;
    AddressRoutingTableEntry route(dest, maxPrefix, gateway, interface);
    m_hostRoutes.push_back(route);
    m_cacheValid = false;
}

void
AddressGlobalRouting::AddNetworkRouteTo(const Address& dest, uint8_t prefixLength,
                                       const Address& gateway, uint32_t interface)
{
    NS_LOG_FUNCTION(this << dest << (uint32_t)prefixLength << gateway << interface);
    
    AddressRoutingTableEntry route(dest, prefixLength, gateway, interface);
    m_networkRoutes.push_back(route);
    m_cacheValid = false;
}

void
AddressGlobalRouting::AddASExternalRouteTo(const Address& dest, uint8_t prefixLength,
                                          const Address& gateway, uint32_t interface)
{
    NS_LOG_FUNCTION(this << dest << (uint32_t)prefixLength << gateway << interface);
    
    AddressRoutingTableEntry route(dest, prefixLength, gateway, interface);
    m_ASexternalRoutes.push_back(route);
    m_cacheValid = false;
}

AddressRoutingTableEntry
AddressGlobalRouting::LookupRoute(const Address& dest, Ptr<NetDevice> oif) const
{
    NS_LOG_FUNCTION(this << dest << oif);
    return LookupGlobal(dest, oif);
}

AddressRoutingTableEntry
AddressGlobalRouting::LookupGlobal(const Address& dest, Ptr<NetDevice> oif) const
{
    NS_LOG_FUNCTION(this << dest << oif);
    
    std::vector<AddressRoutingTableEntry> candidates;
    
    // Search host routes first (highest priority)
    for (const auto& route : m_hostRoutes)
    {
        if (route.Matches(dest))
        {
            candidates.push_back(route);
        }
    }
    
    if (!candidates.empty())
    {
        return SelectEcmpRoute(candidates);
    }
    
    // Search network routes second
    for (const auto& route : m_networkRoutes)
    {
        if (route.Matches(dest))
        {
            candidates.push_back(route);
        }
    }
    
    if (!candidates.empty())
    {
        return SelectEcmpRoute(candidates);
    }
    
    // Search external AS routes last
    for (const auto& route : m_ASexternalRoutes)
    {
        if (route.Matches(dest))
        {
            candidates.push_back(route);
        }
    }
    
    if (!candidates.empty())
    {
        return SelectEcmpRoute(candidates);
    }
    
    // No route found
    NS_LOG_DEBUG("No route found for destination " << dest);
    return AddressRoutingTableEntry();
}

AddressRoutingTableEntry
AddressGlobalRouting::SelectEcmpRoute(const std::vector<AddressRoutingTableEntry>& candidates) const
{
    NS_LOG_FUNCTION(this << candidates.size());
    
    if (candidates.empty())
    {
        return AddressRoutingTableEntry();
    }
    
    if (candidates.size() == 1)
    {
        return candidates[0];
    }
    
    // ECMP selection
    if (m_randomEcmpRouting)
    {
        uint32_t index = m_rand->GetInteger(0, candidates.size() - 1);
        return candidates[index];
    }
    else
    {
        // Deterministic selection - return first route
        return candidates[0];
    }
}

uint32_t
AddressGlobalRouting::GetNRoutes() const
{
    return m_hostRoutes.size() + m_networkRoutes.size() + m_ASexternalRoutes.size();
}

AddressRoutingTableEntry
AddressGlobalRouting::GetRoute(uint32_t index) const
{
    uint32_t total = 0;
    
    if (index < m_hostRoutes.size())
    {
        return m_hostRoutes[index];
    }
    total += m_hostRoutes.size();
    
    if (index < total + m_networkRoutes.size())
    {
        return m_networkRoutes[index - total];
    }
    total += m_networkRoutes.size();
    
    if (index < total + m_ASexternalRoutes.size())
    {
        return m_ASexternalRoutes[index - total];
    }
    
    NS_FATAL_ERROR("Route index out of bounds");
}

void
AddressGlobalRouting::ClearRoutes()
{
    NS_LOG_FUNCTION(this);
    m_hostRoutes.clear();
    m_networkRoutes.clear();
    m_ASexternalRoutes.clear();
    m_routeCache.clear();
    m_cacheValid = false;
}

void
AddressGlobalRouting::SetRandomEcmpRouting(bool enabled)
{
    NS_LOG_FUNCTION(this << enabled);
    m_randomEcmpRouting = enabled;
}

bool
AddressGlobalRouting::GetRandomEcmpRouting() const
{
    return m_randomEcmpRouting;
}

//
// Template specializations for hot path optimization
//

template<>
AddressRoutingTableEntry
AddressGlobalRouting::LookupRouteFast<Ipv4Address>(const Ipv4Address& dest, Ptr<NetDevice> oif) const
{
    NS_LOG_FUNCTION(this << dest << oif);
    
    // Fast path for IPv4 - optimized lookup avoiding Address conversions
    Address destAddr = dest.ConvertTo();
    
    // Use hash for common lookups (cache optimization)
    if (m_cacheValid)
    {
        uint64_t hash = std::hash<uint32_t>{}(dest.Get());
        auto it = m_routeCache.find(hash);
        if (it != m_routeCache.end())
        {
            return it->second;
        }
    }
    
    // Fallback to general lookup
    AddressRoutingTableEntry result = LookupGlobal(destAddr, oif);
    
    // Cache result for future lookups
    if (result.GetDest() != Address())
    {
        uint64_t hash = std::hash<uint32_t>{}(dest.Get());
        m_routeCache[hash] = result;
        m_cacheValid = true;
    }
    
    return result;
}

template<>
AddressRoutingTableEntry
AddressGlobalRouting::LookupRouteFast<Ipv6Address>(const Ipv6Address& dest, Ptr<NetDevice> oif) const
{
    NS_LOG_FUNCTION(this << dest << oif);
    
    // Fast path for IPv6 - optimized lookup avoiding Address conversions
    Address destAddr = dest.ConvertTo();
    
    // Use hash for common lookups (cache optimization)
    if (m_cacheValid)
    {
        // Simple hash of IPv6 address bytes
        uint8_t bytes[16];
        dest.GetBytes(bytes);
        uint64_t hash = 0;
        for (int i = 0; i < 8; i++)
        {
            hash ^= *reinterpret_cast<uint64_t*>(&bytes[i * 8]);
        }
        
        auto it = m_routeCache.find(hash);
        if (it != m_routeCache.end())
        {
            return it->second;
        }
    }
    
    // Fallback to general lookup
    AddressRoutingTableEntry result = LookupGlobal(destAddr, oif);
    
    // Cache result for future lookups
    if (result.GetDest() != Address())
    {
        uint8_t bytes[16];
        dest.GetBytes(bytes);
        uint64_t hash = 0;
        for (int i = 0; i < 8; i++)
        {
            hash ^= *reinterpret_cast<uint64_t*>(&bytes[i * 8]);
        }
        m_routeCache[hash] = result;
        m_cacheValid = true;
    }
    
    return result;
}

} // namespace ns3