/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#ifndef IPV6_GLOBAL_ROUTING_HELPER_H
#define IPV6_GLOBAL_ROUTING_HELPER_H

#include "ns3/object-factory.h"
#include "ns3/ipv6-routing-helper.h"
#include "ns3/node-container.h"

namespace ns3
{

/**
 * \ingroup ipv6Helpers
 * \brief Helper class that adds IPv6 global routing to nodes
 *
 * This class is expected to be used in conjunction with 
 * ns3::InternetStackHelper::SetRoutingHelper
 */
class Ipv6GlobalRoutingHelper : public Ipv6RoutingHelper
{
public:
    /**
     * \brief Construct a GlobalRoutingHelper to make life easier for managing
     * global routing tasks.
     */
    Ipv6GlobalRoutingHelper();

    /**
     * \brief Construct a GlobalRoutingHelper from another previously 
     * initialized instance (Copy Constructor).
     * \param o object to copy
     */
    Ipv6GlobalRoutingHelper(const Ipv6GlobalRoutingHelper& o);

    /**
     * \returns pointer to clone of this GlobalRoutingHelper 
     * 
     * This method is mainly for internal use by the other helpers;
     * clients are expected to free the dynamic memory allocated by this method
     */
    Ipv6GlobalRoutingHelper* Copy() const override;

    /**
     * \param node the node on which the routing protocol will run
     * \returns a newly-created routing protocol
     *
     * This method will be called by ns3::InternetStackHelper::Install
     */
    Ptr<Ipv6RoutingProtocol> Create(Ptr<Node> node) const override;

    /**
     * \brief Build a routing database and initialize the routing tables of
     * the nodes in the simulation.  Makes all nodes in the simulation into
     * routers.
     *
     * All this function does is call the functions
     * BuildGlobalRoutingDatabase () and  InitializeRoutes ().
     */
    static void PopulateRoutingTables();

    /**
     * \brief Remove all routes that were previously installed in a prior call
     * to either PopulateRoutingTables() or RecomputeRoutingTables(), and 
     * add a new set of routes.
     * 
     * This function does not change the set of nodes
     * over which GlobalRouting is being used, but it will dynamically update
     * its representation of the global topology before recomputing routes.
     * Users must first call PopulateRoutingTables() and then may subsequently
     * call RecomputeRoutingTables() at any later time in the simulation.
     */
    static void RecomputeRoutingTables();

private:
    /**
     * \brief Assignment operator declared private and not implemented to disallow
     * assignment and prevent the compiler from happily inserting its own.
     * \param o object to copy
     * \returns the assignment operator
     */
    Ipv6GlobalRoutingHelper& operator=(const Ipv6GlobalRoutingHelper& o);

    ObjectFactory m_factory; //!< Object factory
};

} // namespace ns3

#endif /* IPV6_GLOBAL_ROUTING_HELPER_H */