/*
 * Copyright (c) 2013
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
 * Author: Ghada Badawy <gbadawy@gmail.com>
 *         Stefano Avallone <stavallo@unina.it>
 */

#include "wigig-mpdu-aggregator.h"

#include "mac-low.h"
#include "wigig-ctrl-headers.h"
#include "wigig-mac-queue-item.h"
#include "wigig-mac-queue.h"
#include "wigig-mac.h"
#include "wigig-msdu-aggregator.h"
#include "wigig-net-device.h"
#include "wigig-phy.h"
#include "wigig-qos-txop.h"
#include "wigig-remote-station-manager.h"
#include "wigig-tx-vector.h"

#include "ns3/ampdu-subframe-header.h"
#include "ns3/log.h"
#include "ns3/packet.h"
#include "ns3/wifi-mac-trailer.h"

NS_LOG_COMPONENT_DEFINE("WigigMpduAggregator");

namespace ns3
{

NS_OBJECT_ENSURE_REGISTERED(WigigMpduAggregator);

TypeId
WigigMpduAggregator::GetTypeId()
{
    static TypeId tid = TypeId("ns3::WigigMpduAggregator")
                            .SetParent<Object>()
                            .SetGroupName("Wigig")
                            .AddConstructor<WigigMpduAggregator>();
    return tid;
}

WigigMpduAggregator::WigigMpduAggregator()
{
}

WigigMpduAggregator::~WigigMpduAggregator()
{
}

void
WigigMpduAggregator::SetEdcaQueues(EdcaQueues edcaQueues)
{
    m_edca = edcaQueues;
}

void
WigigMpduAggregator::Aggregate(Ptr<const WigigMacQueueItem> mpdu, Ptr<Packet> ampdu, bool isSingle)
{
    NS_LOG_FUNCTION(mpdu << ampdu << isSingle);
    NS_ASSERT(ampdu);
    // if isSingle is true, then ampdu must be empty
    NS_ASSERT(!isSingle || ampdu->GetSize() == 0);

    // pad the previous A-MPDU subframe if the A-MPDU is not empty
    if (ampdu->GetSize() > 0)
    {
        uint8_t padding = CalculatePadding(ampdu->GetSize());

        if (padding)
        {
            Ptr<Packet> pad = Create<Packet>(padding);
            ampdu->AddAtEnd(pad);
        }
    }

    // add MPDU header and trailer
    Ptr<Packet> tmp = mpdu->GetPacket()->Copy();
    tmp->AddHeader(mpdu->GetHeader());
    AddWifiMacTrailer(tmp);

    // add A-MPDU subframe header and MPDU to the A-MPDU
    AmpduSubframeHeader hdr = GetAmpduSubframeHeader(tmp->GetSize(), isSingle);

    tmp->AddHeader(hdr);
    ampdu->AddAtEnd(tmp);
}

uint32_t
WigigMpduAggregator::GetSizeIfAggregated(uint32_t mpduSize, uint32_t ampduSize)
{
    NS_LOG_FUNCTION(mpduSize << ampduSize);

    return ampduSize + CalculatePadding(ampduSize) + 4 + mpduSize;
}

uint32_t
WigigMpduAggregator::GetMaxAmpduSize(Mac48Address recipient,
                                     uint8_t tid,
                                     WifiModulationClass modulation) const
{
    NS_LOG_FUNCTION(this << recipient << +tid << modulation);

    AcIndex ac = QosUtilsMapTidToAc(tid);
    Ptr<WigigQosTxop> qosWigigTxop = m_edca.find(ac)->second;
    Ptr<WigigNetDevice> device =
        DynamicCast<WigigNetDevice>(qosWigigTxop->GetLow()->GetPhy()->GetDevice());
    NS_ASSERT(device);
    Ptr<WigigRemoteStationManager> stationManager = device->GetRemoteStationManager();
    NS_ASSERT(stationManager);

    // Find the A-MPDU max size configured on this device
    UintegerValue size;

    switch (ac)
    {
    case AC_BE:
        device->GetMac()->GetAttribute("BE_MaxAmpduSize", size);
        break;
    case AC_BK:
        device->GetMac()->GetAttribute("BK_MaxAmpduSize", size);
        break;
    case AC_VI:
        device->GetMac()->GetAttribute("VI_MaxAmpduSize", size);
        break;
    case AC_VO:
        device->GetMac()->GetAttribute("VO_MaxAmpduSize", size);
        break;
    default:
        NS_ABORT_MSG("Unknown AC " << ac);
        return 0;
    }

    uint32_t maxAmpduSize = size.Get();

    if (maxAmpduSize == 0)
    {
        NS_LOG_DEBUG("A-MPDU Aggregation is disabled on this station for AC " << ac);
        return 0;
    }

    // Determine the constraint imposed by the recipient based on the PPDU
    // format used to transmit the A-MPDU
    if ((modulation == WIFI_MOD_CLASS_DMG_SC) || (modulation == WIFI_MOD_CLASS_DMG_OFDM))
    {
        // Retrieve the Capabilities elements advertised by the recipient
        auto dmgCapabilities = stationManager->GetStationDmgCapabilities(recipient);
        NS_ABORT_MSG_IF(!dmgCapabilities.has_value(), "DMG Capabilities element not received");
        maxAmpduSize = std::min(maxAmpduSize, dmgCapabilities.value().get().GetMaxAmpduLength());
    }
    else
    {
        NS_LOG_DEBUG("A-MPDU aggregation is not available for non-HT PHYs");
        maxAmpduSize = 0;
    }

    return maxAmpduSize;
}

uint8_t
WigigMpduAggregator::CalculatePadding(uint32_t ampduSize)
{
    return (4 - (ampduSize % 4)) % 4;
}

AmpduSubframeHeader
WigigMpduAggregator::GetAmpduSubframeHeader(uint16_t mpduSize, bool isSingle)
{
    AmpduSubframeHeader hdr;
    hdr.SetLength(mpduSize);
    if (isSingle)
    {
        hdr.SetEof(1);
    }
    return hdr;
}

std::vector<Ptr<WigigMacQueueItem>>
WigigMpduAggregator::GetNextAmpdu(Ptr<const WigigMacQueueItem> mpdu,
                                  const WigigTxVector& txVector,
                                  Time ppduDurationLimit) const
{
    NS_LOG_FUNCTION(this << *mpdu << ppduDurationLimit);
    std::vector<Ptr<WigigMacQueueItem>> mpduList;
    Mac48Address recipient = mpdu->GetHeader().GetAddr1();

    NS_ASSERT(mpdu->GetHeader().IsQosData() && !recipient.IsBroadcast());

    uint8_t tid = GetTid(mpdu->GetPacket(), mpdu->GetHeader());
    auto edcaIt = m_edca.find(QosUtilsMapTidToAc(tid));
    NS_ASSERT(edcaIt != m_edca.end());

    WifiModulationClass modulation = txVector.GetMode().GetModulationClass();
    uint32_t maxAmpduSize = GetMaxAmpduSize(recipient, tid, modulation);

    if (maxAmpduSize == 0)
    {
        NS_LOG_DEBUG("A-MPDU aggregation disabled");
        return mpduList;
    }

    // Have to make sure that the block ack agreement is established before sending an A-MPDU
    if (edcaIt->second->GetBaAgreementEstablished(recipient, tid))
    {
        /* here is performed MPDU aggregation */
        uint16_t startingSequenceNumber = edcaIt->second->GetBaStartingSequence(recipient, tid);
        Ptr<WigigMacQueueItem> nextMpdu;
        uint16_t maxMpdus = edcaIt->second->GetBaBufferSize(recipient, tid);
        uint32_t currentAmpduSize = 0;

        // check if the received MPDU meets the size and duration constraints
        if (edcaIt->second->GetLow()->IsWithinSizeAndTimeLimits(mpdu,
                                                                txVector,
                                                                0,
                                                                ppduDurationLimit))
        {
            // MPDU can be aggregated
            nextMpdu = Copy(mpdu);
        }

        while (nextMpdu)
        {
            /* if we are here, nextMpdu can be aggregated to the A-MPDU.
             * nextMpdu may be any of the following:
             * (a) an A-MSDU (with all the constituent MSDUs dequeued from
             *     the EDCA queue)
             * (b) an MSDU dequeued from the EDCA queue
             * (c) a retransmitted MSDU or A-MSDU dequeued from the BA Manager queue
             * (d) an MPDU that was aggregated in an A-MPDU which was not
             *     transmitted (e.g., because the RTS/CTS exchange failed)
             */

            currentAmpduSize = GetSizeIfAggregated(nextMpdu->GetSize(), currentAmpduSize);

            NS_LOG_DEBUG("Adding packet with sequence number "
                         << nextMpdu->GetHeader().GetSequenceNumber()
                         << " to A-MPDU, packet size = " << nextMpdu->GetSize()
                         << ", A-MPDU size = " << currentAmpduSize);

            // Always use the Normal Ack policy (Implicit Block Ack), for now
            nextMpdu->GetHeader().SetQosAckPolicy(WigigMacHeader::NORMAL_ACK);

            mpduList.push_back(nextMpdu);

            // If allowed by the BA agreement, get the next MPDU
            nextMpdu = nullptr;

            Ptr<const WigigMacQueueItem> peekedMpdu;
            peekedMpdu = edcaIt->second->PeekNextFrame(tid, recipient);
            if (peekedMpdu)
            {
                uint16_t currentSequenceNumber = peekedMpdu->GetHeader().GetSequenceNumber();

                if (IsInWindow(currentSequenceNumber, startingSequenceNumber, maxMpdus))
                {
                    // dequeue the frame if constraints on size and duration limit are met.
                    // Note that the dequeued MPDU differs from the peeked MPDU if A-MSDU
                    // aggregation is performed during the dequeue
                    NS_LOG_DEBUG("Trying to aggregate another MPDU");
                    nextMpdu = edcaIt->second->DequeuePeekedFrame(peekedMpdu,
                                                                  txVector,
                                                                  true,
                                                                  currentAmpduSize,
                                                                  ppduDurationLimit);
                }
            }
        }
        if (mpduList.size() == 1)
        {
            // return an empty vector if it was not possible to aggregate at least two MPDUs
            mpduList.clear();
        }
    }
    return mpduList;
}

} // namespace ns3
