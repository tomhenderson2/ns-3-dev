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

#ifndef WIFI_CO_HELPER_H
#define WIFI_CO_HELPER_H

#include "ns3/callback.h"
#include "ns3/config.h"
#include "ns3/nstime.h"
#include "ns3/ptr.h"
#include "ns3/simulator.h"
#include "ns3/wifi-phy-state.h"

#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace ns3
{

class WifiNetDevice;

/**
 * TODO: Add class doxygen
 */
class WifiCoHelper
{
  public:
    /**
     * Construct a helper object measuring between two simulation time points
     *
     * Durations of Phy states will be measured between [startTime, stopTime)
     *
     * \param startTime The measurement start time
     * \param stopTime The measurement stop time
     */
    WifiCoHelper(Time startTime, Time stopTime);

    /**
     * Add this device to the set of devices being measured.  If there are
     * more than one PHYs attached to the device, then it measures the
     * durations of all PHYs.
     *
     * \param nodeId Node ID of the Node to access
     * \param netDeviceId NetDevice ID of the NetDevice to access
     * \param name Name of the device to print
     */
    void Install(std::string name, uint32_t nodeId, uint32_t netDeviceId);

    /**
     * Add this device to the set of devices being measured.
     *
     * \param nodeId Node ID of the Node to access
     * \param netDeviceId NetDevice ID of the NetDevice to access
     * \param name Name of the device to print
     */
    void Install(std::string deviceName, Ptr<WifiNetDevice> wifiDevice);

    /**
     * Print measurement results on an output stream
     *
     * \param os The output stream to print to
     */
    void PrintResults(std::ostream& os);

  private:
    // TODO Add Doxygen
    struct DeviceMeasurement
    {
        std::map<WifiPhyState, Time> m_deviceMeasurement{};
        std::vector<std::map<WifiPhyState, Time>> m_linkMeasurements{};

        DeviceMeasurement(std::size_t num_links)
        {
            if (num_links > 1)
            {
                m_linkMeasurements = std::vector<std::map<WifiPhyState, Time>>(num_links);
            }
        }

        void AddDeviceMeasurement(Time start, Time duration, WifiPhyState state)
        {
            m_deviceMeasurement[state] += duration;
        }

        void AddLinkMeasurement(size_t linkId, Time start, Time duration, WifiPhyState state)
        {
            NS_ASSERT_MSG(linkId < m_linkMeasurements.size(), "Error in linkId " << linkId);

            m_linkMeasurements[linkId][state] += duration;
        }

        std::map<WifiPhyState, Time> GetDeviceMeasurement() const
        {
            return m_deviceMeasurement;
        }

        std::vector<std::map<WifiPhyState, Time>> GetLinkMeasurments() const
        {
            return m_linkMeasurements;
        }
    };

    uint32_t m_numDevices{0};

    Time m_startTime;
    Time m_stopTime;

    // std::vector<std::map<WifiPhyState, Time>> m_measurements {};
    std::vector<std::string> m_deviceNames{};
    std::vector<DeviceMeasurement> m_deviceMeasurement;

    void NotifyWifiPhyState(std::size_t idx, Time start, Time duration, WifiPhyState state)
    {
        auto& m = m_deviceMeasurement[idx];
        // NS_LOG_UNCOND("NotifyWifiPhyState called on link: " << linkId << " in state: " <<
        // state); std::cout << "NotifyWifiPhyState Called";

        // std::cout << "phy state notified: " << state;

        if (Simulator::Now() >= m_startTime && Simulator::Now() < m_stopTime)
        {
            m.AddDeviceMeasurement(start, duration, state);
        }
    }

    void NotifyWifiPhyStateOfLink(size_t idx,
                                  size_t linkId,
                                  Time start,
                                  Time duration,
                                  WifiPhyState state)
    {
        auto& deviceMeasurement = m_deviceMeasurement[idx];
        // NS_LOG_UNCOND("NotifyWifiPhyState called on link: " << linkId << " in state: " <<
        // state); std::cout << "NotifyWifiPhyState Called";

        // std::cout << "phy state notified: " << state;

        if (Simulator::Now() >= m_startTime && Simulator::Now() < m_stopTime)
        {
            deviceMeasurement.AddLinkMeasurement(linkId, start, duration, state);
        }
    }

    void InstallDevice(std::string name, uint32_t nodeId, uint32_t netDeviceId, uint32_t numPhys)
    {
        std::size_t idx = m_numDevices++;

        m_deviceNames.push_back(name);
        m_deviceMeasurement.emplace_back(numPhys /* number of attached PHYs*/);

        std::ostringstream oss;
        oss << "/NodeList/" << nodeId << "/DeviceList/" << netDeviceId
            << "/$ns3::WifiNetDevice/Phys/";

        auto device_callback = MakeCallback(&WifiCoHelper::NotifyWifiPhyState, this).Bind(idx);
        Config::ConnectWithoutContext(oss.str() + "*/State/State", device_callback);

        if (numPhys > 1)
        {
            for (uint32_t i = 0; i < numPhys; i++)
            {
                // Assuming linkId follow sequence: 0,1,2,3..numPhys-1
                auto linkCallback =
                    MakeCallback(&WifiCoHelper::NotifyWifiPhyStateOfLink, this).Bind(idx, i);
                Config::ConnectWithoutContext(oss.str() + std::to_string(i) + "/State/State",
                                              linkCallback);
            }
        }
    }
};

} // namespace ns3

#endif
