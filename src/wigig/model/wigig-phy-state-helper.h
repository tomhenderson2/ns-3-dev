/*
 * Copyright (c) 2005,2006 INRIA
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

#ifndef WIGIG_PHY_STATE_HELPER_H
#define WIGIG_PHY_STATE_HELPER_H

#include "ns3/callback.h"
#include "ns3/nstime.h"
#include "ns3/object.h"
#include "ns3/traced-callback.h"
#include "ns3/wifi-phy-common.h"
#include "ns3/wifi-phy-state.h"

namespace ns3
{

class WifiPhyListener;
class WigigTxVector;
class WifiMode;
class Packet;
class WigigPsdu;

/**
 * \ingroup wigig
 *
 * This objects implements the PHY state machine of the Wifi device.
 */
class WigigPhyStateHelper : public Object
{
  public:
    /**
     * \brief Get the type ID.
     * \return the object TypeId
     */
    static TypeId GetTypeId();

    WigigPhyStateHelper();

    /**
     * Callback if PSDU successfully received (i.e. if aggregate,
     * it means that at least one MPDU of the A-MPDU was received,
     * considering that the per-MPDU reception status is also provided).
     *
     * arg1: PSDU received successfully
     * arg2: SNR of PSDU in linear scale
     * arg3: TXVECTOR of PSDU
     * arg4: vector of per-MPDU status of reception.
     */
    typedef Callback<void, Ptr<WigigPsdu>, double, const WigigTxVector&, std::vector<bool>>
        RxOkCallback;
    /**
     * Callback if PSDU unsuccessfully received
     *
     * arg1: PSDU received unsuccessfully
     */
    typedef Callback<void, Ptr<WigigPsdu>> RxErrorCallback;

    /**
     * Set a callback for a successful reception.
     *
     * \param callback the RxOkCallback to set
     */
    void SetReceiveOkCallback(RxOkCallback callback);
    /**
     * Set a callback for a failed reception.
     *
     * \param callback the RxErrorCallback to set
     */
    void SetReceiveErrorCallback(RxErrorCallback callback);
    /**
     * Register WifiPhyListener to this WigigPhyStateHelper.
     *
     * \param listener the WifiPhyListener to register
     */
    void RegisterListener(WifiPhyListener* listener);
    /**
     * Remove WifiPhyListener from this WigigPhyStateHelper.
     *
     * \param listener the WifiPhyListener to unregister
     */
    void UnregisterListener(WifiPhyListener* listener);
    /**
     * Return the current state of WigigPhy.
     *
     * \return the current state of WigigPhy
     */
    WifiPhyState GetState() const;
    /**
     * Check whether the current state is CCA busy.
     *
     * \return true if the current state is CCA busy, false otherwise
     */
    bool IsStateCcaBusy() const;
    /**
     * Check whether the current state is IDLE.
     *
     * \return true if the current state is IDLE, false otherwise
     */
    bool IsStateIdle() const;
    /**
     * Check whether the current state is RX.
     *
     * \return true if the current state is RX, false otherwise
     */
    bool IsStateRx() const;
    /**
     * Check whether the current state is TX.
     *
     * \return true if the current state is TX, false otherwise
     */
    bool IsStateTx() const;
    /**
     * Check whether the current state is SWITCHING.
     *
     * \return true if the current state is SWITCHING, false otherwise
     */
    bool IsStateSwitching() const;
    /**
     * Check whether the current state is SLEEP.
     *
     * \return true if the current state is SLEEP, false otherwise
     */
    bool IsStateSleep() const;
    /**
     * Check whether the current state is OFF.
     *
     * \return true if the current state is OFF, false otherwise
     */
    bool IsStateOff() const;
    /**
     * Return the time before the state is back to IDLE.
     *
     * \return the delay before the state is back to IDLE
     */
    Time GetDelayUntilIdle() const;
    /**
     * Return the time the last RX start.
     *
     * \return the time the last RX start.
     */
    Time GetLastRxStartTime() const;
    /**
     * Return the time the last RX end.
     *
     * \return the time the last RX end.
     */
    Time GetLastRxEndTime() const;

