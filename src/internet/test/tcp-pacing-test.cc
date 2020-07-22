/* -*-  Mode: C++; c-file-style: "gnu"; indent-tabs-mode:nil; -*- */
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
 * Authors: Deepak Kumaraswamy <deepakkavoor99@gmail.com>
 *
 */
#include "ns3/log.h"
#include "ns3/simple-channel.h"
#include "ns3/config.h"
#include "ns3/test.h"
#include "tcp-general-test.h"
#include "ns3/tcp-prague.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("TcpPacingTestSuite");

/**
 * \ingroup internet-test
 * \ingroup tests
 *
 * \brief Test the behavior of TCP pacing
 *
 * This test checks that packets are paced at correct intervals
 * If you modify the values of pacingSsRatio and pacingCaRatio herein,
 * ensure that you also change the default values defined in the congestion
 * control TcpNewReno to match.
 *
 * This test environment uses an RTT of 100ms
 * The time interval "timeDiff" between two consecutive packet transmissions is measured
 * Since pacingRate = (factor * cwnd) / rtt
 * and using the fact that each packet transmission sends segmentSize bytes, we expect that
 * segmentSize / timeDiff should equal pacingRate
 *
 * Therefore, ensure that timeDiff lies within an acceptable error margin of
 * segmentSize * rtt / (factor * cwnd)
 * The error margin was chosen to be 2ms based on the observed differences during logging,
 * that could be due to delay introduced by the application's send process)
 *
 * This check should not be performed for a packet transmission after sender has sent all
 * bytes corresponding to cwnd and is awaiting an ACK from the receiver
 * Pacing check should be performed when the sender is actively sending packets from cwnd
 *
 * The same argument applies when the sender has finished sending packets and is awaiting a
 * FIN/ACK from the receiver, to send the final ACK
 *
 * As defined in TcpNewReno::UpdatePacingRate, different pacing ratios are used when
 * cwnd < ssThresh / 2 and when cwnd > ssThresh / 2
 */
class
TcpPacingTest : public TcpGeneralTest
{
public:
  /**
   * \brief Constructor.
   * \param segmentSize Segment size.
   * \param packetSize Size of the packets.
   * \param packets Number of packets.
   * \param pacingSsRatio Pacing Ratio during Slow Start
   * \param pacingCaRatio Pacing Ratio during Congestion Avoidance
   * \param congControl Type of congestion control.
   * \param desc The test description.
   */
  TcpPacingTest (uint32_t segmentSize, uint32_t packetSize,
                 uint32_t packets, uint16_t pacingSsRatio, uint16_t pacingCaRatio, bool shouldPaceInitialWindow,
                 TypeId& congControl, const std::string &desc);

protected:
  virtual void SsThreshTrace (uint32_t oldValue, uint32_t newValue);
  virtual void CWndTrace (uint32_t oldValue, uint32_t newValue);
  virtual void BytesInFlightTrace (uint32_t oldValue, uint32_t newValue);
  virtual void Tx (const Ptr<const Packet> p, const TcpHeader &h, SocketWho who);
  virtual void Rx (const Ptr<const Packet> p, const TcpHeader &h, SocketWho who);
  virtual void QueueDrop (SocketWho who);
  virtual void PhyDrop (SocketWho who);
  virtual void NormalClose (SocketWho who);

  virtual void ConfigureEnvironment ();
  virtual void ConfigureProperties ();

private:
  uint32_t m_segmentSize;             //!< Segment size
  uint32_t m_packetSize;              //!< Size of the packets
  uint32_t m_packets;                 //!< Number of packets
  EventId  m_event;                   //!< Check event
  bool     m_initial;                 //!< True on first run
  uint32_t m_initialCwnd;             //!< Initial value of cWnd
  uint32_t m_curSsThresh;             //!< Current slow start threshold
  uint32_t m_curCwnd;                 //!< Current sender cWnd
  bool     m_isFullCwndSent;          //!< True if all bytes for that cWnd is sent and sender is waiting for an ACK
  uint32_t m_bytesInFlight;           //!< Current bytes in flight
  Time     m_prevTxTime;              //!< Time when Tx was previously called
  uint16_t m_pacingSsRatio;           //!< Pacing factor during Slow Start
  uint16_t m_pacingCaRatio;           //!< Pacing factor during Congestion Avoidance
  bool     m_shouldPaceInitialWindow; //!< True if initial window should be paced
  bool     m_isConnAboutToEnd;        //!< True when sender receives a FIN/ACK from receiver
};


