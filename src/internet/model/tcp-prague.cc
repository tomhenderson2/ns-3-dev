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

#include "ns3/tcp-prague.h"
#include "ns3/log.h"
#include "ns3/trace-source-accessor.h"
#include "ns3/simulator.h"
#include "ns3/abort.h"
#include "ns3/node.h"
#include "math.h"
#include "ns3/tcp-socket-base.h"
#include "ns3/sequence-number.h"
#include "ns3/double.h"
#include "ns3/nstime.h"

namespace ns3 {

NS_LOG_COMPONENT_DEFINE ("TcpPrague");

NS_OBJECT_ENSURE_REGISTERED (TcpPrague);

TypeId TcpPrague::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::TcpPrague")
    .SetParent<TcpNewReno> ()
    .AddConstructor<TcpPrague> ()
    .SetGroupName ("Internet")
    .AddAttribute ("PragueShiftG",
                   "Parameter G for updating prague_alpha",
                   DoubleValue (0.0625),
                   MakeDoubleAccessor (&TcpPrague::m_g),
                   MakeDoubleChecker<double> (0))
    .AddAttribute ("PragueAlphaOnInit",
                   "Parameter for initial alpha value",
                   DoubleValue (1.0),
                   MakeDoubleAccessor (&TcpPrague::SetPragueAlpha),
                   MakeDoubleChecker<double> (0))
    .AddAttribute ("UseEct0",
                   "Use ECT(0) for ECN codepoint, if false use ECT(1)",
                   BooleanValue (false),
                   MakeBooleanAccessor (&TcpPrague::m_useEct0),
                   MakeBooleanChecker ())
    .AddAttribute ("EnablePacedChirping",
                   "Parameter for enabling Paced Chirping",
                   BooleanValue (false),
                   MakeBooleanAccessor (&TcpPrague::SetPraguePacedChirping),
                   MakeBooleanChecker ())
    .AddAttribute ("RttTarget",
                   "Target RTT to achieve",
                   TimeValue (MilliSeconds (15)),
                   MakeTimeAccessor (&TcpPrague::SetTargetRtt),
                   MakeTimeChecker ())
    .AddAttribute ("RttTransitionDelay",
                   "Number of rounds post Slow Start after which RTT independence is enabled",
                   UintegerValue (100),
                   MakeUintegerAccessor (&TcpPrague::m_rttTransitionDelay),
                   MakeUintegerChecker<uint32_t> ())
    .AddAttribute ("RttScalingMode", "RTT Independence Scaling Heuristic",
                   EnumValue (TcpPrague::RTT_CONTROL_NONE),
                   MakeEnumAccessor (&TcpPrague::SetRttScalingMode),
                   MakeEnumChecker (TcpPrague::RTT_CONTROL_NONE, "None",
                                    TcpPrague::RTT_CONTROL_RATE, "Rate",
                                    TcpPrague::RTT_CONTROL_SCALABLE, "Scalable",
                                    TcpPrague::RTT_CONTROL_ADDITIVE, "Additive"))
    .AddTraceSource ("PraguePacedChirpingCurrentChirp",
                     "Trace last fully received chirp.",
                     MakeTraceSourceAccessor (&TcpPrague::m_chirpTrace),
                     "ns3::Chirp::TracedCallback")
  ;
  return tid;
}

std::string TcpPrague::GetName () const
{
  return "TcpPrague";
}

TcpPrague::TcpPrague ()
  : TcpNewReno ()
{
  NS_LOG_FUNCTION (this);
  m_delayedAckReserved = false;
  m_ceState = false;
  m_ackedBytesEcn = 0;
  m_ackedBytesTotal = 0;
  m_priorRcvNxtFlag = false;
  m_nextSeqFlag = false;
  m_gapAvgNs = 0;
}

TcpPrague::TcpPrague (const TcpPrague& sock)
  : TcpNewReno (sock)
{
  NS_LOG_FUNCTION (this);
  m_delayedAckReserved = (sock.m_delayedAckReserved);
  m_ceState = (sock.m_ceState);
  m_useEct0 = (sock.m_useEct0);
  m_ackedBytesEcn = 0;
  m_ackedBytesTotal = 0;
  m_priorRcvNxtFlag = false;
  m_nextSeqFlag = false;
  m_gapAvgNs = 0;
}

