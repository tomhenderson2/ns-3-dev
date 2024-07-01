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
#include "ns3/node.h"
#include "ns3/wifi-net-device.h"

#include <iostream>
#include <string>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("WifiCoHelper");

WifiCoHelper::WifiCoHelper(Time startTime, Time stopTime)
{
    m_startTime = startTime;
    m_stopTime = stopTime;
};

void
WifiCoHelper::Install(std::string name, uint32_t nodeId, uint32_t netDeviceId)
{
    InstallDevice(name, nodeId, netDeviceId, 1 /* num_phys */);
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
    NS_ASSERT_MSG(m_deviceMeasurement.size() == m_numDevices,
                  "m_deviceMeasuremenets size mismatch");

    for (size_t i = 0; i < m_numDevices; i++)
    {
        std::string name = m_deviceNames[i];
        auto deviceStates = m_deviceMeasurement[i].GetDeviceMeasurement();

        os << std::endl << "---- COT for " << name << "----" << std::endl;
        os << "Showing duration by states: " << std::endl;
        for (const auto& it : deviceStates)
        {
            os << it.first << ": " << it.second.GetMilliSeconds() << " ms" << std::endl;
        }

        auto numLinks = m_deviceMeasurement[i].GetLinkMeasurments().size();
        if (numLinks > 1)
        {
            os << "\n\tThis device is a MLD. Showing duration of its links: " << std::endl;
            int linkId = 0;
            for (auto& linkStates : m_deviceMeasurement[i].GetLinkMeasurments())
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

} // namespace ns3
