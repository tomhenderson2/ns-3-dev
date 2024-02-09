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

#include "new-wifi-controller.h"

#include "ns3/eht-phy.h"
#include "ns3/he-phy.h"
#include "ns3/log.h"
#include "ns3/new-obss-pd-algorithm.h"
#include "ns3/simulator.h"
#include "ns3/sta-wifi-mac.h"
#include "ns3/string.h"
#include "ns3/wifi-phy.h"
#include "ns3/wifi-tx-vector.h"
#include "ns3/wifi-utils.h"

#include <algorithm>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("NewWifiController");

NS_OBJECT_ENSURE_REGISTERED(NewWifiController);

TypeId
NewWifiController::GetTypeId()
{
    static TypeId tid = TypeId("ns3::NewWifiController")
                            .SetParent<Object>()
                            .SetGroupName("Wifi")
                            .AddConstructor<NewWifiController>();
    return tid;
}

NewWifiController::NewWifiController()
{
    NS_LOG_FUNCTION(this);
}

void
NewWifiController::DoDispose()
{
    m_device = nullptr;
    m_obssPdAlgorithms.clear();
    m_wifiManagers.clear();
}

void
NewWifiController::DoInitialize()
{
    NS_LOG_FUNCTION(this);

    m_device = GetObject<WifiNetDevice>();
    NS_ABORT_MSG_UNLESS(m_device, "Error:  WifiNetDevice not found");

    // Find links and instances of NewObssPdAlgorithm, indexed by LinkId
    bool found{false};
    for (uint8_t i = 0; i < m_device->GetNPhys(); i++)
    {
        auto hePhy = DynamicCast<HePhy>(m_device->GetPhy(i)->GetPhyEntity(WIFI_STANDARD_80211ax));
        Ptr<NewObssPdAlgorithm> newObssPdAlgorithm{nullptr};
        if (hePhy)
        {
            NS_LOG_DEBUG("Found HePhy on Link ID " << +i);
            newObssPdAlgorithm = DynamicCast<NewObssPdAlgorithm>(hePhy->GetObssPdAlgorithm());
        }
        if (newObssPdAlgorithm)
        {
            auto [it, success] = m_obssPdAlgorithms.emplace(i, newObssPdAlgorithm);
            NS_ABORT_MSG_UNLESS(success, "Error:  Insertion failed");
            newObssPdAlgorithm->SetController(this);
            found = true;
        }
    }
    NS_ABORT_MSG_UNLESS(found, "Error:  No links with NewObssPdAlgorithm found");
    found = false;
    for (uint8_t i = 0; i < m_device->GetNRemoteStationManagers(); i++)
    {
        auto manager = DynamicCast<NewWifiManager>(m_device->GetRemoteStationManager(i));
        if (manager)
        {
            auto [it, success] = m_wifiManagers.emplace(i, manager);
            NS_ABORT_MSG_UNLESS(success, "Error:  Insertion failed");
            manager->SetController(this);
            found = true;
        }
    }
    NS_ABORT_MSG_UNLESS(found, "Error:  No links with NewWifiManager found");
    NS_ABORT_MSG_UNLESS(m_wifiManagers.size() == m_obssPdAlgorithms.size(),
                        "Error:  Mismatch between NewObssPdAlgorithm and NewWifiManager");
}

void
NewWifiController::ReportRxOk(uint8_t linkId,
                              WifiRemoteStation* station,
                              double rxSnr,
                              WifiMode txMode)
{
    NS_LOG_FUNCTION(this << linkId << station << rxSnr << txMode);
}

void
NewWifiController::ReportRtsFailed(uint8_t linkId, WifiRemoteStation* station)
{
    NS_LOG_FUNCTION(this << linkId << station);
}

void
NewWifiController::ReportDataFailed(uint8_t linkId, WifiRemoteStation* station)
{
    NS_LOG_FUNCTION(this << linkId << station);
}

void
NewWifiController::ReportRtsOk(uint8_t linkId,
                               WifiRemoteStation* st,
                               double ctsSnr,
                               WifiMode ctsMode,
                               double rtsSnr)
{
    NS_LOG_FUNCTION(this << st << ctsSnr << ctsMode << rtsSnr);
}

void
NewWifiController::ReportDataOk(uint8_t linkId,
                                WifiRemoteStation* st,
                                double ackSnr,
                                WifiMode ackMode,
                                double dataSnr,
                                uint16_t dataChannelWidth,
                                uint8_t dataNss)
{
    NS_LOG_FUNCTION(this << linkId << st << ackSnr << ackMode << dataSnr << dataChannelWidth
                         << +dataNss);
}