TcpPacingTest::TcpPacingTest (uint32_t segmentSize,
                              uint32_t packetSize,
                              uint32_t packets,
                              uint16_t pacingSsRatio,
                              uint16_t pacingCaRatio,
                              bool shouldPaceInitialWindow,
                              TypeId &typeId,
                              const std::string &desc)
  : TcpGeneralTest (desc),
    m_segmentSize (segmentSize),
    m_packetSize (packetSize),
    m_packets (packets),
    m_initial (true),
    m_initialCwnd (10),
    m_curCwnd (0),
    m_isFullCwndSent (true),
    m_bytesInFlight (0),
    m_prevTxTime (0),
    m_pacingSsRatio (pacingSsRatio),
    m_pacingCaRatio (pacingCaRatio),
    m_shouldPaceInitialWindow (shouldPaceInitialWindow),
    m_isConnAboutToEnd (false)
{
  m_congControlTypeId = typeId;
}

void
TcpPacingTest::ConfigureEnvironment ()
{
  TcpGeneralTest::ConfigureEnvironment ();
  SetAppPktSize (m_packetSize);
  SetAppPktCount (m_packets);
  SetMTU (1500);
  SetTransmitStart (Seconds (1));
  SetPropagationDelay (MilliSeconds (50));
}

void TcpPacingTest::ConfigureProperties ()
{
  TcpGeneralTest::ConfigureProperties ();
  SetSegmentSize (SENDER, m_segmentSize);
  SetInitialSsThresh (SENDER, 1e6);
  SetInitialCwnd (SENDER, m_initialCwnd);
  SetPacingStatus (SENDER, true);
  SetPaceInitialWindow (SENDER, m_shouldPaceInitialWindow);
}

void
TcpPacingTest::SsThreshTrace (uint32_t oldValue, uint32_t newValue)
{
  NS_LOG_FUNCTION (this << oldValue << newValue);
  m_curSsThresh = newValue;
}

void
TcpPacingTest::CWndTrace (uint32_t oldValue, uint32_t newValue)
{
  m_curCwnd = newValue;
  if (m_initial)
    {
      m_initial = false;
      return;
    }
}

void
TcpPacingTest::BytesInFlightTrace (uint32_t oldValue, uint32_t newValue)
{
  m_bytesInFlight = newValue;
}

void
TcpPacingTest::Rx (const Ptr<const Packet> p, const TcpHeader &h, SocketWho who)
{
  if (who == SENDER)
    {
      uint8_t flags = h.GetFlags ();
      uint8_t hasFin = flags & TcpHeader::FIN;
      uint8_t hasAck = flags & TcpHeader::ACK;
      if (hasFin && hasAck)
        {
          m_isConnAboutToEnd = true;
        }
      else
        {
          m_isConnAboutToEnd = false;
        }
    }
}

