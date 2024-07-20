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
#include <optional>
#include <string>
#include <vector>

namespace ns3
{

class WifiNetDevice;

/**
 * Data structure to track durations in each WifiPhy state. Elements in m_linkStateDurations are
 * indexed by "PhyId".
 */
struct DeviceRecord
{
    std::string m_deviceName;
    DeviceRecord(std::size_t numLinks, std::string deviceName);
    void AddLinkMeasurement(size_t linkId, Time start, Time duration, WifiPhyState state);
    std::vector<std::map<WifiPhyState, Time>> m_linkStateDurations;
};

/**
 * @class WifiCoHelper
 * @brief Track channel occupancy durations for WifiNetDevice WifiPhy objects
 *
 * The WifiCoHelper class tracks the duration that a particular WifiPhy object is in different
 * states.  The states are defined by the ns-3 WifiPhyStateHelper and include states such as
 * IDLE, CCA_BUSY, TX, and RX.  The helper tracks these durations between a user-configured
 * start and end time.  At the end of a simulation, this helper can print out statistics
 * on channel occupancy, and permits the export of an internal data structure to allow for
 * custom printing or statistics handling.
 *
 * This helper supports both single-link devices and multi-link devices (MLD).
 */
class WifiCoHelper
{
  public:
    /**
     * Construct a helper object measuring between two simulation time points
     *
     * Durations of Phy states will be measured between [startTime, stopTime)
     *
     * @param startTime The measurement start time
     * @param stopTime The measurement stop time
     */
    WifiCoHelper(Time startTime, Time stopTime);

    /**
     * Add this device to the set of devices being measured.  If there are
     * more than one PHYs attached to the device, then it measures the
     * durations of all PHYs.
     *
     * @param nodeId Node ID of the Node to access
     * @param netDeviceId NetDevice ID of the NetDevice to access
     * @param name Name of the device to print
     */
    void Install(std::string name, uint32_t nodeId, uint32_t netDeviceId);

    /**
     * Add this device to the set of devices being measured.
     *
     * @param nodeId Node ID of the Node to access // TODO: Remove this extra parameter
     * @param netDeviceId NetDevice ID of the NetDevice to access
     * @param name Name of the device to print
     */
    void Install(std::string deviceName, Ptr<WifiNetDevice> wifiDevice);

    /**
     * Print measurement results on an output stream
     *
     * @param os The output stream to print to
     */
    void PrintStatistics(std::ostream& os) const;

    /**
     * Returns measurement results on each installed device.
     *
     */
    const std::vector<DeviceRecord>& GetDeviceRecords() const;

  private:
    uint32_t m_numDevices{0};

    Time m_startTime;
    Time m_stopTime;

    std::vector<DeviceRecord> m_deviceRecords;

    void NotifyWifiPhyState(std::size_t idx,
                            std::size_t linkId,
                            Time start,
                            Time duration,
                            WifiPhyState state);

    void InstallDevice(std::string name, uint32_t nodeId, uint32_t netDeviceId, uint32_t numPhys);

    std::optional<std::map<WifiPhyState, double>> ComputePercentage(
        const std::map<WifiPhyState, Time>& linkStates) const;

    std::ostream& PrintLinkStates(std::ostream& os,
                                  const std::map<WifiPhyState, Time>& linkStates) const;
};

} // namespace ns3

#endif
