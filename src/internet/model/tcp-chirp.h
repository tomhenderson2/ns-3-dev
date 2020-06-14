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

#ifndef TCPCHIRP_H
#define TCPCHIRP_H

#include "ns3/simple-ref-count.h"
#include "ns3/timer.h"
#include "ns3/sequence-number.h"

namespace ns3 {

/**
 * \ingroup tcp
 * \defgroup chirpDesc Chirp Description.
 *
 * The structure of a "chirp" used in Paced Chirping
 */

/**
 * \ingroup chirpDesc
 *
 * \brief Chirp class
 *
 * A chirp is a sequence of packets sent at an increasing rate.
 * The inter-send gaps between subsequent chirps follow a 
 * decreasing trend. A chirp has a total duration, defined by 
 * the sum of gaps between consecutive packets of the chirp.
 * The gaps within a chirp follow an arithmetic progression.
 * 
 * Multiple chirps spread over an RTT allow for better estimation
 * of available capacity.
 * The concept behind Paced Chirping is well described here:
 * https://www.duo.uio.no/handle/10852/63604
 * 
 */
class Chirp : public SimpleRefCount<Chirp>
{
public:
  Chirp ()
    {

    }

  typedef void (* TracedCallback) (Ptr<const Chirp> chirp);

  uint16_t N;                 //!< Number of packets in the chirp
  uint16_t cntOut;            //!< Number of packets in-flight
  uint64_t gapStepNs;         
  uint64_t guardIntervalNs;
  uint64_t initialGapNs;
  /*Useful data that the kernel should provide to the CC module*/
  std::vector<Time> timestamps;
  std::vector<SequenceNumber32> seqNumbers;

  SequenceNumber32 startSeq;  //!< Number of received ACK, corrected with the coefficient a
  SequenceNumber32 endSeq;

  /* Used by the module for analyzing the chirps */
  uint32_t chirpNumber;
  uint32_t acksRecvd;
  std::vector<Time> queueingDelays;
  std::vector<Time> arrivalTimes;
  std::vector<Time> interArrivalTimes;
  std::vector<Time> actualGaps;
  std::vector<bool> ecnMarked;

  /* For tracing */
  uint32_t estimate;

};
}

#endif // TCPCHIRP_H
