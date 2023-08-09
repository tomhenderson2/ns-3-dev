/*
 * Copyright (c) 2005, 2009 INRIA
 * Copyright (c) 2009 MIRKO BANCHI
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
 * Authors: Mathieu Lacage <mathieu.lacage@sophia.inria.fr>
 *          Mirko Banchi <mk.banchi@gmail.com>
 *          Stefano Avallone <stavallo@unina.it>
 */

#include "wigig-mac-queue-item.h"

#include "ns3/log.h"
#include "ns3/packet.h"
#include "ns3/simulator.h"
#include "ns3/wifi-mac-trailer.h"
#include "ns3/wifi-utils.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("WigigMacQueueItem");

WigigMacQueueItem::WigigMacQueueItem(Ptr<const Packet> p, const WigigMacHeader& header)
    : WigigMacQueueItem(p, header, Simulator::Now())
{
}

WigigMacQueueItem::WigigMacQueueItem(Ptr<const Packet> p, const WigigMacHeader& header, Time tstamp)
    : m_packet(p),
      m_header(header),
      m_tstamp(tstamp),
      m_isShortSsw(false)
{
    if (header.IsQosData() && header.IsQosAmsdu())
    {
        m_msduList = WigigMsduAggregator::Deaggregate(p->Copy());
    }
}

WigigMacQueueItem::WigigMacQueueItem(Ptr<const Packet> p)
    : m_packet(p),
      m_tstamp(Simulator::Now()),
      m_isShortSsw(true)
{
}

WigigMacQueueItem::~WigigMacQueueItem()
{
}

Ptr<const Packet>
WigigMacQueueItem::GetPacket() const
{
    return m_packet;
}

const WigigMacHeader&
WigigMacQueueItem::GetHeader() const
{
    return m_header;
}

WigigMacHeader&
WigigMacQueueItem::GetHeader()
{
    return m_header;
}

Mac48Address
WigigMacQueueItem::GetDestinationAddress() const
{
    return m_header.GetAddr1();
}

Time
WigigMacQueueItem::GetTimeStamp() const
{
    return m_tstamp;
}

uint32_t
WigigMacQueueItem::GetSize() const
{
    if (m_isShortSsw)
    {
        NS_ABORT_MSG_IF(m_packet->GetSize() != 6, "Short SSW packets have payload of 6 Bytes");
        return m_packet->GetSize();
    }
    else
    {
        return m_packet->GetSize() + m_header.GetSerializedSize() + WIFI_MAC_FCS_LENGTH;
    }
}

Ptr<Packet>
WigigMacQueueItem::GetProtocolDataUnit() const
{
    Ptr<Packet> mpdu = m_packet->Copy();
    if (!m_isShortSsw)
    {
        mpdu->AddHeader(m_header);
        AddWifiMacTrailer(mpdu);
    }
    return mpdu;
}

void
WigigMacQueueItem::Aggregate(Ptr<const WigigMacQueueItem> msdu)
{
    NS_ASSERT(msdu);
    NS_LOG_FUNCTION(this << *msdu);
    NS_ABORT_MSG_IF(!msdu->GetHeader().IsQosData() || msdu->GetHeader().IsQosAmsdu(),
                    "Only QoS data frames that do not contain an A-MSDU can be aggregated");

    if (m_msduList.empty())
    {
        // An MSDU is going to be aggregated to this MPDU, hence this has to be an A-MSDU now
        Ptr<const WigigMacQueueItem> firstMsdu = Create<const WigigMacQueueItem>(*this);
        m_packet = Create<Packet>();
        DoAggregate(firstMsdu);

        m_header.SetQosAmsdu();
        // Set Address3 according to Table 9-26 of 802.11-2016
        if (m_header.IsToDs() && !m_header.IsFromDs())
        {
            // from STA to AP: BSSID is in Address1
            m_header.SetAddr3(m_header.GetAddr1());
        }
        else if (!m_header.IsToDs() && m_header.IsFromDs())
        {
            // from AP to STA: BSSID is in Address2
            m_header.SetAddr3(m_header.GetAddr2());
        }
        // in the WDS case (ToDS = FromDS = 1), both Address 3 and Address 4 need
        // to be set to the BSSID, but neither Address 1 nor Address 2 contain the
        // BSSID. Hence, it is left up to the caller to set these Address fields.
    }
    DoAggregate(msdu);
}