void
TcpPacingTest::Tx (const Ptr<const Packet> p, const TcpHeader &h, SocketWho who)
{
  NS_LOG_FUNCTION (this << p << h << who);

  // Sender starts transmitting packets at (1 + epsilon) seconds
  Time epsilon = NanoSeconds (10);
  bool dataTransmissionStart = (Simulator::Now () >= epsilon + Seconds (1));
  if (who == SENDER)
    {
      Time rtt = 2 * GetPropagationDelay ();
      Time timeDiff = Simulator::Now () - m_prevTxTime;

      // timeDiffPacing denotes the theoretically expected packet pacing interval
      double_t timeDiffPacing, factor;
      if (!m_isFullCwndSent && !m_isConnAboutToEnd && dataTransmissionStart)
        {
          if (m_curCwnd < m_curSsThresh / 2)
            {
              factor = (double_t) m_pacingSsRatio / 100;
            }
          else
            {
              factor = (double_t) m_pacingCaRatio / 100;
            }

          Time errorMargin;
          if (!m_shouldPaceInitialWindow && m_curCwnd == m_initialCwnd * m_segmentSize)
            {
              // If initial cwnd is not paced, we expect packet pacing interval to be zero
              timeDiffPacing = 0;
            }
          else
            {
              // Use the estimate according to update equation
              timeDiffPacing = (double_t) (m_segmentSize * rtt.GetSeconds ()) / (factor * m_curCwnd);
            }

          // Add a small epsilon to prevent precision issues during comparison
          errorMargin = MilliSeconds (2) + epsilon;
          NS_TEST_ASSERT_MSG_LT_OR_EQ (std::abs (timeDiff.GetSeconds () - timeDiffPacing), errorMargin.GetSeconds (), "Packet delivery in slow start didn't match pacing rate");
          NS_LOG_DEBUG (" timeDiff " << timeDiff.GetSeconds () <<
                        " timeDiffPacing " << timeDiffPacing <<
                        " difference " << std::abs (timeDiff.GetSeconds () - timeDiffPacing) <<
                        " errorMargin " << errorMargin.GetSeconds () << "\n");
        }

      m_prevTxTime = Simulator::Now ();
      // bytesInFlight isn't updated yet. Its trace is called after Tx
      // so add an additional m_segmentSize to bytesInFlight
      uint32_t soonBytesInFlight = m_bytesInFlight + m_segmentSize;
      bool canPacketBeSent = ((m_curCwnd - soonBytesInFlight) >= m_segmentSize);
      if (!canPacketBeSent || (m_curCwnd == 0))
        {
          m_isFullCwndSent = true;
        }
      else
        {
          m_isFullCwndSent = false;
        }
    }
}

void
TcpPacingTest::QueueDrop (SocketWho who)
{
  NS_FATAL_ERROR ("Drop on the queue; cannot validate congestion avoidance");
}

void
TcpPacingTest::PhyDrop (SocketWho who)
{
  NS_FATAL_ERROR ("Drop on the phy: cannot validate congestion avoidance");
}

void
TcpPacingTest::NormalClose (SocketWho who)
{
  if (who == SENDER)
    {
      m_event.Cancel ();
    }
}

/**
 * \ingroup internet-test
 * \ingroup tests
 *
 * \brief TestSuite for the behavior of RFC congestion avoidance
 */
class TcpPacingTestSuite : public TestSuite
{
public:
  TcpPacingTestSuite () : TestSuite ("tcp-pacing-test", UNIT)
  {
    std::list<TypeId> types;
    types.insert (types.begin (), TcpNewReno::GetTypeId ());
    types.insert (types.begin (), TcpPrague::GetTypeId ());

    uint16_t pacingSsRatio, pacingCaRatio;
    uint32_t segmentSize, packetSize, numPackets;
    bool shouldPaceInitialWindow = false;

    for (std::list<TypeId>::iterator it = types.begin (); it != types.end (); ++it)
      {
        if ((*it) == TcpNewReno::GetTypeId ())
          {
            pacingSsRatio = 200;
            pacingCaRatio = 120;
          }
        else if ((*it) == TcpPrague::GetTypeId ())
        {
          pacingSsRatio = 200;
          pacingCaRatio = 100;
        }
        else
          {
            NS_FATAL_ERROR ("Unknown CongControl specified");
          }

        for (uint32_t i = 10; i <= 50; i += 10)
          {
            segmentSize = packetSize = 500;
            numPackets = i;
            // Set an arbitrary value for shouldPaceInitialWindow
            shouldPaceInitialWindow = (i / 10) % 2;
            AddTestCase (new TcpPacingTest (segmentSize, packetSize, numPackets, pacingSsRatio, pacingCaRatio, shouldPaceInitialWindow, (*it),
                                            "pacing MSS=500, pkt_size=500," + (*it).GetName ()),
                         TestCase::QUICK);
            packetSize = 1000;
            AddTestCase (new TcpPacingTest (segmentSize, packetSize, numPackets, pacingSsRatio, pacingCaRatio, shouldPaceInitialWindow, (*it),
                                            "pacing MSS=500, pkt_size=1000," + (*it).GetName ()),
                         TestCase::QUICK);
          }
      }
  }
};

static TcpPacingTestSuite g_tcpPacingTest; //!< Static variable for test initialization
