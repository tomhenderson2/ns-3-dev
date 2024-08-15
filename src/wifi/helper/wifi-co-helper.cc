/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "wifi-co-helper.h"

#include "ns3/assert.h"
#include "ns3/log.h"
#include "ns3/net-device-container.h"
#include "ns3/node-container.h"
#include "ns3/node-list.h"
#include "ns3/node.h"
#include "ns3/pointer.h"
#include "ns3/wifi-net-device.h"
#include "ns3/wifi-phy-state-helper.h"
#include "ns3/wifi-phy.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("WifiCoHelper");

WifiCoHelper::WifiCoHelper()
{
    m_startTime = Time(0);
    m_stopTime = Time::Max();
}

void
WifiCoHelper::Start(Time start)
{
    NS_LOG_FUNCTION(this << "Start at " << start.As(Time::S));
    m_startTime = start;
}

void
WifiCoHelper::Stop(Time stop)
{
    NS_LOG_FUNCTION(this << "Stop at " << stop.As(Time::S));
    m_stopTime = stop;
}

void
WifiCoHelper::Reset()
{
    NS_LOG_FUNCTION(this << "Reset");
    for (auto devIt = m_deviceRecords.begin(); devIt != m_deviceRecords.end(); devIt++)
    {
        for (auto linkIt = devIt->m_linkStateDurations.begin(); linkIt != devIt->m_linkStateDurations.end();
             linkIt++)
        {
            linkIt->clear();
        }
    }
}

void
WifiCoHelper::Enable(NodeContainer nodes)
{
    NS_LOG_FUNCTION(this << nodes.GetN());
    for (uint32_t i = 0; i < nodes.GetN(); i++)
    {
        for (uint32_t j = 0; j < nodes.Get(i)->GetNDevices(); j++)
        {
            Ptr<WifiNetDevice> device = DynamicCast<WifiNetDevice>(nodes.Get(i)->GetDevice(j));
            if (!device)
            {
                continue;
            }
            std::size_t idx = m_numDevices++;
            m_deviceRecords.emplace_back(device);
            for (uint32_t k = 0; k < device->GetNPhys(); k++)
            {
                PointerValue v;
                device->GetPhy(k)->GetAttribute("State", v);
                auto wifiPhyStateHelper = v.Get<WifiPhyStateHelper>();
                auto linkCallback =
                    MakeCallback(&WifiCoHelper::NotifyWifiPhyState, this).Bind(idx, k);
                wifiPhyStateHelper->TraceConnectWithoutContext("State", linkCallback);
            }
        }
    }
}

void
WifiCoHelper::Enable(NetDeviceContainer devices)
{
    NS_LOG_FUNCTION(this << devices.GetN());
    NodeContainer nodes;
    // filter NetDevice entries through a std::set to prevent duplicates in the NodeContainer
    std::set<Ptr<Node>> nodesSeen;
    for (uint32_t i = 0; i < devices.GetN(); i++)
    {
        auto nodePtr = devices.Get(i)->GetNode();
        if (nodesSeen.count(nodePtr) == 0)
        {
            nodesSeen.insert(nodePtr);
            nodes.Add(nodePtr);
        }
    }
    Enable(nodes);
}

void
WifiCoHelper::PrintStatistics(std::ostream& os) const
{
    NS_ASSERT_MSG(m_deviceRecords.size() == m_numDevices, "m_deviceRecords size mismatch");

    // TODO: Print node and device names, if available
    for (size_t i = 0; i < m_numDevices; i++)
    {
        auto numLinks = m_deviceRecords[i].m_linkStateDurations.size();
        if (numLinks == 1)
        {
            os << std::endl
               << "---- COT for " << m_deviceRecords[i].m_nodeId << ":"
               << m_deviceRecords[i].m_ifIndex << " ----" << std::endl;
            PrintLinkStates(os, m_deviceRecords[i].m_linkStateDurations[0]);
        }
        else
        {
            os << "\nDevice \"" << m_deviceRecords[i].m_nodeId << ":"
               << m_deviceRecords[i].m_ifIndex
               << "\" is a MLD. Showing duration of its links: " << std::endl;
            int linkId = 0;
            for (auto& linkStates : m_deviceRecords[i].m_linkStateDurations)
            {
                os << std::endl
                   << "---- COT for " << m_deviceRecords[i].m_nodeId << ":"
                   << m_deviceRecords[i].m_ifIndex << "#Link" << linkId++ << " ---" << std::endl;
                PrintLinkStates(os, linkStates);
            }
        }
    }
    os << std::endl;
}

std::ostream&
WifiCoHelper::PrintLinkStates(std::ostream& os,
                              const std::map<WifiPhyState, Time>& linkStates) const
{
    os << "Showing duration by states: " << std::endl;

    auto percents = ComputePercentage(linkStates);
    for (const auto& it : linkStates)
    {
        std::string percentValue;
        if (percents.has_value())
        {
            std::stringstream ss;
            ss << std::fixed << std::setprecision(2) << "(" << percents.value().at(it.first)
               << "%)";
            ss >> percentValue;
        }
        else
        {
            percentValue = "";
        }

        os << it.first << ": " << it.second.As() << " " << percentValue << std::endl;
    }

    return os;
}

std::optional<std::map<WifiPhyState, double>>
WifiCoHelper::ComputePercentage(const std::map<WifiPhyState, Time>& linkStates) const
{
    Time total{Seconds(0.0)};
    for (const auto& it : linkStates)
    {
        total += it.second;
    }

    if (total == Seconds(0))
    {
        return std::nullopt;
    }

    std::map<WifiPhyState, double> percents;
    for (const auto& it : linkStates)
    {
        percents[it.first] = it.second.GetDouble() * 100.0 / total.GetDouble();
    }

    return percents;
}

const std::vector<DeviceRecord>&
WifiCoHelper::GetDeviceRecords() const
{
    return m_deviceRecords;
}

void
WifiCoHelper::NotifyWifiPhyState(std::size_t idx,
                                 std::size_t linkId,
                                 Time start,
                                 Time duration,
                                 WifiPhyState state)
{
    NS_LOG_FUNCTION(this << idx << linkId << start.As(Time::S) << duration.As(Time::US) << state);
    if (start + duration > m_startTime && start < m_stopTime)
    {
        if (start < m_startTime)
        {
            duration -= m_startTime - start;
            start = m_startTime;
        }
        if (start + duration > m_stopTime)
        {
            duration = m_stopTime - start;
        }
        NS_LOG_INFO("Add device node "
                    << m_deviceRecords[idx].m_nodeId << " index " << m_deviceRecords[idx].m_ifIndex
                    << " link " << linkId << " measurement for start " << start.As(Time::S)
                    << " duration " << duration.As(Time::US) << " state " << state);
        m_deviceRecords[idx].AddLinkMeasurement(linkId, start, duration, state);
    }
}

DeviceRecord::DeviceRecord(Ptr<WifiNetDevice> device)
    : m_nodeId(device->GetNode()->GetId()),
      m_ifIndex(device->GetIfIndex())
{
    m_linkStateDurations.resize(device->GetNPhys());
}

void
DeviceRecord::AddLinkMeasurement(size_t linkId, Time start, Time duration, WifiPhyState state)
{
    NS_ASSERT_MSG(linkId < m_linkStateDurations.size(), "Error in linkId " << linkId);
    m_linkStateDurations[linkId][state] += duration;
}

} // namespace ns3