void
WigigMacQueueItem::DoAggregate(Ptr<const WigigMacQueueItem> msdu)
{
    NS_LOG_FUNCTION(this << *msdu);

    // build the A-MSDU Subframe header
    AmsduSubframeHeader hdr;
    /*
     * (See Table 9-26 of 802.11-2016)
     *
     * ToDS | FromDS |  DA   |  SA
     *   0  |   0    | Addr1 | Addr2
     *   0  |   1    | Addr1 | Addr3
     *   1  |   0    | Addr3 | Addr2
     *   1  |   1    | Addr3 | Addr4
     */
    hdr.SetDestinationAddr(msdu->GetHeader().IsToDs() ? msdu->GetHeader().GetAddr3()
                                                      : msdu->GetHeader().GetAddr1());
    hdr.SetSourceAddr(!msdu->GetHeader().IsFromDs()
                          ? msdu->GetHeader().GetAddr2()
                          : (!msdu->GetHeader().IsToDs() ? msdu->GetHeader().GetAddr3()
                                                         : msdu->GetHeader().GetAddr4()));
    hdr.SetLength(static_cast<uint16_t>(msdu->GetPacket()->GetSize()));

    m_msduList.emplace_back(msdu->GetPacket(), hdr);

    // build the A-MSDU
    NS_ASSERT(m_packet);
    Ptr<Packet> amsdu = m_packet->Copy();

    // pad the previous A-MSDU subframe if the A-MSDU is not empty
    if (m_packet->GetSize() > 0)
    {
        uint8_t padding = WigigMsduAggregator::CalculatePadding(m_packet->GetSize());

        if (padding)
        {
            amsdu->AddAtEnd(Create<Packet>(padding));
        }
    }

    // add A-MSDU subframe header and MSDU
    Ptr<Packet> amsduSubframe = msdu->GetPacket()->Copy();
    amsduSubframe->AddHeader(hdr);
    amsdu->AddAtEnd(amsduSubframe);
    m_packet = amsdu;

    /* "The expiration of the A-MSDU lifetime timer occurs only when the lifetime
     * timer of all of the constituent MSDUs of the A-MSDU have expired" (Section
     * 10.12 of 802.11-2016)
     */
    // The timestamp of the A-MSDU is the most recent among those of the MSDUs
    m_tstamp = Max(m_tstamp, msdu->GetTimeStamp());
}

WigigMsduAggregator::DeaggregatedMsdusCI
WigigMacQueueItem::begin()
{
    return m_msduList.begin();
}

WigigMsduAggregator::DeaggregatedMsdusCI
WigigMacQueueItem::end()
{
    return m_msduList.end();
}

void
WigigMacQueueItem::Print(std::ostream& os) const
{
    os << "size=" << m_packet->GetSize() << ", to=" << m_header.GetAddr1()
       << ", seqN=" << m_header.GetSequenceNumber()
       << ", lifetime=" << (Simulator::Now() - m_tstamp).GetMicroSeconds() << "us";
    if (m_header.IsQosData())
    {
        os << ", tid=" << +m_header.GetQosTid();
        if (m_header.IsQosNoAck())
        {
            os << ", ack=NoAck";
        }
        else if (m_header.IsQosAck())
        {
            os << ", ack=NormalAck";
        }
        else if (m_header.IsQosBlockAck())
        {
            os << ", ack=BlockAck";
        }
    }
}

std::ostream&
operator<<(std::ostream& os, const WigigMacQueueItem& item)
{
    item.Print(os);
    return os;
}

} // namespace ns3
