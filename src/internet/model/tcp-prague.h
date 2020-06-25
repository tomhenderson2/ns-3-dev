/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2019 Joakim Misund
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
 * Author: Joakim Misund <joakim.misund@gmail.com>
 *
 */

#ifndef TCP_PRAGUE_H
#define TCP_PRAGUE_H

#include "ns3/tcp-congestion-ops.h"
#include "ns3/tcp-chirp.h"
#include <queue>
#include <numeric>

namespace ns3 {

/**
 * \ingroup congestionOps
 *
 * \brief An implementation of PRAGUE. This model currently implements all features of
 * ns3::TcpDctcp, along with Paced Chirping.
 */

class TcpPrague : public TcpNewReno
{
public:
  /**
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);

  /**
   * Create an unbound tcp socket.
   */
  TcpPrague ();

  /**
   * \brief Copy constructor
   * \param sock the object to copy
   */
  TcpPrague (const TcpPrague& sock);

  /**
   * \brief Destructor
   */
  virtual ~TcpPrague (void);

  /**
   * \brief Get the name of the TCP flavour
   *
   * \return The name of the TCP
   */
  virtual std::string GetName () const;

  /**
   * \brief Set configuration required by congestion control algorithm,
   *        This method will force Ecn mode and will force usage of
   *        either ECT(0) or ECT(1) (depending on the 'UseEct0' attribute),
   *        despite any other configuration in the base classes.
   *
   * \param tcb internal congestion state
   */
  virtual void Init (Ptr<TcpSocketState> tcb);

  virtual Ptr<TcpCongestionOps> Fork ();

  /**
   * \brief Reduce congestion window based on PRAGUE algorithm
   *
   * \param tcb internal congestion state
   */
  virtual void ReduceCwnd (Ptr<TcpSocketState> tcb);

  /**
   * \brief Get information from the acked packet
   *
   * \param tcb internal congestion state
   * \param segmentsAcked count of segments ACKed
   * \param rtt The estimated rtt
   */
  virtual void PktsAcked (Ptr<TcpSocketState> tcb, uint32_t segmentsAcked,
                          const Time &rtt);

  /**
   * \brief Returns true when Congestion Control Algorithm implements CongControl
   *
   * \return true if CC implements CongControl function
   */
  virtual bool HasCongControl () const;

  /**
   * \brief Called when packets are delivered to update cwnd and pacing rate
   *
   * \param tcb internal congestion state
   * \param rc Rate information for the connection
   * \param rs Rate sample (over a period of time) information
   */
  virtual void CongControl (Ptr<TcpSocketState> tcb,
                            const TcpRateOps::TcpRateConnection &rc,
                            const TcpRateOps::TcpRateSample &rs);
                          
  /**
   * \brief Trigger events/calculations on occurrence of congestion window event
   *
   * \param tcb internal state
   * \param event congestion window event which triggered this function
   */
  virtual void CwndEvent (Ptr<TcpSocketState> tcb,
                          const TcpSocketState::TcpCAEvent_t event);

  /**
   * \brief Returns a new chirp
   *
   * \return Pointer to new chirp description
   */
  virtual Ptr<Chirp> NewChirp (Ptr<TcpSocketState> tcb);

  /**
   * \brief Returns whether of not module is chirping
   *
   * \return Boolean.
   */
  virtual bool IsChirping (Ptr<TcpSocketState> tcb);

  typedef enum
  {
    Inactive,
    Active
  } PcState_t;

private:
  /**
   * \brief Changes state of m_ceState to true
   *
   * \param tcb internal congestion state
   */
  void CeState0to1 (Ptr<TcpSocketState> tcb);

  /**
   * \brief Changes state of m_ceState to false
   *
   * \param tcb internal congestion state
   */
  void CeState1to0 (Ptr<TcpSocketState> tcb);

  /**
   * \brief Updates the value of m_delayedAckReserved
   *
   * \param tcb internal congestion state
   * \param event the congestion window event
   */
  void UpdateAckReserved (Ptr<TcpSocketState> tcb,
                          const TcpSocketState::TcpCAEvent_t event);

  /**
   * \brief Resets the value of m_ackedBytesEcn, m_ackedBytesTotal and m_nextSeq
   *
   * \param tcb internal congestion state
   */
  void Reset (Ptr<TcpSocketState> tcb);

  /**
   * \brief Sets the value of m_alpha
   *
   * \param alpha PRAGUE alpha parameter
   */
  void SetPragueAlpha (double alpha);

  /**
   * \brief Toggles use of Paced Chirping
   *
   * \param pc_enabled bool to enable/disable of Paced Chirping
   */
  void SetPraguePacedChirping (bool pc_enabled);

  /**
   * \brief Process acks for paced chirping
   *
   * \param tcb internal congestion state
   * \param segmentsAcked count of segments ACKed
   * \param rtt The estimated rtt
   */
  void PacedChirping (Ptr<TcpSocketState> tcb, uint32_t segmentsAcked,
                      const Time &rtt);

  /**
   * \brief Analyze data from acks of a chirp
   *
   * \param tcb internal congestion state
   * \param chirp to be analysed
   */
  uint32_t Analysechirp (Ptr<TcpSocketState> tcb, Ptr<Chirp> chirp);

  /** \brief Start a new round in Paced Chirping
   *
   * \param tcb internal congestion state
   */
  void StartNewRound (Ptr<TcpSocketState> tcb);

