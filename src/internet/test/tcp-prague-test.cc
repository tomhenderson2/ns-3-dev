/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2020 NITK Surathkal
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
 * Author: Deepak Kumaraswamy <deepakkavoor99@gmail.com>
 *
 */

#include "ns3/test.h"
#include "ns3/log.h"
#include "ns3/tcp-congestion-ops.h"
#include "ns3/tcp-socket-base.h"
#include "ns3/tcp-prague.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("TcpPragueTestSuite");

/**
 * \ingroup internet-test
 * \ingroup tests
 *
 * \brief Testing the congestion avoidance increment on TcpPrague
 */
class TcpPragueIncrementTest : public TestCase
{
public:
  /**
   * \brief Constructor.
   * \param cWnd Congestion window.
   * \param segmentSize Segment size.
   * \param name Test description.
   */
  TcpPragueIncrementTest (uint32_t cWnd, uint32_t segmentSize, Time lastRtt,
                             const std::string &name);

private:
  virtual void DoRun (void);

  uint32_t m_cWnd;        //!< Congestion window.
  uint32_t m_segmentSize; //!< Segment size.
  Time m_lastRtt;         //!< Smoothed RTT
  Ptr<TcpSocketState> m_state;  //!< TCP socket state.
};

TcpPragueIncrementTest::TcpPragueIncrementTest (uint32_t cWnd,
                                                uint32_t segmentSize,
                                                Time lastRtt,
                                                const std::string &name)
  : TestCase (name),
  m_cWnd (cWnd),
  m_segmentSize (segmentSize),
  m_lastRtt (lastRtt)
{
}

void
TcpPragueIncrementTest::DoRun ()
{
  m_state = CreateObject<TcpSocketState> ();

  m_state->m_cWnd = m_cWnd;
  m_state->m_ssThresh = 0; // Be in congestion avoidance state
  m_state->m_segmentSize = m_segmentSize;
  m_state->m_lastRtt = m_lastRtt;

  Time targetRtt (MilliSeconds (15));

  Ptr<TcpPrague> cong = CreateObject <TcpPrague> ();

  cong->Init (m_state);
  cong->SetRttTransitionDelay (0);
  cong->SetRttScalingMode (TcpPrague::RTT_CONTROL_RATE);
  cong->SetTargetRtt (targetRtt);

  cong->AiAckIncrease (m_state);
  cong->IncreaseWindow (m_state, m_segmentSize);

  double adder = static_cast<double> (m_segmentSize * m_segmentSize) / m_cWnd;
  double aiAckIncrease = 1.0 * m_lastRtt.GetSeconds () * m_lastRtt.GetSeconds () / (targetRtt.GetSeconds () * targetRtt.GetSeconds ());
  adder *= aiAckIncrease;
  adder = std::max (1.0, adder);
  m_cWnd += static_cast<uint32_t> (adder);

  NS_TEST_ASSERT_MSG_EQ (m_state->m_cWnd.Get (), m_cWnd,
                         "CWnd has not increased correctly");
}

/**
 * \ingroup internet-test
 * \ingroup tests
 *
 * \brief TCP Prague TestSuite
 */
class TcpPragueTestSuite : public TestSuite
{
public:
  TcpPragueTestSuite () : TestSuite ("tcp-prague-test", UNIT)
  {
    AddTestCase (new TcpPragueIncrementTest (500, 1446, MilliSeconds (1),
                                             "Tcp Prague CA increment test on cWnd with RTT_CONTROL_RATE"));
  }
};

static TcpPragueTestSuite g_tcpPragueTest; //!< Static variable for test initialization