    /**
     * Switch state to TX for the given duration.
     *
     * \param txDuration the duration of the TX
     * \param packet the packet
     * \param txPowerDbm the nominal TX power in dBm
     * \param txVector the TX vector of the packet
     */
    void SwitchToTx(Time txDuration,
                    Ptr<const Packet> packet,
                    double txPowerDbm,
                    const WigigTxVector& txVector);
    /**
     * Switch state to RX for the given duration.
     *
     * \param rxDuration the duration of the RX
     */
    void SwitchToRx(Time rxDuration);
    /**
     * Switch state to channel switching for the given duration.
     *
     * \param switchingDuration the duration of required to switch the channel
     */
    void SwitchToChannelSwitching(Time switchingDuration);
    /*
     * Switch from RX after the reception was successful.
     *
     * \param psdu the successfully received PSDU
     * \param snr the SNR of the received PSDU in linear scale
     * \param txVector TXVECTOR of the PSDU
     * \param statusPerMpdu reception status per MPDU
     */
    void SwitchFromRxEndOk(Ptr<WigigPsdu> psdu,
                           double snr,
                           const WigigTxVector& txVector,
                           std::vector<bool> statusPerMpdu);
    /**
     * Switch from RX after the reception failed.
     *
     * \param psdu the PSDU that we failed to received
     * \param snr the SNR of the received PSDU in linear scale
     */
    void SwitchFromRxEndError(Ptr<WigigPsdu> psdu, double snr);

    /**
     * Report correct reception of an PSDU and keep waiting for the TRN Field.
     *
     * \param psdu the successfully received PSDU
     * \param snr the SNR of the received packet
     * \param txVector TXVECTOR of the packet
     * \param statusPerMpdu reception status per MPDU
     */
    void ReportPsduRxOk(Ptr<WigigPsdu> psdu,
                        double snr,
                        const WigigTxVector& txVector,
                        std::vector<bool> statusPerMpdu);
    /**
     * Switch from RX after the reception was successful.
     */
    void SwitchFromRxEndOk();
    /**
     * Report erroronous reception of PSDU and keep waiting for the TRN Field.
     *
     * \param psdu the PSDU that we failed to received
     * \param snr the SNR of the received packet
     */
    void ReportPsduEndError(Ptr<WigigPsdu> psdu, double snr);
    /**
     * Switch from RX after the reception failed.
     */
    void SwitchFromRxEndError();

    /**
     * Switch to CCA busy.
     *
     * \param duration the duration of CCA busy state
     */
    void SwitchMaybeToCcaBusy(Time duration);
    /**
     * Switch to sleep mode.
     */
    void SwitchToSleep();
    /**
     * Switch from sleep mode.
     *
     * \param duration the duration of CCA busy state
     */
    void SwitchFromSleep(Time duration);
    /**
     * Switch to off mode.
     */
    void SwitchToOff();
    /**
     * Switch from off mode.
     *
     * \param duration the duration of CCA busy state
     */
    void SwitchFromOff(Time duration);

    /**
     * TracedCallback signature for state changes.
     *
     * \param [in] start Time when the \pname{state} started.
     * \param [in] duration Amount of time we've been in (or will be in)
     *             the \pname{state}.
     * \param [in] state The state.
     */
    typedef void (*StateTracedCallback)(Time start, Time duration, WifiPhyState state);

    /**
     * TracedCallback signature for receive end OK event.
     *
     * \param [in] packet The received packet.
     * \param [in] snr    The SNR of the received packet in linear scale.
     * \param [in] mode   The transmission mode of the packet.
     * \param [in] preamble The preamble of the packet.
     */
    typedef void (*RxOkTracedCallback)(Ptr<const Packet> packet,
                                       double snr,
                                       WifiMode mode,
                                       WifiPreamble preamble);

    /**
     * TracedCallback signature for receive end error event.
     *
     * \param [in] packet       The received packet.
     * \param [in] snr          The SNR of the received packet in linear scale.
     */
    typedef void (*RxEndErrorTracedCallback)(Ptr<const Packet> packet, double snr);