TcpPrague::~TcpPrague (void)
{
  NS_LOG_FUNCTION (this);
}

Ptr<TcpCongestionOps> TcpPrague::Fork (void)
{
  NS_LOG_FUNCTION (this);
  return CopyObject<TcpPrague> (this);
}

void
TcpPrague::Init (Ptr<TcpSocketState> tcb)
{
  NS_LOG_FUNCTION (this << tcb);
  NS_LOG_INFO (this << "Enabling DctcpEcn for TCP Prague");
  tcb->m_useEcn = TcpSocketState::On;
  tcb->m_ecnMode = TcpSocketState::DctcpEcn;
  tcb->m_ectCodePoint = m_useEct0 ? TcpSocketState::Ect0 : TcpSocketState::Ect1;
  tcb->m_pacing = true;
  tcb->m_pacingCaRatio = 100;
  m_round = 0;
}

void
TcpPrague::ReduceCwnd (Ptr<TcpSocketState> tcb)
{
  NS_LOG_FUNCTION (this << tcb);

  /* cwnd is controlled by paced chirping */
  if (IsChirping (tcb))
    {
      return;
    }

  uint32_t val = (int)((1 - m_alpha / 2.0) * tcb->m_cWnd);
  tcb->m_cWnd = std::max (val, 2 * tcb->m_segmentSize);
  if (tcb->m_pacing)
    {
      UpdatePacingRate (tcb);
    }
}

void
TcpPrague::PktsAcked (Ptr<TcpSocketState> tcb, uint32_t segmentsAcked, const Time &rtt)
{
  NS_LOG_FUNCTION (this << tcb << segmentsAcked << rtt);
  m_ackedBytesTotal += segmentsAcked * tcb->m_segmentSize;
  if (tcb->m_ecnState == TcpSocketState::ECN_ECE_RCVD)
    {
      m_ackedBytesEcn += segmentsAcked * tcb->m_segmentSize;
    }
  if (m_nextSeqFlag == false)
    {
      m_nextSeq = tcb->m_nextTxSequence;
      m_nextSeqFlag = true;
    }
  if (tcb->m_lastAckedSeq >= m_nextSeq)
    {
      double bytesEcn;
      if (m_ackedBytesTotal >  0)
        {
          bytesEcn = (double) m_ackedBytesEcn / m_ackedBytesTotal;
        }
      else
        {
          bytesEcn = 0.0;
        }
      if (!ShouldUpdateEwma (tcb) && m_round > 0)
      {
        return;
      }  
      m_alpha = (1.0 - m_g) * m_alpha + m_g * bytesEcn;

      AiAckIncrease (tcb);
      Reset (tcb);
      m_alphaStamp = Simulator::Now ();
      // call prague_new_round
	  if (!(tcb->m_cWnd < tcb->m_ssThresh))
	    {
	      m_round++;
	    }
    }

  if (IsChirping (tcb))
    {
      PacedChirping (tcb, segmentsAcked, rtt);
    }
}

void
TcpPrague::SetPragueAlpha (double alpha)
{
  NS_LOG_FUNCTION (this << alpha);
  m_alpha = alpha;
}

void
TcpPrague::Reset (Ptr<TcpSocketState> tcb)
{
  NS_LOG_FUNCTION (this << tcb);
  m_nextSeq = tcb->m_nextTxSequence;
  m_ackedBytesEcn = 0;
  m_ackedBytesTotal = 0;
}

