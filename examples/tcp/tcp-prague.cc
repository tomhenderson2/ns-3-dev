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

//
// Network topology
//
//          1000Mb/s, 0.01ms    100Mb/s, 10ms     1000Mb/s, 0.01ms
//       n0-----------------n1-----------------n2-----------------n3
//
//

#include <iostream>
#include <fstream>
#include <string>

#include "ns3/core-module.h"
#include "ns3/applications-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/point-to-point-dumbbell.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/flow-monitor-helper.h"
#include "ns3/traffic-control-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("TcpPragueExample");

void
RttTracer (std::ofstream *stream, Time oldVal, Time newVal)
{
  std::cerr << oldVal.GetSeconds () << std::endl;
  *stream << Simulator::Now ().GetSeconds () << "," << newVal.GetSeconds () << std::endl;
}

void
ScheduleRttTracer (std::ofstream* stream)
{
  std::cerr << "Schedule rtt" << std::endl;
  Config::ConnectWithoutContext ("/NodeList/3/$ns3::TcpL4Protocol/SocketList/0/RTT", MakeBoundCallback (&RttTracer, stream));
}

uint32_t g_bytesReceived = 0;

void
TraceRx (Ptr< const Packet > p)
{
  g_bytesReceived += p->GetSize ();
}

void
PacketsInQueueTracer (std::ofstream* ofStream, uint32_t oldValue, uint32_t newValue)
{
  *ofStream << Simulator::Now ().GetSeconds () << "," << newValue << std::endl;
}

void
CalculateThroughput (std::ofstream *stream, Time interval)
{
  *stream << Simulator::Now ().GetSeconds () << "," << g_bytesReceived * 8 / interval.GetSeconds () / 1000000 << std::endl;
  g_bytesReceived = 0;
  Simulator::Schedule (interval, &CalculateThroughput, stream, interval);
}

