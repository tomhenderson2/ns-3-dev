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

#ifndef NEW_WIFI_MANAGER_H
#define NEW_WIFI_MANAGER_H

#include "ns3/wifi-remote-station-manager.h"

namespace ns3
{

class NewWifiController;

/**
 * \ingroup wifi
 * \brief new rate control
 */
class NewWifiManager : public WifiRemoteStationManager
{
  public:
    /**
     * \brief Get the type ID.
     * \return the object TypeId
     */
    static TypeId GetTypeId();
    NewWifiManager();
    ~NewWifiManager() override;

    void SetController(Ptr<NewWifiController> controller);
    // A number of accessor methods, because raw pointers to WifiRemoteStation are not exported
    uint8_t GetNumberOfSupportedStreamsAccessor(const WifiRemoteStation* st);
    uint8_t GetShortGuardIntervalSupportedAccessor(const WifiRemoteStation* st);
    uint16_t GetChannelWidthAccessor(const WifiRemoteStation* st);
    bool GetAggregationAccessor(const WifiRemoteStation* st);
    uint16_t GetGuardIntervalAccessor(const WifiRemoteStation* st);

    WifiMode m_dataMode; //!< Wifi mode for unicast Data frames
    WifiMode m_ctlMode;  //!< Wifi mode for RTS frames

  protected:
    void DoDispose() override;
    void DoInitialize() override;

  private:
    WifiRemoteStation* DoCreateStation() const override;
    void DoReportRxOk(WifiRemoteStation* station, double rxSnr, WifiMode txMode) override;
    void DoReportRtsFailed(WifiRemoteStation* station) override;
    void DoReportDataFailed(WifiRemoteStation* station) override;
    void DoReportRtsOk(WifiRemoteStation* station,
                       double ctsSnr,
                       WifiMode ctsMode,
                       double rtsSnr) override;
    void DoReportDataOk(WifiRemoteStation* station,
                        double ackSnr,
                        WifiMode ackMode,
                        double dataSnr,
                        uint16_t dataChannelWidth,
                        uint8_t dataNss) override;
    void DoReportFinalRtsFailed(WifiRemoteStation* station) override;
    void DoReportFinalDataFailed(WifiRemoteStation* station) override;
    WifiTxVector DoGetDataTxVector(WifiRemoteStation* station, uint16_t allowedWidth) override;
    WifiTxVector DoGetRtsTxVector(WifiRemoteStation* station) override;

    Ptr<NewWifiController> m_controller; //!< Pointer to controller
    uint8_t m_linkId{0};                 //!< Link ID
};

} // namespace ns3

#endif /* NEW_WIFI_MANAGER_H */
