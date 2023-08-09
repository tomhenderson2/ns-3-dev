/*
 * Copyright (c) 2005, 2006 INRIA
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
 */

#ifndef MAC_LOW_TRANSMISSION_PARAMETERS_H
#define MAC_LOW_TRANSMISSION_PARAMETERS_H

#include "ns3/block-ack-type.h"
#include "ns3/nstime.h"
#include "ns3/uinteger.h"

namespace ns3
{

/**
 * \brief control how a packet is transmitted.
 * \ingroup wigig
 *
 * The ns3::MacLow::StartTransmission method expects
 * an instance of this class to describe how the packet
 * should be transmitted.
 */
class MacLowTransmissionParameters
{
  public:
    MacLowTransmissionParameters();

    /**
     * Wait ACKTimeout for an Ack. If we get an Ack
     * on time, call MacLowTransmissionListener::GotAck.
     * Call MacLowTransmissionListener::MissedAck otherwise.
     */
    void EnableAck();
    /**
     * Wait the timeout corresponding to the given BlockAck response type.
     *
     * \param type the BlockAck response type
     */
    void EnableBlockAck(BlockAckType type);
    /**
     * A BlockAckRequest of the given type will be transmitted, followed by a
     * BlockAck of the given type.
     *
     * \param barType the Block Ack Request type
     * \param baType the type of the Block Ack solicited by the Block Ack Request
     */
    void EnableBlockAckRequest(BlockAckReqType barType, BlockAckType baType);
    /**
     * Send a RTS, and wait CTSTimeout for a CTS. If we get a
     * CTS on time, call MacLowTransmissionListener::GotCts
     * and send data. Otherwise, call MacLowTransmissionListener::MissedCts
     * and do not send data.
     */
    void EnableRts();
    /**
     * \param size size of next data to send after current packet is
     *        sent in bytes.
     *
     * Add the transmission duration of the next data to the
     * durationId of the outgoing packet and call
     * MacLowTransmissionListener::StartNextFragment at the end of
     * the current transmission + SIFS.
     */
    void EnableNextData(uint32_t size);

    /**
     * \param durationId the value to set in the duration/Id field of
     *        the outgoing packet.
     *
     * Ignore all other durationId calculation and simply force the
     * packet's durationId field to this value.
     */
    void EnableOverrideDurationId(Time durationId);
    /**
     * Do not force the duration/id field of the packet: its
     * value is automatically calculated by the MacLow before
     * calling WigigPhy::Send.
     */
    void DisableOverrideDurationId();
    /**
     * \returns true if a duration/id was forced with
     *         EnableOverrideDurationId, false otherwise.
     */
    bool HasDurationId() const;
    /**
     * \returns the duration/id forced by EnableOverrideDurationId
     */
    Time GetDurationId() const;

    /**
     * Do not wait for Ack after data transmission. Typically
     * used for Broadcast and multicast frames.
     */
    void DisableAck();
    /**
     * Do not send BlockAckRequest after data transmission
     */
    void DisableBlockAckRequest();
    /**
     * Do not send RTS and wait for CTS before sending data.
     */
    void DisableRts();
    /**
     * Do not attempt to send data burst after current transmission
     */
    void DisableNextData();
    /**
     * \returns true if normal ack protocol should be used, false
     *          otherwise.
     *
     * \sa EnableAck
     */
    bool MustWaitNormalAck() const;
    /**
     * \returns true if block ack mechanism is used, false otherwise.
     *
     * \sa EnableBlockAck
     */
    bool MustWaitBlockAck() const;
    /**
     * \returns the selected BlockAck variant.
     *
     * Only call this method if the block ack mechanism is used.
     */
    BlockAckType GetBlockAckType() const;
    /**
     * \returns true if a BlockAckRequest must be sent, false otherwise.
     *
     * Return true if a BlockAckRequest must be sent, false otherwise.
     */
    bool MustSendBlockAckRequest() const;
    /**
     * \returns the selected BlockAckRequest variant.
     *
     * Only call this method if a BlockAckRequest must be sent.
     */
    BlockAckReqType GetBlockAckRequestType() const;
    /**
     * \returns true if RTS should be sent and CTS waited for before
     *          sending data, false otherwise.
     */
    bool MustSendRts() const;
    /**
     * \returns true if EnableNextData was called, false otherwise.
     */
    bool HasNextPacket() const;
    /**
     * \returns the size specified by EnableNextData.
     */
    uint32_t GetNextPacketSize() const;

  private:
    friend std::ostream& operator<<(std::ostream& os, const MacLowTransmissionParameters& params);

    /// Struct storing the type of Ack to wait for
    struct WaitAckType
    {
        enum
        {
            NONE,
            NORMAL,
            BLOCK_ACK
        } m_type;

        BlockAckType m_baType;
    };

    /// Struct storing the type of BAR to send
    struct SendBarType
    {
        enum
        {
            NONE,
            BLOCK_ACK_REQ
        } m_type;

        BlockAckReqType m_barType;
        BlockAckType m_baType;
    };

    uint32_t m_nextSize;       //!< the next size
    WaitAckType m_waitAck;     //!< type of Ack to wait for
    SendBarType m_sendBar;     //!< type of BAR to send
    bool m_sendRts;            //!< whether to send an RTS or not
    Time m_overrideDurationId; //!< override duration ID
};

/**
 * Serialize MacLowTransmissionParameters to ostream in a human-readable form.
 *
 * \param os std::ostream
 * \param params MacLowTransmissionParameters
 * \return std::ostream
 */
std::ostream& operator<<(std::ostream& os, const MacLowTransmissionParameters& params);

} // namespace ns3

#endif /* MAC_LOW_TRANSMISSION_PARAMETERS_H */