void
TcpPrague::CeState0to1 (Ptr<TcpSocketState> tcb)
{
  NS_LOG_FUNCTION (this << tcb);
  if (!m_ceState && m_delayedAckReserved && m_priorRcvNxtFlag)
    {
      SequenceNumber32 tmpRcvNxt;
      /* Save current NextRxSequence. */
      tmpRcvNxt = tcb->m_rxBuffer->NextRxSequence ();

      /* Generate previous ack without ECE */
      tcb->m_rxBuffer->SetNextRxSequence (m_priorRcvNxt);
      tcb->m_sendEmptyPacketCallback (TcpHeader::ACK);

      /* Recover current rcv_nxt. */
      tcb->m_rxBuffer->SetNextRxSequence (tmpRcvNxt);
    }

  if (m_priorRcvNxtFlag == false)
    {
      m_priorRcvNxtFlag = true;
    }
  m_priorRcvNxt = tcb->m_rxBuffer->NextRxSequence ();
  m_ceState = true;
  tcb->m_ecnState = TcpSocketState::ECN_CE_RCVD;
}

void
TcpPrague::CeState1to0 (Ptr<TcpSocketState> tcb)
{
  NS_LOG_FUNCTION (this << tcb);
  if (m_ceState && m_delayedAckReserved && m_priorRcvNxtFlag)
    {
      SequenceNumber32 tmpRcvNxt;
      /* Save current NextRxSequence. */
      tmpRcvNxt = tcb->m_rxBuffer->NextRxSequence ();

      /* Generate previous ack with ECE */
      tcb->m_rxBuffer->SetNextRxSequence (m_priorRcvNxt);
      tcb->m_sendEmptyPacketCallback (TcpHeader::ACK | TcpHeader::ECE);

      /* Recover current rcv_nxt. */
      tcb->m_rxBuffer->SetNextRxSequence (tmpRcvNxt);
    }

  if (m_priorRcvNxtFlag == false)
    {
      m_priorRcvNxtFlag = true;
    }
  m_priorRcvNxt = tcb->m_rxBuffer->NextRxSequence ();
  m_ceState = false;

  if (tcb->m_ecnState == TcpSocketState::ECN_CE_RCVD || tcb->m_ecnState == TcpSocketState::ECN_SENDING_ECE)
    {
      tcb->m_ecnState = TcpSocketState::ECN_IDLE;
    }
}

void
TcpPrague::UpdateAckReserved (Ptr<TcpSocketState> tcb,
                              const TcpSocketState::TcpCAEvent_t event)
{
  NS_LOG_FUNCTION (this << tcb << event);
  switch (event)
    {
    case TcpSocketState::CA_EVENT_DELAYED_ACK:
      if (!m_delayedAckReserved)
        {
          m_delayedAckReserved = true;
        }
      break;
    case TcpSocketState::CA_EVENT_NON_DELAYED_ACK:
      if (m_delayedAckReserved)
        {
          m_delayedAckReserved = false;
        }
      break;
    default:
      /* Don't care for the rest. */
      break;
    }
}

void
TcpPrague::CwndEvent (Ptr<TcpSocketState> tcb,
                      const TcpSocketState::TcpCAEvent_t event)
{
  NS_LOG_FUNCTION (this << tcb << event);
  switch (event)
    {
    case TcpSocketState::CA_EVENT_ECN_IS_CE:
      CeState0to1 (tcb);
      break;
    case TcpSocketState::CA_EVENT_ECN_NO_CE:
      CeState1to0 (tcb);
      break;
    case TcpSocketState::CA_EVENT_DELAYED_ACK:
    case TcpSocketState::CA_EVENT_NON_DELAYED_ACK:
      UpdateAckReserved (tcb, event);
      break;
    case TcpSocketState::CA_EVENT_LOSS:
      if (m_pcState == TcpPrague::Active)
        {
          ExitPacedChirping (tcb, false);
        }
      break;
    default:
      /* Don't care for the rest. */
      break;
    }

}

void
TcpPrague::SetPraguePacedChirping (bool pc_enabled)
{
  NS_LOG_FUNCTION (this << pc_enabled);
  if (pc_enabled)
    {
      m_pcState = TcpPrague::Active;
    }
  else
    {
      m_pcState = TcpPrague::Inactive;
    }
}

bool
TcpPrague::IsChirping (Ptr<TcpSocketState> tcb)
{
  return m_pcState == TcpPrague::Active;
}

