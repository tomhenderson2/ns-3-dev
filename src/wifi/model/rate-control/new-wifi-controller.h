/*
 * Copyright (c) 2005,2006 INRIA
 * Copyright (c) 2024 University of Washington
 *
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
 *
 * Author: Mathieu Lacage <mathieu.lacage@sophia.inria.fr>
 */

#ifndef NEW_WIFI_CONTROLLER_H
#define NEW_WIFI_CONTROLLER_H

#include "new-wifi-manager.h"

#include "ns3/he-phy.h"
#include "ns3/new-obss-pd-algorithm.h"
#include "ns3/object.h"
#include "ns3/type-id.h"
#include "ns3/wifi-net-device.h"
#include "ns3/wifi-remote-station-manager.h"
#include "ns3/wifi-utils.h"

namespace ns3
{

/**
 * \ingroup wifi
 * \brief controller for rate control and spatial reuse orchestration
 */
class NewWifiController : public Object
{
  public:
    /**
     * \brief Get the type ID.
     * \return the object TypeId
     */
    static TypeId GetTypeId();
    NewWifiController();

    // Input methods from NewObssPdAlgorithm
    void ReceiveHeSigA(uint8_t linkId, HeSigAParameters params);

    // Input methods from NewWifiManager
    void ReportRxOk(uint8_t linkId, WifiRemoteStation* station, double rxSnr, WifiMode txMode);
    void ReportRtsFailed(uint8_t linkId, WifiRemoteStation* station);
    void ReportDataFailed(uint8_t linkId, WifiRemoteStation* station);
    void ReportRtsOk(uint8_t linkId,
                     WifiRemoteStation* station,
                     double ctsSnr,
                     WifiMode ctsMode,
                     double rtsSnr);
    void ReportDataOk(uint8_t linkId,
                      WifiRemoteStation* station,
                      double ackSnr,
                      WifiMode ackMode,
                      double dataSnr,
                      uint16_t dataChannelWidth,
                      uint8_t dataNss);
    void ReportFinalRtsFailed(uint8_t linkId, WifiRemoteStation* station);
    void ReportFinalDataFailed(uint8_t linkId, WifiRemoteStation* station);
    WifiTxVector GetDataTxVector(uint8_t linkId, WifiRemoteStation* station, uint16_t allowedWidth);
    WifiTxVector GetRtsTxVector(uint8_t linkId, WifiRemoteStation* station);

  protected:
    void DoDispose() override;
    void DoInitialize() override;

  private:
    Ptr<WifiNetDevice> m_device; //!< pointer to WifiNetDevice to which this belongs
    std::map<uint8_t, Ptr<NewObssPdAlgorithm>> m_obssPdAlgorithms; //!< pointers to ObssPdAlgorithms
    std::map<uint8_t, Ptr<NewWifiManager>> m_wifiManagers;         //!< pointers to WifiManagers
};

} // namespace ns3

#endif /* NEW_WIFI_CONTROLLER_H */
