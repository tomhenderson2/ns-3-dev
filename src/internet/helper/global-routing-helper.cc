/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "global-routing-helper.h"
#include "ipv6-global-routing-helper.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/ipv4-global-routing.h"
#include "ns3/ipv6-global-routing.h"
#include "ns3/node-list.h"
#include "ns3/node.h"
#include "ns3/ipv4.h"
#include "ns3/ipv6.h"
#include "ns3/log.h"
#include "ns3/boolean.h"
#include "ns3/output-stream-wrapper.h"
#include "ns3/simulator.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("GlobalRoutingHelper");

void
GlobalRoutingHelper::PopulateRoutingTables(bool ipv4, bool ipv6)
{
    NS_LOG_FUNCTION(ipv4 << ipv6);
    
    if (ipv4)
    {
        NS_LOG_INFO("Populating IPv4 global routing tables");
        Ipv4GlobalRoutingHelper::PopulateRoutingTables();
    }
    
    if (ipv6)
    {
        NS_LOG_INFO("Populating IPv6 global routing tables");
        try
        {
            Ipv6GlobalRoutingHelper::PopulateRoutingTables();
        }
        catch (const std::exception& e)
        {
            NS_LOG_WARN("IPv6 global routing not yet fully implemented: " << e.what());
        }
    }
}

void
GlobalRoutingHelper::RecomputeRoutingTables(bool ipv4, bool ipv6)
{
    NS_LOG_FUNCTION(ipv4 << ipv6);
    
    if (ipv4)
    {
        NS_LOG_INFO("Recomputing IPv4 global routing tables");
        Ipv4GlobalRoutingHelper::RecomputeRoutingTables();
    }
    
    if (ipv6)
    {
        NS_LOG_INFO("Recomputing IPv6 global routing tables");
        try
        {
            Ipv6GlobalRoutingHelper::RecomputeRoutingTables();
        }
        catch (const std::exception& e)
        {
            NS_LOG_WARN("IPv6 global routing recomputation not yet fully implemented: " << e.what());
        }
    }
}

void
GlobalRoutingHelper::EnableRandomEcmp(bool randomEcmpRouting, bool ipv4, bool ipv6)
{
    NS_LOG_FUNCTION(randomEcmpRouting << ipv4 << ipv6);
    
    if (ipv4)
    {
        SetRoutingProtocolAttribute(Ipv4GlobalRouting::GetTypeId(),
                                   "RandomEcmpRouting",
                                   BooleanValue(randomEcmpRouting));
    }
    
    if (ipv6)
    {
        SetRoutingProtocolAttribute(Ipv6GlobalRouting::GetTypeId(),
                                   "RandomEcmpRouting", 
                                   BooleanValue(randomEcmpRouting));
    }
}

void
GlobalRoutingHelper::EnableInterfaceEventResponse(bool respondToEvents, bool ipv4, bool ipv6)
{
    NS_LOG_FUNCTION(respondToEvents << ipv4 << ipv6);
    
    if (ipv4)
    {
        SetRoutingProtocolAttribute(Ipv4GlobalRouting::GetTypeId(),
                                   "RespondToInterfaceEvents",
                                   BooleanValue(respondToEvents));
    }
    
    if (ipv6)
    {
        SetRoutingProtocolAttribute(Ipv6GlobalRouting::GetTypeId(),
                                   "RespondToInterfaceEvents",
                                   BooleanValue(respondToEvents));
    }
}

void
GlobalRoutingHelper::PrintRoutingTables(Ptr<OutputStreamWrapper> stream, bool ipv4, bool ipv6)
{
    NS_LOG_FUNCTION(stream << ipv4 << ipv6);
    
    Time now = Simulator::Now();
    
    for (NodeList::Iterator i = NodeList::Begin(); i != NodeList::End(); ++i)
    {
        Ptr<Node> node = *i;
        
        if (ipv4)
        {
            Ptr<Ipv4> ipv4Proto = node->GetObject<Ipv4>();
            if (ipv4Proto)
            {
                Ptr<Ipv4GlobalRouting> gr = ipv4Proto->GetRoutingProtocol()->GetObject<Ipv4GlobalRouting>();
                if (gr)
                {
                    *stream->GetStream() << "--- IPv4 Global Routing Table for Node " << node->GetId() 
                                        << " at time " << now.GetSeconds() << "s ---" << std::endl;
                    gr->PrintRoutingTable(stream);
                }
            }
        }
        
        if (ipv6)
        {
            Ptr<Ipv6> ipv6Proto = node->GetObject<Ipv6>();
            if (ipv6Proto)
            {
                Ptr<Ipv6GlobalRouting> gr = ipv6Proto->GetRoutingProtocol()->GetObject<Ipv6GlobalRouting>();
                if (gr)
                {
                    *stream->GetStream() << "--- IPv6 Global Routing Table for Node " << node->GetId()
                                        << " at time " << now.GetSeconds() << "s ---" << std::endl;
                    gr->PrintRoutingTable(stream);
                }
            }
        }
    }
}

uint32_t
GlobalRoutingHelper::GetTotalRoutes(bool ipv4, bool ipv6)
{
    NS_LOG_FUNCTION(ipv4 << ipv6);
    
    uint32_t totalRoutes = 0;
    
    for (NodeList::Iterator i = NodeList::Begin(); i != NodeList::End(); ++i)
    {
        Ptr<Node> node = *i;
        
        if (ipv4)
        {
            Ptr<Ipv4> ipv4Proto = node->GetObject<Ipv4>();
            if (ipv4Proto)
            {
                Ptr<Ipv4GlobalRouting> gr = ipv4Proto->GetRoutingProtocol()->GetObject<Ipv4GlobalRouting>();
                if (gr)
                {
                    totalRoutes += gr->GetNRoutes();
                }
            }
        }
        
        if (ipv6)
        {
            Ptr<Ipv6> ipv6Proto = node->GetObject<Ipv6>();
            if (ipv6Proto)
            {
                Ptr<Ipv6GlobalRouting> gr = ipv6Proto->GetRoutingProtocol()->GetObject<Ipv6GlobalRouting>();
                if (gr)
                {
                    totalRoutes += gr->GetNRoutes();
                }
            }
        }
    }
    
    return totalRoutes;
}

void
GlobalRoutingHelper::SetRoutingProtocolAttribute(TypeId protocolTypeId,
                                                const std::string& attributeName,
                                                const AttributeValue& attributeValue)
{
    NS_LOG_FUNCTION(protocolTypeId << attributeName << &attributeValue);
    
    for (NodeList::Iterator i = NodeList::Begin(); i != NodeList::End(); ++i)
    {
        Ptr<Node> node = *i;
        
        // Look for IPv4 routing protocols
        Ptr<Ipv4> ipv4 = node->GetObject<Ipv4>();
        if (ipv4)
        {
            auto routingProtocol = ipv4->GetRoutingProtocol();
            if (routingProtocol)
            {
                if (!routingProtocol->SetAttributeFailSafe(attributeName, attributeValue))
                {
                    NS_LOG_WARN("Failed to set " << attributeName << " on IPv4 routing protocol");
                }
            }
        }
        
        // Look for IPv6 routing protocols
        Ptr<Ipv6> ipv6 = node->GetObject<Ipv6>();
        if (ipv6)
        {
            auto routingProtocol = ipv6->GetRoutingProtocol();
            if (routingProtocol)
            {
                if (!routingProtocol->SetAttributeFailSafe(attributeName, attributeValue))
                {
                    NS_LOG_WARN("Failed to set " << attributeName << " on IPv6 routing protocol");
                }
            }
        }
    }
}

} // namespace ns3