    /**
     * TracedCallback signature for transmit event.
     *
     * \param [in] packet The received packet.
     * \param [in] mode   The transmission mode of the packet.
     * \param [in] preamble The preamble of the packet.
     * \param [in] power  The transmit power level.
     */
    typedef void (*TxTracedCallback)(Ptr<const Packet> packet,
                                     WifiMode mode,
                                     WifiPreamble preamble,
                                     uint8_t power);

  private:
    /**
     * typedef for a list of WifiPhyListeners
     */
    typedef std::vector<WifiPhyListener*> Listeners;
    /**
     * typedef for a list of WifiPhyListeners iterator
     */
    typedef std::vector<WifiPhyListener*>::iterator ListenersI;

    /**
     * Log the ideal and CCA states.
     */
    void LogPreviousIdleAndCcaBusyStates();

    /**
     * Notify all WifiPhyListener that the transmission has started for the given duration.
     *
     * \param duration the duration of the transmission
     * \param txPowerDbm the nominal TX power in dBm
     */
    void NotifyTxStart(Time duration, double txPowerDbm);
    /**
     * Notify all WifiPhyListener that the reception has started for the given duration.
     *
     * \param duration the duration of the reception
     */
    void NotifyRxStart(Time duration);
    /**
     * Notify all WifiPhyListener that the reception was successful.
     */
    void NotifyRxEndOk();
    /**
     * Notify all WifiPhyListener that the reception was not successful.
     */
    void NotifyRxEndError();
    /**
     * Notify all WifiPhyListener that the CCA has started for the given duration.
     *
     * \param duration the duration of the CCA state
     * \param channelType the channel type for which the CCA busy state is reported.
     * \param per20MhzDurations vector that indicates for how long each 20 MHz subchannel
     *        (corresponding to the index of the element in the vector) is busy and where a zero
     * duration indicates that the subchannel is idle. The vector is non-empty if  the PHY supports
     * 802.11ax or later and if the operational channel width is larger than 20 MHz.
     */
    void NotifyCcaBusyStart(Time duration,
                            WifiChannelListType channelType,
                            const std::vector<Time>& per20MhzDurations);
    /**
     * Notify all WifiPhyListener that we are switching channel with the given channel
     * switching delay.
     *
     * \param duration the delay to switch the channel
     */
    void NotifySwitchingStart(Time duration);
    /**
     * Notify all WifiPhyListener that we are going to sleep
     */
    void NotifySleep();
    /**
     * Notify all WifiPhyListener that we are going to switch off
     */
    void NotifyOff();
    /**
     * Notify all WifiPhyListener that we woke up
     */
    void NotifyWakeup();
    /**
     * Switch the state from RX.
     */
    void DoSwitchFromRx();
    /**
     * Notify all WifiPhyListener that we are going to switch on
     */
    void NotifyOn();

    /**
     * The trace source fired when state is changed.
     */
    TracedCallback<Time, Time, WifiPhyState> m_stateLogger;

    bool m_sleeping;                ///< sleeping
    bool m_isOff;                   ///< switched off
    Time m_endTx;                   ///< end transmit
    Time m_endRx;                   ///< end receive
    Time m_endCcaBusy;              ///< end CCA busy
    Time m_endSwitching;            ///< end switching
    Time m_startTx;                 ///< start transmit
    Time m_startRx;                 ///< start receive
    Time m_startCcaBusy;            ///< start CCA busy
    Time m_startSwitching;          ///< start switching
    Time m_startSleep;              ///< start sleep
    Time m_previousStateChangeTime; ///< previous state change time

    Listeners m_listeners; ///< listeners
    TracedCallback<Ptr<const Packet>, double, WifiMode, WifiPreamble>
        m_rxOkTrace;                                          ///< receive OK trace callback
    TracedCallback<Ptr<const Packet>, double> m_rxErrorTrace; ///< receive error trace callback
    TracedCallback<Ptr<const Packet>, WifiMode, WifiPreamble, uint8_t>
        m_txTrace;                     ///< transmit trace callback
    RxOkCallback m_rxOkCallback;       ///< receive OK callback
    RxErrorCallback m_rxErrorCallback; ///< receive error callback
};

} // namespace ns3

#endif /* WIGIG_PHY_STATE_HELPER_H */