Ptr<Chirp>
TcpPrague::NewChirp (Ptr<TcpSocketState> tcb)
{
  NS_LOG_FUNCTION (this << tcb);
  if (!IsChirping (tcb))
    {
      return NULL;
    }

  Ptr<Chirp> new_chirp = new Chirp ();
  uint32_t gapStepNs;
  uint32_t initialGapNs;
  uint32_t chirp_lengthNs;
  uint32_t N = m_N;
  uint32_t guardIntervalNs;
  Ptr<Chirp> current_chirp;

  NS_LOG_DEBUG ("NewChirp called, seq:  " << tcb->m_nextTxSequence);

  if (!m_activeChirps.empty ())
    {
      current_chirp = m_activeChirps.front (); /*This is a temporary solution to start 3rd chirp only after first have been analyzed.*/
      if (current_chirp && current_chirp->chirpNumber == 0 && m_nextChirpNumber != 1)
        {
          new_chirp->N = 0;
          return new_chirp; /* Halt transmission with a halt chirp */
        }
    }

  if (m_nextChirpNumber == 0 || m_nextChirpNumber == 1)
    {
      N = 5;
    }
  else if (m_nextChirpNumber == 2 || m_nextChirpNumber == 3)
    {
      N = 8;
    }

  /*Cannot send any more (yet)*/
  if ( m_roundSent == (uint32_t)m_M )
    {
      new_chirp->N = 0;
      return new_chirp;
    }

  /*Initial burst(s)*/
  if (!m_gapAvgNs || m_nextChirpNumber == 0)
    {
      m_gapAvgNs = 0;
    }

  gapStepNs = (uint32_t)std::ceil (((m_geometry - 1.0) * 2) * m_gapAvgNs / N);
  initialGapNs = (uint32_t)(m_gapAvgNs * m_geometry);
  guardIntervalNs = (uint32_t) (tcb->m_minRtt.GetNanoSeconds () / (uint32_t)m_M);
  chirp_lengthNs = initialGapNs + (((N - 2) * ((initialGapNs << 1) - N * gapStepNs + gapStepNs)) >> 1);
  guardIntervalNs = chirp_lengthNs > guardIntervalNs ? m_gapAvgNs : guardIntervalNs - chirp_lengthNs;

  m_roundSent++;

  new_chirp->N = N;
  new_chirp->cntOut = 0;
  new_chirp->gapStepNs = gapStepNs;
  new_chirp->guardIntervalNs = guardIntervalNs;
  new_chirp->initialGapNs = initialGapNs;

  new_chirp->acksRecvd = 0;
  new_chirp->chirpNumber = m_nextChirpNumber++;
  tcb->m_cWnd += (new_chirp->N + 5) * tcb->m_segmentSize + tcb->m_bytesInFlight;

  m_activeChirps.push (new_chirp);

  return new_chirp;
}

