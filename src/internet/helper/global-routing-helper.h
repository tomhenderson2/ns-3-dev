/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#ifndef GLOBAL_ROUTING_HELPER_H
#define GLOBAL_ROUTING_HELPER_H

#include "ns3/node-container.h"
#include "ns3/output-stream-wrapper.h"

namespace ns3
{

/**
 * \ingroup globalrouting
 * \brief Helper class for unified IPv4/IPv6 global routing management
 *
 * This class provides convenience functions for managing global routing
 * across both IPv4 and IPv6 protocols simultaneously. It acts as a
 * unified interface to the existing IPv4 global routing and the new
 * IPv6 global routing implementations.
 */
class GlobalRoutingHelper
{
public:
    /**
     * \brief Build routing databases and initialize routing tables for 
     * both IPv4 and IPv6 protocols
     * \param ipv4 Enable IPv4 global routing computation (default: true)
     * \param ipv6 Enable IPv6 global routing computation (default: true)
     *
     * This function calls the appropriate PopulateRoutingTables() functions
     * for the requested protocol families.
     */
    static void PopulateRoutingTables(bool ipv4 = true, bool ipv6 = true);

    /**
     * \brief Remove and recompute routing tables for both IPv4 and IPv6
     * \param ipv4 Enable IPv4 global routing recomputation (default: true)
     * \param ipv6 Enable IPv6 global routing recomputation (default: true)
     *
     * This function calls the appropriate RecomputeRoutingTables() functions
     * for the requested protocol families.
     */
    static void RecomputeRoutingTables(bool ipv4 = true, bool ipv6 = true);

    /**
     * \brief Enable or disable random ECMP routing for both protocols
     * \param randomEcmpRouting true to enable random ECMP selection
     * \param ipv4 Apply setting to IPv4 global routing (default: true)
     * \param ipv6 Apply setting to IPv6 global routing (default: true)
     *
     * This function sets the RandomEcmpRouting attribute on all global
     * routing protocol instances.
     */
    static void EnableRandomEcmp(bool randomEcmpRouting, bool ipv4 = true, bool ipv6 = true);

    /**
     * \brief Enable or disable interface event responsiveness for both protocols
     * \param respondToEvents true to enable dynamic route recomputation
     * \param ipv4 Apply setting to IPv4 global routing (default: true)
     * \param ipv6 Apply setting to IPv6 global routing (default: true)
     *
     * This function sets the RespondToInterfaceEvents attribute on all
     * global routing protocol instances.
     */
    static void EnableInterfaceEventResponse(bool respondToEvents, bool ipv4 = true, bool ipv6 = true);

    /**
     * \brief Print routing tables for all nodes with global routing
     * \param stream Output stream wrapper
     * \param ipv4 Print IPv4 routing tables (default: true)
     * \param ipv6 Print IPv6 routing tables (default: true)
     */
    static void PrintRoutingTables(Ptr<OutputStreamWrapper> stream, bool ipv4 = true, bool ipv6 = true);

    /**
     * \brief Get total number of routes across all nodes and protocols
     * \param ipv4 Count IPv4 routes (default: true)
     * \param ipv6 Count IPv6 routes (default: true)
     * \return Total number of routes
     */
    static uint32_t GetTotalRoutes(bool ipv4 = true, bool ipv6 = true);

private:
    /**
     * \brief Apply attribute to all instances of a routing protocol type
     * \param protocolTypeId TypeId of the routing protocol
     * \param attributeName Name of the attribute to set
     * \param attributeValue Value to set
     */
    static void SetRoutingProtocolAttribute(TypeId protocolTypeId, 
                                          const std::string& attributeName,
                                          const AttributeValue& attributeValue);
};

} // namespace ns3

#endif /* GLOBAL_ROUTING_HELPER_H */