  /** \brief Transition from Paced Chirping to congestion avoidance
   *
   * \param tcb internal congestion state
   */
  void ExitPacedChirping (Ptr<TcpSocketState> tcb, bool fallback_to_slowstart);

  /** \brief Update Paced Chirping's estimate of the average gap
   *
   * \param tcb internal congestion state
   * \param newEstimate An estimate to use for the update
   */
  void UpdateGapAvg (Ptr<TcpSocketState> tcb, uint32_t newEstimate);

  /** \brief Calculate the inter-arrival time of packets in a chirp
   *
   * \param tcb internal congestion state
   * \param chirp to calculate inter-arrival time for
   * \param from Index of the first packet for which the inter-arrival time should be calculated
   */
  uint32_t CalculateInterArrivalTime (Ptr<TcpSocketState> tcb, Ptr<Chirp> chirp, int from);

  /** \brief Check if Paced Chirping should terminate
   *
   * \param tcb internal congestion state
   */
  bool ShouldTerminate (Ptr<TcpSocketState> tcb);

  /** \brief Debug function for printing a chirp
   *
   * \param chirp to print
   */
  void PrintChirp (Ptr<Chirp> c);

  /** \brief Return true if Prague is trying to achieve RTT independence
   * 
   * \param tcb internal congestion state
   */
  bool IsRttIndependent (Ptr<TcpSocketState> tcb);

  /**
   * \brief Return true if Prague EWMA should be updated
   * 
   * \param tcb internal congestion state
   */
  bool ShouldUpdateEwma (Ptr<TcpSocketState> tcb);

  /**
   * \brief Return target RTT, equivalent to prague_target_rtt in Linux
   * 
   * \param tcb internal congestion state
   */
  uint32_t GetTargetRtt (Ptr<TcpSocketState> tcb);

  /**
   * \brief Update the cWnd increase factor per ACK during AI
   * 
   * \param tcb internal congestion state
   */
  void AiAckIncrease (Ptr<TcpSocketState> tcb);

  /**
   * \brief Congestion avoidance algorithm implementation
   *
   * Mimic the function \pname{cong_avoid} in Linux. New segments have been ACKed,
   * and the congestion control duty is to update the window.
   *
   * The function is allowed to change directly cWnd and/or ssThresh.
   *
   * \param tcb internal congestion state
   * \param segmentsAcked count of segments acked
   */
  virtual void IncreaseWindow (Ptr<TcpSocketState> tcb, uint32_t segmentsAcked);

  /**
   * \brief Decide RTT scaling heuristics mode
   */
  typedef enum
  {
    RTT_CONTROL_NONE,      //!< No RTT Independence
    RTT_CONTROL_RATE,      //!< Flows with e2e RTT < target try to achieve same throughput
    RTT_CONTROL_SCALABLE,  //!< At low RTT, trade throughput balance for same marks/RTT
    RTT_CONTROL_ADDITIVE   //!< Behave as a flow operating with extra target RTT
  } RttScalingMode_t;



  uint32_t m_ackedBytesEcn;             //!< Number of acked bytes which are marked
  uint32_t m_ackedBytesTotal;           //!< Total number of acked bytes
  SequenceNumber32 m_priorRcvNxt;       //!< Sequence number of the first missing byte in data
  bool m_priorRcvNxtFlag;               //!< Variable used in setting the value of m_priorRcvNxt for first time
  double m_alpha;                       //!< Parameter used to estimate fraction of sent bytes that encountered congestion
  SequenceNumber32 m_nextSeq;           //!< TCP sequence number threshold for beginning a new observation window
  bool m_nextSeqFlag;                   //!< Variable used in setting the value of m_nextSeq for first time
  bool m_ceState;                       //!< PRAGUE Congestion Experienced state
  bool m_delayedAckReserved;            //!< Delayed Ack state
  double m_g;                           //!< Estimation gain
  bool m_useEct0;                       //!< Use ECT(0) for ECN codepoint

  std::queue<Ptr<Chirp> > m_activeChirps;
  PcState_t m_pcState {Inactive};

  /* Related to updating estimate */
  double m_gapUpdateWeight = 0.5;
  uint32_t m_gapAvgNs = 0;

  /* Related to individual chirps */
  double m_gain = 2.0;
  double m_geometry = 2.0;
  uint32_t m_N = 16;
  uint32_t m_nextChirpNumber = 0;
  /* Analysis of chirps */
  double m_excursionIdentificationFraction = 0.66;

  /* Related to rounds */
  double m_M = 2.0;
  uint32_t m_roundStart = 0;
  uint32_t m_roundSent = 0;

  /* In case tracing is useful */
  TracedValue<Ptr<const Chirp> > m_chirpTrace;

  /* Related to RTT Independence */
  uint32_t m_round = 0;                 //!< Round count since last slow start exit
  RttScalingMode_t m_rttScalingMode {RTT_CONTROL_NONE};  //!< RTT independence scaling mode
  Time m_rttTarget {MilliSeconds (15)};                //!< RTT scaling target
  uint32_t m_rttTransitionDelay {100};  //!< Amount of post-SS rounds to transition to be RTT independent
  uint32_t m_alphaStamp;       //!< EWMA update timestamp
  SequenceNumber32 m_nextSeqRound;    //!< Next sequence we send at start of a round
  double_t m_aiAckIncrease;    // AI increase per non-CE ACKed MSS

};

} // namespace ns3

#endif /* TCP_PRAGUE_H */