void
NewWifiController::ReportFinalRtsFailed(uint8_t linkId, WifiRemoteStation* station)
{
    NS_LOG_FUNCTION(this << linkId << station);
}

void
NewWifiController::ReportFinalDataFailed(uint8_t linkId, WifiRemoteStation* station)
{
    NS_LOG_FUNCTION(this << linkId << station);
}

WifiTxVector
NewWifiController::GetDataTxVector(uint8_t linkId, WifiRemoteStation* st, uint16_t allowedWidth)
{
    NS_LOG_FUNCTION(this << linkId << st << allowedWidth);

    auto it = m_wifiManagers.find(linkId);
    Ptr<NewWifiManager> manager = it->second;
    uint8_t nss = std::min(manager->GetMaxNumberOfTransmitStreams(),
                           manager->GetNumberOfSupportedStreamsAccessor(st));
    if (manager->m_dataMode.GetModulationClass() == WIFI_MOD_CLASS_HT)
    {
        nss = 1 + (manager->m_dataMode.GetMcsValue() / 8);
    }
    return WifiTxVector(
        manager->m_dataMode,
        manager->GetDefaultTxPowerLevel(),
        GetPreambleForTransmission(manager->m_dataMode.GetModulationClass(),
                                   manager->GetShortPreambleEnabled()),
        ConvertGuardIntervalToNanoSeconds(manager->m_dataMode,
                                          manager->GetShortGuardIntervalSupportedAccessor(st),
                                          NanoSeconds(manager->GetGuardIntervalAccessor(st))),
        manager->GetNumberOfAntennas(),
        nss,
        0,
        manager->GetPhy()->GetTxBandwidth(
            manager->m_dataMode,
            std::min(allowedWidth, manager->GetChannelWidthAccessor(st))),
        manager->GetAggregationAccessor(st));
}

WifiTxVector
NewWifiController::GetRtsTxVector(uint8_t linkId, WifiRemoteStation* st)
{
    NS_LOG_FUNCTION(this << linkId << st);
    auto it = m_wifiManagers.find(linkId);
    Ptr<NewWifiManager> manager = it->second;
    return WifiTxVector(
        manager->m_ctlMode,
        manager->GetDefaultTxPowerLevel(),
        GetPreambleForTransmission(manager->m_ctlMode.GetModulationClass(),
                                   manager->GetShortPreambleEnabled()),
        ConvertGuardIntervalToNanoSeconds(manager->m_ctlMode,
                                          manager->GetShortGuardIntervalSupportedAccessor(st),
                                          NanoSeconds(manager->GetGuardIntervalAccessor(st))),
        1,
        1,
        0,
        manager->GetPhy()->GetTxBandwidth(manager->m_ctlMode, manager->GetChannelWidthAccessor(st)),
        manager->GetAggregationAccessor(st));
}

void
NewWifiController::ReceiveHeSigA(uint8_t linkId, HeSigAParameters params)
{
    NS_LOG_FUNCTION(this << linkId << +params.bssColor << WToDbm(params.rssiW));

    Ptr<StaWifiMac> mac = m_device->GetMac()->GetObject<StaWifiMac>();
    if (mac && !mac->IsAssociated())
    {
        NS_LOG_DEBUG("This is not an associated STA: skip OBSS PD algorithm");
        return;
    }

    Ptr<HeConfiguration> heConfiguration = m_device->GetHeConfiguration();
    NS_ASSERT(heConfiguration);
    uint8_t bssColor = heConfiguration->GetBssColor();

    if (bssColor == 0)
    {
        NS_LOG_DEBUG("BSS color is 0");
        return;
    }
    if (params.bssColor == 0)
    {
        NS_LOG_DEBUG("Received BSS color is 0");
        return;
    }
    // TODO: SRP_AND_NON-SRG_OBSS-PD_PROHIBITED=1 => OBSS_PD SR is not allowed

    bool isObss = (bssColor != params.bssColor);
    if (isObss)
    {
        auto it = m_obssPdAlgorithms.find(linkId);
        const double obssPdLevel = it->second->GetObssPdLevel();
        if (WToDbm(params.rssiW) < obssPdLevel)
        {
            NS_LOG_DEBUG("Frame is OBSS and RSSI " << WToDbm(params.rssiW)
                                                   << " is below OBSS-PD level of " << obssPdLevel
                                                   << "; reset PHY to IDLE");
            it->second->ResetPhy(params);
        }
        else
        {
            NS_LOG_DEBUG("Frame is OBSS and RSSI is above OBSS-PD level");
        }
    }
}

} // namespace ns3