void
TcpPrague::PacedChirping (Ptr<TcpSocketState> tcb, uint32_t segmentsAcked,
                          const Time &rtt)
{
  NS_LOG_FUNCTION (this << tcb << segmentsAcked << rtt);

  if (m_activeChirps.empty () || rtt.IsZero ())
    {
      return;
    }

  Ptr<Chirp> current_chirp = m_activeChirps.front ();
  Time queuing_delay = tcb->m_lastRttMeasurment - tcb->m_minRtt;

  if (current_chirp->chirpNumber >= 4U && current_chirp->chirpNumber == m_roundStart)
    {
      StartNewRound (tcb);
    }

  if (current_chirp->chirpNumber == 2U && current_chirp->acksRecvd == 0)
    {
      StartNewRound (tcb);
    }

  /* More rigorous check needed if loss is to be handled */
  if (tcb->m_lastAckedSeq < current_chirp->startSeq)
    {
      NS_LOG_DEBUG ("Ignoring ack for sequence: " << tcb->m_lastAckedSeq << ". Expecting : " << current_chirp->startSeq);
      return;
    }

  /* This can be used to see if ack aggregation is too great for paced chirpings ability to do anything useful. */
  current_chirp->acksRecvd++;

  /* Should only work with quick acks, but what the hell let us see how it behaves */
  for (unsigned int i = 0; i < segmentsAcked; ++i)
    {

      NS_LOG_DEBUG ("Recvd ack nxt seq " << tcb->m_lastAckedSeq << " for " << current_chirp->chirpNumber << ", N= " << current_chirp->N << ",min_rtt " << tcb->m_minRtt.GetNanoSeconds () << ", rtt " << tcb->m_lastRttMeasurment.GetNanoSeconds ());

      current_chirp->queueingDelays.push_back (queuing_delay / segmentsAcked);
      current_chirp->arrivalTimes.push_back (Simulator::Now ());
      current_chirp->ecnMarked.push_back (tcb->m_ecnState == TcpSocketState::ECN_ECE_RCVD);

      if (current_chirp->queueingDelays.size () >= current_chirp->N)  /* Time to analyze this one */

        {
          uint32_t chirp_estimate = 0;

          /* Create the list of gaps */
          current_chirp->actualGaps.push_back (Time (0));
          for (unsigned int i = 1; i < current_chirp->N; ++i)
            {
              NS_ASSERT (current_chirp->timestamps[i] >= current_chirp->timestamps[i - 1]);
              current_chirp->actualGaps.push_back (current_chirp->timestamps[i] - current_chirp->timestamps[i - 1]);
            }

          /* Create a list of inter-arrival times. This is purely for debug */
          for (unsigned int i = 0; i < current_chirp->arrivalTimes.size () - 1; ++i)
            {
              current_chirp->interArrivalTimes.push_back (current_chirp->arrivalTimes[i + 1] - current_chirp->arrivalTimes[i]);
            }

          if (current_chirp->chirpNumber < 2U)
            {
              /* Aggregation of acks render inter-arrival times for the two first chirps useless.
               * However, ns-3 does not implement quick acks heuristic at the start of a connection.. (right?)
               * So, need to improvise */
              if (current_chirp->acksRecvd >= current_chirp->N / 2 && m_gapAvgNs == 0U)
                {
                  chirp_estimate = CalculateInterArrivalTime (tcb, current_chirp, 0);
                }

              /* None of the two first chirps gave an initial estimate.
               * Two options are possible. 1) set a default gap avg, or
               * 2) transition to regular slow start*/
              if (current_chirp->chirpNumber == 1U && m_gapAvgNs == 0U)
                {
                  ExitPacedChirping (tcb, true); /* Use slow start instead.. */
                  return;
                }
            }
          else
            {
              chirp_estimate = Analysechirp (tcb, current_chirp);
            }

          if (current_chirp->chirpNumber == 0)
            {
              StartNewRound (tcb);
            }

          current_chirp->estimate = chirp_estimate;
          PrintChirp (current_chirp);

          UpdateGapAvg (tcb, chirp_estimate);

          if (ShouldTerminate (tcb))
            {
              ExitPacedChirping (tcb, false);
              return;
            }

          m_chirpTrace = current_chirp;
          m_activeChirps.pop ();
          if (m_activeChirps.empty ())
            {
              return;
            }

          current_chirp = m_activeChirps.front ();
        }
    }
}

bool
TcpPrague::ShouldTerminate (Ptr<TcpSocketState> tcb)
{
  uint32_t pkts_in_flight = tcb->m_bytesInFlight / tcb->m_segmentSize;

  if (m_gapAvgNs != 0U && m_nextChirpNumber > 4U)
    {
      NS_LOG_DEBUG ("Packets in flight: " << pkts_in_flight + m_activeChirps.size () << ". Estimated BDP: " << tcb->m_minRtt.GetNanoSeconds () / m_gapAvgNs);
      if (pkts_in_flight >= (tcb->m_minRtt.GetNanoSeconds () / m_gapAvgNs) * 0.95)
        {
          return true;
        }
    }
  return false;
}

void TcpPrague::StartNewRound (Ptr<TcpSocketState> tcb)
{
  m_roundStart = m_nextChirpNumber;
  m_roundSent = 0;
  if (m_nextChirpNumber >= 6)
    {
      m_M = m_M * m_gain;
    }

  NS_LOG_DEBUG ("Starting new round of " << m_M << " chirps, starting with chirp number " << m_roundStart);
}

