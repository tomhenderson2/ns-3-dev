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
#include "ns3/node-list.h"
#include "ns3/node.h"
#include "ns3/pointer.h"
#include "ns3/wifi-net-device.h"
#include "ns3/wifi-phy-state-helper.h"
#include "ns3/wifi-phy.h"

#include <iostream>
#include <string>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("WifiCoHelper");

WifiCoHelper::WifiCoHelper(Time startTime, Time stopTime)
{
    NS_LOG_FUNCTION(this << startTime.As(Time::S) << stopTime.As(Time::S));
    m_startTime = startTime;
    m_stopTime = stopTime;
};

void
WifiCoHelper::Install(std::string name, uint32_t nodeId, uint32_t netDeviceId)
{
    auto node = NodeList::GetNode(nodeId);
    auto netDevice = node->GetDevice(netDeviceId)->GetObject<WifiNetDevice>();
    NS_ASSERT_MSG(netDevice, "WifiNetDevice not found");
    InstallDevice(name, nodeId, netDeviceId, netDevice->GetNPhys());
}

void
WifiCoHelper::Install(std::string name, Ptr<WifiNetDevice> netDevice)
{
    uint32_t nodeId = netDevice->GetNode()->GetId();
    uint32_t netDeviceId = netDevice->GetIfIndex();
    uint32_t numPhys = netDevice->GetNPhys();
    InstallDevice(name, nodeId, netDeviceId, numPhys);
}

void
WifiCoHelper::PrintResults(std::ostream& os)
{
    NS_ASSERT_MSG(m_deviceNames.size() == m_numDevices, "m_deviceNames size mismatch");
    NS_ASSERT_MSG(m_deviceRecords.size() == m_numDevices, "m_deviceRecords size mismatch");

    for (size_t i = 0; i < m_numDevices; i++)
    {
        std::string name = m_deviceNames[i];
        auto numLinks = m_deviceRecords[i].m_linkStateDurations.size();
        if (numLinks == 1)
        {
            os << std::endl << "---- COT for " << name << "----" << std::endl;
            os << "Showing duration by states: " << std::endl;
            for (const auto& it : m_deviceRecords[i].m_linkStateDurations[0])
            {
                os << it.first << ": " << it.second.GetMilliSeconds() << " ms" << std::endl;
            }
        }
        else
        {
            os << "\n\tThis device is a MLD. Showing duration of its links: " << std::endl;
            int linkId = 0;
            for (auto& linkStates : m_deviceRecords[i].m_linkStateDurations)
            {
                os << std::endl
                   << "\t---- COT for " << name << "#Link" << linkId++ << "----" << std::endl;
                for (const auto& it : linkStates)
                {
                    os << "\t" << it.first << ": " << it.second.GetMilliSeconds() << " ms"
                       << std::endl;
                }
            }
        }
    }
}

void
WifiCoHelper::NotifyWifiPhyState(std::size_t idx,
                                 std::size_t linkId,
                                 Time start,
                                 Time duration,
                                 WifiPhyState state)
{
    NS_LOG_FUNCTION(this << idx << linkId << start.As(Time::S) << duration.As(Time::US) << state);
    auto& deviceRecord = m_deviceRecords[idx];
    if (Simulator::Now() >= m_startTime && Simulator::Now() < m_stopTime)
    {
        NS_LOG_INFO("Add device " << idx << " link " << linkId << " measurement for start "
                                  << start.As(Time::S) << " duration " << duration.As(Time::US)
                                  << " state " << state);
        deviceRecord.AddLinkMeasurement(linkId, start, duration, state);
    }
}

void
WifiCoHelper::InstallDevice(std::string name,
                            uint32_t nodeId,
                            uint32_t netDeviceId,
                            uint32_t numPhys)
{
    NS_LOG_FUNCTION(this << name << nodeId << netDeviceId << numPhys);
    std::size_t idx = m_numDevices++;

    m_deviceNames.push_back(name);
    m_deviceRecords.emplace_back(numPhys /* number of attached PHYs*/);

    auto node = NodeList::GetNode(nodeId);
    auto wifiDevice = DynamicCast<WifiNetDevice>(node->GetDevice(netDeviceId));
    if (wifiDevice)
    {
        for (uint32_t i = 0; i < numPhys; i++)
        {
            PointerValue v;
            wifiDevice->GetPhy(i)->GetAttribute("State", v);
            auto wifiPhyStateHelper = v.Get<WifiPhyStateHelper>();
            auto linkCallback = MakeCallback(&WifiCoHelper::NotifyWifiPhyState, this).Bind(idx, i);
            wifiPhyStateHelper->TraceConnectWithoutContext("State", linkCallback);
        }
    }
}

WifiCoHelper::DeviceRecord::DeviceRecord(std::size_t numLinks)
{
    m_linkStateDurations.resize(numLinks);
}

void
WifiCoHelper::DeviceRecord::AddLinkMeasurement(size_t linkId,
                                               Time start,
                                               Time duration,
                                               WifiPhyState state)
{
    NS_ASSERT_MSG(linkId < m_linkStateDurations.size(), "Error in linkId " << linkId);
    m_linkStateDurations[linkId][state] += duration;
}

} // namespace ns3
