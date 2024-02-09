/*
 * Copyright (c) 2004,2005 INRIA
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

#include "new-wifi-manager.h"

#include "new-wifi-controller.h"

#include "ns3/he-phy.h"
#include "ns3/log.h"
#include "ns3/string.h"
#include "ns3/wifi-phy.h"
#include "ns3/wifi-tx-vector.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("NewWifiManager");

NS_OBJECT_ENSURE_REGISTERED(NewWifiManager);

TypeId
NewWifiManager::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::NewWifiManager")
            .SetParent<WifiRemoteStationManager>()
            .SetGroupName("Wifi")
            .AddConstructor<NewWifiManager>()
            .AddAttribute("DataMode",
                          "The transmission mode to use for every data packet transmission",
                          StringValue("OfdmRate6Mbps"),
                          MakeWifiModeAccessor(&NewWifiManager::m_dataMode),
                          MakeWifiModeChecker())
            .AddAttribute("ControlMode",
                          "The transmission mode to use for every RTS packet transmission.",
                          StringValue("OfdmRate6Mbps"),
                          MakeWifiModeAccessor(&NewWifiManager::m_ctlMode),
                          MakeWifiModeChecker());
    return tid;
}

NewWifiManager::NewWifiManager()
{
    NS_LOG_FUNCTION(this);
}

NewWifiManager::~NewWifiManager()
{
    NS_LOG_FUNCTION(this);
}

void
NewWifiManager::SetController(Ptr<NewWifiController> controller)
{
    m_controller = controller;
}

uint8_t
NewWifiManager::GetNumberOfSupportedStreamsAccessor(const WifiRemoteStation* st)
{
    return GetNumberOfSupportedStreams(st);
}

uint8_t
NewWifiManager::GetShortGuardIntervalSupportedAccessor(const WifiRemoteStation* st)
{
    return GetShortGuardIntervalSupported(st);
}

uint16_t
NewWifiManager::GetChannelWidthAccessor(const WifiRemoteStation* st)
{
    return GetChannelWidth(st);
}

bool
NewWifiManager::GetAggregationAccessor(const WifiRemoteStation* st)
{
    return GetAggregation(st);
}

uint16_t
NewWifiManager::GetGuardIntervalAccessor(const WifiRemoteStation* st)
{
    return GetGuardInterval(st);
}

void
NewWifiManager::DoDispose()
{
    m_controller = nullptr;
    WifiRemoteStationManager::DoDispose();
}

void
NewWifiManager::DoInitialize()
{
    NS_LOG_FUNCTION(this);
    // Determine link ID
}

WifiRemoteStation*
NewWifiManager::DoCreateStation() const
{
    NS_LOG_FUNCTION(this);
    auto station = new WifiRemoteStation();
    return station;
}

void
NewWifiManager::DoReportRxOk(WifiRemoteStation* station, double rxSnr, WifiMode txMode)
{
    NS_LOG_FUNCTION(this << station << rxSnr << txMode);
    m_controller->ReportRxOk(m_linkId, station, rxSnr, txMode);
}

void
NewWifiManager::DoReportRtsFailed(WifiRemoteStation* station)
{
    NS_LOG_FUNCTION(this << station);
    m_controller->ReportRtsFailed(m_linkId, station);
}

void
NewWifiManager::DoReportDataFailed(WifiRemoteStation* station)
{
    NS_LOG_FUNCTION(this << station);
    m_controller->ReportDataFailed(m_linkId, station);
}

void
NewWifiManager::DoReportRtsOk(WifiRemoteStation* st, double ctsSnr, WifiMode ctsMode, double rtsSnr)
{
    NS_LOG_FUNCTION(this << st << ctsSnr << ctsMode << rtsSnr);
    m_controller->ReportRtsOk(m_linkId, st, ctsSnr, ctsMode, rtsSnr);
}

void
NewWifiManager::DoReportDataOk(WifiRemoteStation* st,
                               double ackSnr,
                               WifiMode ackMode,
                               double dataSnr,
                               uint16_t dataChannelWidth,
                               uint8_t dataNss)
{
    NS_LOG_FUNCTION(this << st << ackSnr << ackMode << dataSnr << dataChannelWidth << +dataNss);
    m_controller->ReportDataOk(m_linkId, st, ackSnr, ackMode, dataSnr, dataChannelWidth, dataNss);
}

void
NewWifiManager::DoReportFinalRtsFailed(WifiRemoteStation* station)
{
    NS_LOG_FUNCTION(this << station);
    m_controller->ReportFinalRtsFailed(m_linkId, station);
}

void
NewWifiManager::DoReportFinalDataFailed(WifiRemoteStation* station)
{
    NS_LOG_FUNCTION(this << station);
    m_controller->ReportFinalDataFailed(m_linkId, station);
}

WifiTxVector
NewWifiManager::DoGetDataTxVector(WifiRemoteStation* st, uint16_t allowedWidth)
{
    NS_LOG_FUNCTION(this << st << allowedWidth);
    return m_controller->GetDataTxVector(m_linkId, st, allowedWidth);
}

WifiTxVector
NewWifiManager::DoGetRtsTxVector(WifiRemoteStation* station)
{
    NS_LOG_FUNCTION(this << station);
    return m_controller->GetRtsTxVector(m_linkId, station);
}

} // namespace ns3