void TcpPrague::ExitPacedChirping (Ptr<TcpSocketState> tcb, bool fallback_to_slowstart)
{
  if (m_pcState == TcpPrague::Inactive || !IsChirping (tcb))
    {
      return;
    }

  m_pcState = TcpPrague::Inactive;
  tcb->m_cWnd = std::max ((tcb->m_bytesInFlight).Get (), 2 * tcb->m_segmentSize);

  if (!fallback_to_slowstart)     /* This allows slow start to take over if paced chirping fails to be useful */
    {
      NS_LOG_DEBUG ("Falling back to regular slow start");
      tcb->m_ssThresh = tcb->m_cWnd;
    }

  std::queue<Ptr<Chirp> > empty;
  std::swap (m_activeChirps, empty);
  tcb->m_chirp = NULL;
  NS_LOG_DEBUG ("Exiting paced chirping with window: " << tcb->m_cWnd << ". And estimate: " << m_gapAvgNs);
}


void TcpPrague::UpdateGapAvg (Ptr<TcpSocketState> tcb, uint32_t newEstimate)
{
  if (newEstimate == UINT32_MAX)
    {
      return;
    }

  if (m_gapAvgNs == 0U)
    {
      m_gapAvgNs = newEstimate;
    }
  else
    {
      m_gapAvgNs = m_gapAvgNs * (1.0 - m_gapUpdateWeight) + m_gapUpdateWeight * newEstimate;
    }
}

uint32_t
TcpPrague::CalculateInterArrivalTime (Ptr<TcpSocketState> tcb, Ptr<Chirp> chirp, int from)
{
  Time sum = Time (0);
  for (unsigned int i = from; i < chirp->arrivalTimes.size () - 1; ++i)
    {
      Time diff = chirp->arrivalTimes[i + 1] - chirp->arrivalTimes[i];
      chirp->interArrivalTimes.push_back (diff);
      sum += diff;
    }

  if (chirp->interArrivalTimes.size () == 0)
    {
      return UINT32_MAX;
    }

  return sum.GetNanoSeconds () / (chirp->interArrivalTimes.size ());
}

uint32_t
TcpPrague::Analysechirp (Ptr<TcpSocketState> tcb, Ptr<Chirp> chirp)
{
  unsigned int N = chirp->N;
  NS_ASSERT (chirp->timestamps.size () == N);

  int queueing_delta;
  unsigned int excursion_start = 0;
  unsigned int excursion_cnt = 0;
  std::vector<Time> E (N, Time (0));
  unsigned int max_queue = 0;
  unsigned int L = 5;
  unsigned int l = N - 1;

  NS_LOG_DEBUG ("\nAnalysing chirp " << chirp->chirpNumber);
  NS_LOG_DEBUG ("gaps and queue: ");
  int i = 0;
  for (Time t: chirp->actualGaps)
    {
      NS_LOG_DEBUG (t.As (ns3::Time::Unit::NS) << " " << chirp->queueingDelays[i++]);
    }

  for (unsigned int i = 1; i < N; ++i)
    {
      queueing_delta = (chirp->queueingDelays[i] - chirp->queueingDelays[excursion_start]).GetMicroSeconds ();

      bool excursion_continues = false;
      if (excursion_cnt && queueing_delta >= (int)(max_queue * m_excursionIdentificationFraction))
        {
          excursion_continues = true;
        }

      if (chirp->acksRecvd < N && queueing_delta == 0) /* Strong indication of delayed acks */
        {
          excursion_continues = true;
        }

      if (excursion_continues && excursion_cnt)
        {
          max_queue = std::max (max_queue, (unsigned int)queueing_delta);
          excursion_cnt++;
        }
      else
        {
          /* Excursion has ended */
          if (excursion_cnt >= L) /* Excursion was long enough to be considered a significant excursion */
            {
              for (unsigned int j = excursion_start; j < excursion_start + excursion_cnt; ++j)
                {
                  if (chirp->queueingDelays[i] < chirp->queueingDelays[i + 1])
                    {
                      E[j] = chirp->actualGaps[j];
                    }
                }
            }

          excursion_cnt = 0;
          excursion_start = 0;
          max_queue = 0;
        }

      /* Check if a new excursion is starting */
      if (!excursion_cnt && i < N - 1 && (chirp->queueingDelays[i] < chirp->queueingDelays[i + 1]) )
        {
          excursion_start = i;
          max_queue = 0;
          excursion_cnt = 1;
        }
    }

  /* Un-terminated excursion */
  if (excursion_cnt && (excursion_cnt + excursion_start) == N)
    {
      for (unsigned int j = excursion_start; j < excursion_start + excursion_cnt; ++j)
        {
          E[j] = chirp->actualGaps[excursion_start];
        }
      l = excursion_start;
    }

  /*Calculate the average gap*/
  uint64_t gap_avg = 0;
  for (unsigned int i = 1; i < N; ++i)
    {
      if (E[i].GetNanoSeconds () == 0)
        {
          gap_avg += chirp->actualGaps[l].GetNanoSeconds ();
        }
      else
        {
          gap_avg += E[i].GetNanoSeconds ();
        }
    }
  NS_LOG_DEBUG ("estimate: " << gap_avg / (N - 1) << "\n");
  return gap_avg / (N - 1);
}