int main (int argc, char *argv[])
{
  uint32_t nLeafs = 1;
  uint16_t serverPort = 6000;

  Config::SetDefault ("ns3::TcpL4Protocol::SocketType", StringValue ("ns3::TcpPrague"));
  Config::SetDefault ("ns3::TcpPrague::EnablePacedChirping", BooleanValue (true));
  Config::SetDefault ("ns3::TcpSocket::SndBufSize",UintegerValue (10000000));
  Config::SetDefault ("ns3::TcpSocket::RcvBufSize",UintegerValue (10000000));
  Config::SetDefault ("ns3::TcpSocket::SegmentSize", UintegerValue (1446));

  Config::SetDefault ("ns3::DropTailQueue<Packet>::MaxSize", QueueSizeValue (QueueSize (QueueSizeUnit::PACKETS, 1)));
  Config::SetDefault ("ns3::RedQueueDisc::MinTh", DoubleValue (10));
  Config::SetDefault ("ns3::RedQueueDisc::MaxTh", DoubleValue (10));
  Config::SetDefault ("ns3::RedQueueDisc::UseEcn", BooleanValue (true));
  Config::SetDefault ("ns3::RedQueueDisc::QW", DoubleValue (1));
  Config::SetDefault ("ns3::RedQueueDisc::UseHardDrop", BooleanValue (false));
  Config::SetDefault ("ns3::RedQueueDisc::LInterm", DoubleValue (1));
  Config::SetDefault ("ns3::RedQueueDisc::Wait", BooleanValue (false));
  Config::SetDefault ("ns3::RedQueueDisc::Gentle", BooleanValue (false));
  Config::SetDefault ("ns3::RedQueueDisc::MaxSize",QueueSizeValue (QueueSize (QueueSizeUnit::PACKETS, 1000)));


  PointToPointHelper p2pBottleneck, p2pLeafs;
  p2pLeafs.SetDeviceAttribute ("DataRate", DataRateValue (DataRate ("1000Mbps")));
  p2pLeafs.SetChannelAttribute ("Delay", TimeValue (Time ("0.01ms")));
  p2pBottleneck.SetDeviceAttribute ("DataRate", DataRateValue (DataRate ("100Mbps")));
  p2pBottleneck.SetChannelAttribute ("Delay", TimeValue (Time ("10ms")));

  PointToPointDumbbellHelper dumbbellHelper (nLeafs, p2pLeafs, nLeafs, p2pLeafs, p2pBottleneck);

  InternetStackHelper internet;
  dumbbellHelper.InstallStack (internet);

  TrafficControlHelper tchBottleneck;
  QueueDiscContainer queueDiscs;
  tchBottleneck.SetRootQueueDisc ("ns3::RedQueueDisc");
  tchBottleneck.Install (dumbbellHelper.GetLeft ()->GetDevice (0));
  queueDiscs = tchBottleneck.Install (dumbbellHelper.GetRight ()->GetDevice (0));

  std::ofstream packetsinqueue_stream;
  packetsinqueue_stream.open ("packets_in_queue.csv", std::ofstream::out);
  packetsinqueue_stream << "timestamp,packets" << std::endl;
  dumbbellHelper.GetLeft ()->GetDevice (0)->TraceConnectWithoutContext ("MacRx", MakeCallback (&TraceRx));
  queueDiscs.Get (0)->TraceConnectWithoutContext ("PacketsInQueue", MakeBoundCallback (&PacketsInQueueTracer, &packetsinqueue_stream));

  Ipv4AddressHelper ipv4LeftLeaf, ipv4RightLeaf, ipv4Router;
  ipv4LeftLeaf.SetBase ("10.1.1.0", "255.255.255.0");
  ipv4RightLeaf.SetBase ("10.1.2.0", "255.255.255.0");
  ipv4Router.SetBase ("10.1.3.0", "255.255.255.0");

  dumbbellHelper.AssignIpv4Addresses (ipv4LeftLeaf, ipv4RightLeaf, ipv4Router);
  Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

  PacketSinkHelper sink ("ns3::TcpSocketFactory", InetSocketAddress (Ipv4Address::GetAny (), serverPort));
  ApplicationContainer apps;
  for (uint32_t i = 0; i < nLeafs; i++)
    {
      apps.Add (sink.Install (dumbbellHelper.GetLeft (i)));
    }
  apps.Start (Seconds (0.0));
  apps.Stop (Seconds (10.0));

  for (uint32_t i = 0; i < nLeafs; i++)
    {

      AddressValue remoteAddress (InetSocketAddress (dumbbellHelper.GetLeftIpv4Address (i), serverPort));
      BulkSendHelper tcpServer ("ns3::TcpSocketFactory", Address ());
      tcpServer.SetAttribute ("MaxBytes", UintegerValue (100000000));
      tcpServer.SetAttribute ("Remote", remoteAddress);

      ApplicationContainer sourceApp = tcpServer.Install (dumbbellHelper.GetRight (i));
      sourceApp.Start (Time ("5s") * i);
      sourceApp.Stop (Time ("10s") * i);
    }


  std::ofstream rttStream;
  rttStream.open ("rtt.csv", std::ofstream::out);
  rttStream << "timestamp,rtt" << std::endl;
  std::ofstream throughputStream;
  throughputStream.open ("throughput.csv", std::ofstream::out);
  throughputStream << "timestamp,throughput" << std::endl;

  // Trace changes to the RTT
  Simulator::Schedule (Seconds (0) + MilliSeconds (100), &ScheduleRttTracer, &rttStream);
  Simulator::Schedule (Time ("80ms"), &CalculateThroughput, &throughputStream, Time ("80ms"));

  // Flow monitor
  FlowMonitorHelper flowHelper;
  flowHelper.InstallAll ();
  Simulator::Stop (Seconds (10));
  Simulator::Run ();
  Simulator::Destroy ();

  flowHelper.SerializeToXmlFile ("tcp-prague.flowmonitor", true, true);

  QueueDisc::Stats st = queueDiscs.Get (0)->GetStats ();

  std::cout << "*** Stats from the bottleneck queue disc ***" << std::endl;
  std::cout << st << std::endl;
  std::cout << "Destroying the simulation" << std::endl;
}
