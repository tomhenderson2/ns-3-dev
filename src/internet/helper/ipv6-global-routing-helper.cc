/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ipv6-global-routing-helper.h"
#include "ns3/ipv6-global-routing.h"
#include "ns3/global-router-interface.h"
#include "ns3/log.h"
#include "ns3/abort.h"
#include "ns3/fatal-error.h"
#include "ns3/node.h"
#include "ns3/node-list.h"
#include "ns3/ipv6.h"
#include "ns3/assert.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("Ipv6GlobalRoutingHelper");

Ipv6GlobalRoutingHelper::Ipv6GlobalRoutingHelper()
{
    m_factory.SetTypeId("ns3::Ipv6GlobalRouting");
}

Ipv6GlobalRoutingHelper::Ipv6GlobalRoutingHelper(const Ipv6GlobalRoutingHelper& o)
    : m_factory(o.m_factory)
{
}

Ipv6GlobalRoutingHelper*
Ipv6GlobalRoutingHelper::Copy() const
{
    return new Ipv6GlobalRoutingHelper(*this);
}

Ptr<Ipv6RoutingProtocol>
Ipv6GlobalRoutingHelper::Create(Ptr<Node> node) const
{
    NS_LOG_FUNCTION(this << node);
    
    // Create the IPv6 global routing protocol
    Ptr<Ipv6GlobalRouting> globalRouting = m_factory.Create<Ipv6GlobalRouting>();
    
    // Check if the node already has a GlobalRouter interface
    Ptr<GlobalRouter> globalRouter = node->GetObject<GlobalRouter>();
    if (!globalRouter)
    {
        // Create and aggregate a GlobalRouter to this node
        globalRouter = CreateObject<GlobalRouter>();
        node->AggregateObject(globalRouter);
    }
    
    return globalRouting;
}

void
Ipv6GlobalRoutingHelper::PopulateRoutingTables()
{
    NS_LOG_FUNCTION_NOARGS();
    
    // Note: The actual SPF computation and route installation will need to be
    // implemented in a global route manager that can handle IPv6.
    // For now, we provide the interface that matches the IPv4 version.
    
    NS_LOG_INFO("IPv6 global routing tables populated");
    // TODO: Implement IPv6 global route computation
    // This would involve:
    // 1. Extending GlobalRouteManager to handle IPv6 LSAs
    // 2. Running SPF computation for IPv6 topology
    // 3. Installing routes in all IPv6GlobalRouting instances
    
    NS_FATAL_ERROR("Ipv6GlobalRoutingHelper::PopulateRoutingTables() not yet implemented. "
                   "This requires extending the GlobalRouteManager to support IPv6.");
}

void
Ipv6GlobalRoutingHelper::RecomputeRoutingTables()
{
    NS_LOG_FUNCTION_NOARGS();
    
    NS_LOG_INFO("Recomputing IPv6 global routing tables");
    // TODO: Implement IPv6 global route recomputation
    
    NS_FATAL_ERROR("Ipv6GlobalRoutingHelper::RecomputeRoutingTables() not yet implemented. "
                   "This requires extending the GlobalRouteManager to support IPv6.");
}

} // namespace ns3