/* Useful during dev */
void
TcpPrague::PrintChirp (Ptr<Chirp> c)
{
  std::cerr << "\n\nchirp: N: " << c->N
            << ", acks recvs: " << c->acksRecvd
            << ", estimate: " << c->estimate
            << ", initial_gap: " << c->initialGapNs
            << ", step_gap: " << c->gapStepNs
            << ", guard_interval_ns: " << c->guardIntervalNs
            << std::endl;

  std::stringstream ss;
  ss << "Timestamps: ";
  for (Time t: c->timestamps)
    {
      ss << t.GetMicroSeconds () << ",";
    }
  ss << "\n";
  ss << "Gaps: ";
  for (Time t: c->actualGaps)
    {
      ss << t.GetMicroSeconds () << ",";
    }
  ss << "\n";
  ss << "inter arrival times: ";
  for (Time t: c->interArrivalTimes)
    {
      ss << t.GetMicroSeconds () << ",";
    }
  ss << "\n";
  ss << "sequence numbers: ";
  for (SequenceNumber32 s: c->seqNumbers)
    {
      ss << s << ",";
    }
  ss << "\n";
  ss << "send gaps: ";
  for (Time s: c->actualGaps)
    {
      ss << s.GetMicroSeconds () << ",";
    }
  ss << "\n";
  ss << "queueing delays: ";
  for (Time s: c->queueingDelays)
    {
      ss << s.GetMicroSeconds () << ",";
    }
  std::cerr << ss.str ();
}

void
TcpPrague::SetTargetRtt (Time targetRtt)
{
  m_rttTarget = targetRtt;
}

void
TcpPrague::SetRttTransitionDelay (uint32_t rounds)
{
  m_rttTransitionDelay = rounds;
}

void
TcpPrague::SetRttScalingMode (TcpPrague::RttScalingMode_t scalingMode)
{
  m_rttScalingMode = scalingMode;
}

bool
TcpPrague::IsRttIndependent (Ptr<TcpSocketState> tcb)
{
  // equivalent to prague_is_rtt_indep
  if (m_rttScalingMode != RttScalingMode_t::RTT_CONTROL_NONE 
      && !(tcb->m_cWnd < tcb->m_ssThresh) && m_round >= m_rttTransitionDelay)
    {
      return true;
    }
  return false;
}

Time
TcpPrague::GetTargetRtt (Ptr<TcpSocketState> tcb)
{
  // equivalent to prague_target_rtt
  /* Referred from TcpOptionTS::NowToTsValue */
  Time target = m_rttTarget;
  if (m_rttScalingMode != RttScalingMode_t::RTT_CONTROL_ADDITIVE)
    {
      return target;
    }
  Time lastRtt = tcb->m_lastRtt;
  target += lastRtt;
  return target;
}

bool
TcpPrague::ShouldUpdateEwma (Ptr<TcpSocketState> tcb)
{
  // equivalent to prague_should_update_ewma
  bool e2eRttElapsed = !(tcb->m_nextTxSequence < m_nextSeq);

  if (!e2eRttElapsed)
    {
      return false;
    }
  if (m_rttScalingMode == RttScalingMode_t::RTT_CONTROL_NONE)
    {
      return true;
    }
  // bool targetRttElapsed = (GetTargetRtt (tcb) <= std::max(1u /*tcp_mstamp*/ - m_alphaStamp, 0u)); // TODO: find ns-3 equivalent of tcp_mstamp
  // Current attempt is to use Simulator time
  bool targetRttElapsed = (GetTargetRtt (tcb).GetSeconds () <= std::max(Simulator::Now ().GetSeconds () - m_alphaStamp.GetSeconds (), 0.0)); 
  return !IsRttIndependent (tcb) || targetRttElapsed;
}

void
TcpPrague::AiAckIncrease (Ptr<TcpSocketState> tcb)
{
  // equivalent to prague_ai_ack_increase
  Time lastRtt = tcb->m_lastRtt;
  Time maxScaledRtt = MilliSeconds (100);
  if (m_rttScalingMode == RttScalingMode_t::RTT_CONTROL_NONE || m_round < m_rttTransitionDelay || lastRtt > maxScaledRtt)
    {
      m_aiAckIncrease = 1;
      return;
    }

  // Use other heuristics
  if (m_rttScalingMode == RttScalingMode_t::RTT_CONTROL_RATE || m_rttScalingMode == RttScalingMode_t::RTT_CONTROL_ADDITIVE)
    {
      // call prague_rate_scaled_ai_ack_increase
      Time target = GetTargetRtt (tcb);
      if (lastRtt.GetSeconds () > target.GetSeconds ())
        {
          m_aiAckIncrease = 1;
          return;
        }
      m_aiAckIncrease = 1.0 * lastRtt.GetSeconds () * lastRtt.GetSeconds () / (target.GetSeconds () * target.GetSeconds ());
    }
  else
    {
      // call prague_scalable_ai_ack_increase
      double_t R0 = Seconds (0.016).GetSeconds (), R1 = MilliSeconds (0.0015).GetSeconds (); // 16ms and 1.5ms
      double_t increase = R0 / 8 + std::min (std::max (lastRtt.GetSeconds () - R1, 0.0), R0);
      increase = increase * lastRtt.GetSeconds () / R0 * R0;
      m_aiAckIncrease = increase;
    }
}

void
TcpPrague::IncreaseWindow (Ptr<TcpSocketState> tcb, uint32_t segmentsAcked)
{
  NS_LOG_FUNCTION (this << tcb << segmentsAcked);

  if (tcb->m_cWnd < tcb->m_ssThresh)
    {
      if (segmentsAcked >= 1)
        {
          if (m_linuxCwnd)
            {
              tcb->m_cWnd += segmentsAcked;
            }
          else
            {
              tcb->m_cWnd += tcb->m_segmentSize;
            }  
          NS_LOG_INFO ("In SlowStart, updated to cwnd " << tcb->m_cWnd << " ssthresh " << tcb->m_ssThresh);
        }
    }

  if (tcb->m_cWnd >= tcb->m_ssThresh)
    {
      if (segmentsAcked > 0)
        { 
          double adder;
          if (m_linuxCwnd)
            {
              adder = static_cast<double> (segmentsAcked * segmentsAcked) / tcb->m_cWnd.Get ();
            }
          else
            {
              adder = static_cast<double> (tcb->m_segmentSize * tcb->m_segmentSize) / tcb->m_cWnd.Get ();
            }
          adder *= m_aiAckIncrease;
          adder = std::max (1.0, adder);
          tcb->m_cWnd += static_cast<uint32_t> (adder);
          NS_LOG_INFO ("In CongAvoid, updated to cwnd " << tcb->m_cWnd <<
                      " ssthresh " << tcb->m_ssThresh);
        }
    }

  AiAckIncrease (tcb);
  if (tcb->m_pacing)
    {
      UpdatePacingRate (tcb);
    }
}

} // namespace ns3
