/* -*-  Mode: C++; c-file-style: "gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2011-2018 Centre Tecnologic de Telecomunicacions de Catalunya (CTTC)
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
 * Authors: Jaume Nin <jaume.nin@cttc.cat>
 *          Manuel Requena <manuel.requena@cttc.es>
 */

#include "ns3/core-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/internet-module.h"
#include "ns3/applications-module.h"
#include "ns3/mobility-module.h"
#include "ns3/config-store-module.h"
#include "ns3/lte-module.h"
//#include "ns3/gtk-config-store.h"

using namespace ns3;

/**
 * Sample simulation script for LTE+EPC. It instantiates several eNodeBs,
 * attaches one UE per eNodeB starts a flow for each UE to and from a remote host.
 * It also starts another flow between each UE pair.
 */

NS_LOG_COMPONENT_DEFINE ("LenaSimpleEpc");

int
main (int argc, char *argv[])
{
  LogComponentEnable ("LenaSimpleEpc", LOG_LEVEL_ALL);

  uint16_t numNodePairs = 2;
  Time simTime = MilliSeconds (1100);
  double interEnbDistance = 600.0;
  double ueDistance = 10.0;
  Time interPacketInterval = MilliSeconds (100);
  bool useCa = false;
  bool disableDl = false;
  bool disableUl = false;
  bool disablePl = false;
  bool printPosition = false;

  // Command line arguments
  CommandLine cmd;
  cmd.AddValue ("numNodePairs", "Number of eNodeBs + UE pairs", numNodePairs);
  cmd.AddValue ("simTime", "Total duration of the simulation", simTime);
  cmd.AddValue ("interEnbDistance", "Distance between eNBs [m]", interEnbDistance);
  cmd.AddValue ("ueDistance", "Distance between a UE and a eNB [m]", ueDistance);
  cmd.AddValue ("interPacketInterval", "Inter packet interval", interPacketInterval);
  cmd.AddValue ("useCa", "Whether to use carrier aggregation.", useCa);
  cmd.AddValue ("disableDl", "Disable downlink data flows", disableDl);
  cmd.AddValue ("disableUl", "Disable uplink data flows", disableUl);
  cmd.AddValue ("disablePl", "Disable data flows between peer UEs", disablePl);
  cmd.AddValue ("printPosition", "Flag to print the positions of the eNB and UE nodes", printPosition);
  cmd.Parse (argc, argv);

  ConfigStore inputConfig;
  inputConfig.ConfigureDefaults ();

  // parse again so you can override default values from the command line
  cmd.Parse(argc, argv);

  if (useCa)
   {
     Config::SetDefault ("ns3::LteHelper::UseCa", BooleanValue (useCa));
     Config::SetDefault ("ns3::LteHelper::NumberOfComponentCarriers", UintegerValue (2));
     Config::SetDefault ("ns3::LteHelper::EnbComponentCarrierManager", StringValue ("ns3::RrComponentCarrierManager"));
   }

  //Trace files prefix
  std::string traceFilePrefix = "lena-simple-epc";

  //Add trace file prefix to the LTE stats file name
  Config::SetDefault ("ns3::RadioBearerStatsCalculator::DlRlcOutputFilename", StringValue (traceFilePrefix + ".DlRlcStats.txt"));
  Config::SetDefault ("ns3::RadioBearerStatsCalculator::UlRlcOutputFilename", StringValue (traceFilePrefix + ".UlRlcStats.txt"));
  Config::SetDefault ("ns3::RadioBearerStatsCalculator::DlPdcpOutputFilename", StringValue (traceFilePrefix + ".DlPdcpStats.txt"));
  Config::SetDefault ("ns3::RadioBearerStatsCalculator::UlPdcpOutputFilename", StringValue (traceFilePrefix + ".UlPdcpStats.txt"));
  Config::SetDefault ("ns3::MacStatsCalculator::DlOutputFilename", StringValue (traceFilePrefix + ".DlMacStats.txt"));
  Config::SetDefault ("ns3::MacStatsCalculator::UlOutputFilename", StringValue (traceFilePrefix + ".UlMacStats.txt"));
  Config::SetDefault ("ns3::PhyTxStatsCalculator::DlTxOutputFilename", StringValue (traceFilePrefix + ".DlTxPhyStats.txt"));
  Config::SetDefault ("ns3::PhyTxStatsCalculator::UlTxOutputFilename", StringValue (traceFilePrefix + ".UlTxPhyStats.txt"));
  Config::SetDefault ("ns3::PhyRxStatsCalculator::DlRxOutputFilename", StringValue (traceFilePrefix + ".DlRxPhyStats.txt"));
  Config::SetDefault ("ns3::PhyRxStatsCalculator::UlRxOutputFilename", StringValue (traceFilePrefix + ".UlRxPhyStats.txt"));
  Config::SetDefault ("ns3::PhyStatsCalculator::DlRsrpSinrFilename", StringValue (traceFilePrefix + ".DlRsrpSinrStats.txt"));
  Config::SetDefault ("ns3::PhyStatsCalculator::UlSinrFilename", StringValue (traceFilePrefix + ".UlSinrStats.txt"));
  Config::SetDefault ("ns3::PhyStatsCalculator::UlInterferenceFilename", StringValue (traceFilePrefix + ".UlInterferenceStats.txt"));

  NS_LOG_INFO ("1. Create an LteHelper object");
  Ptr<LteHelper> lteHelper = CreateObject<LteHelper> ();

  NS_LOG_INFO ("2. Create a PointToPointEpcHelper object");
  Ptr<PointToPointEpcHelper> epcHelper = CreateObject<PointToPointEpcHelper> ();

  NS_LOG_INFO ("3. Tell the LTE helper that the EPC will be used");
  lteHelper->SetEpcHelper (epcHelper);

  NS_LOG_INFO ("4. Connect PGW to a remote host");
  Ptr<Node> pgw = epcHelper->GetPgwNode ();

   // Create a single RemoteHost
  NodeContainer remoteHostContainer;
  remoteHostContainer.Create (1);
  Ptr<Node> remoteHost = remoteHostContainer.Get (0);
  InternetStackHelper internet;
  internet.Install (remoteHostContainer);

  // Create the Internet
  PointToPointHelper p2ph;
  p2ph.SetDeviceAttribute ("DataRate", DataRateValue (DataRate ("100Gb/s")));
  p2ph.SetDeviceAttribute ("Mtu", UintegerValue (1500));
  p2ph.SetChannelAttribute ("Delay", TimeValue (MilliSeconds (10)));
  NetDeviceContainer internetDevices = p2ph.Install (pgw, remoteHost);
  Ipv4AddressHelper ipv4h;
  ipv4h.SetBase ("1.0.0.0", "255.0.0.0");
  Ipv4InterfaceContainer internetIpIfaces = ipv4h.Assign (internetDevices);
  // interface 0 is localhost, 1 is the p2p device
  Ipv4Address remoteHostAddr = internetIpIfaces.GetAddress (1);

  Ipv4StaticRoutingHelper ipv4RoutingHelper;
  Ptr<Ipv4StaticRouting> remoteHostStaticRouting = ipv4RoutingHelper.GetStaticRouting (remoteHost->GetObject<Ipv4> ());
  remoteHostStaticRouting->AddNetworkRouteTo (Ipv4Address ("7.0.0.0"), Ipv4Mask ("255.0.0.0"), 1);

  NS_LOG_INFO ("5. Create Nodes: eNodeB and UE");
  NodeContainer ueNodes;
  NodeContainer enbNodes;
  enbNodes.Create (numNodePairs);
  ueNodes.Create (numNodePairs);

  NS_LOG_INFO ("6. Install Mobility Model");
  MobilityHelper mobility;
  mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
  Ptr<ListPositionAllocator> positionAllocEnb = CreateObject<ListPositionAllocator> ();
  for (uint16_t i = 0; i < numNodePairs; i++)
    {
      positionAllocEnb->Add (Vector (interEnbDistance * i, 0, 30));
    }
  mobility.SetPositionAllocator(positionAllocEnb);
  mobility.Install(enbNodes);

  Ptr<ListPositionAllocator> positionAllocUe = CreateObject<ListPositionAllocator> ();
  for (uint16_t i = 0; i < numNodePairs; i++)
    {
      double xCoordinateEnb = enbNodes.Get (i)->GetObject<MobilityModel> ()->GetPosition ().x;
      positionAllocUe->Add (Vector (xCoordinateEnb + ueDistance, 0, 1.5));
    }
  mobility.SetPositionAllocator(positionAllocUe);
  mobility.Install(ueNodes);

  NS_LOG_INFO ("7. Create Devices and install them in the Nodes (eNB and UE)");
  NetDeviceContainer enbLteDevs = lteHelper->InstallEnbDevice (enbNodes);
  NetDeviceContainer ueLteDevs = lteHelper->InstallUeDevice (ueNodes);

  NS_LOG_INFO ("8. Install the IP stack on the UEs");
  internet.Install (ueNodes);

  NS_LOG_INFO ("9. Assign IP address to UEs and set the default gateway for the UEs");
  Ipv4InterfaceContainer ueIpIface;
  ueIpIface = epcHelper->AssignUeIpv4Address (NetDeviceContainer (ueLteDevs));
  for (uint32_t u = 0; u < ueNodes.GetN (); ++u)
    {
      Ptr<Node> ueNode = ueNodes.Get (u);
      Ptr<Ipv4StaticRouting> ueStaticRouting = ipv4RoutingHelper.GetStaticRouting (ueNode->GetObject<Ipv4> ());
      ueStaticRouting->SetDefaultRoute (epcHelper->GetUeDefaultGatewayAddress (), 1);
    }

  NS_LOG_INFO ("10. Attach one UE per eNodeB");
  for (uint16_t i = 0; i < numNodePairs; i++)
    {
      lteHelper->Attach (ueLteDevs.Get(i), enbLteDevs.Get(i));
      // side effect: the default EPS bearer will be activated
    }


  NS_LOG_INFO ("11. Install and start applications on UEs and remote host");
  uint16_t dlPort = 1100;
  uint16_t ulPort = 2000;
  uint16_t otherPort = 3000;
  ApplicationContainer clientApps;
  ApplicationContainer serverApps;
  for (uint32_t u = 0; u < ueNodes.GetN (); ++u)
    {
      if (!disableDl)
        {
          PacketSinkHelper dlPacketSinkHelper ("ns3::UdpSocketFactory", InetSocketAddress (Ipv4Address::GetAny (), dlPort));
          serverApps.Add (dlPacketSinkHelper.Install (ueNodes.Get (u)));

          UdpClientHelper dlClient (ueIpIface.GetAddress (u), dlPort);
          dlClient.SetAttribute ("PacketSize", UintegerValue (1024));
          dlClient.SetAttribute ("Interval", TimeValue (interPacketInterval));
          dlClient.SetAttribute ("MaxPackets", UintegerValue (1000000));
          clientApps.Add (dlClient.Install (remoteHost));
        }

      if (!disableUl)
        {
          ++ulPort;
          PacketSinkHelper ulPacketSinkHelper ("ns3::UdpSocketFactory", InetSocketAddress (Ipv4Address::GetAny (), ulPort));
          serverApps.Add (ulPacketSinkHelper.Install (remoteHost));

          UdpClientHelper ulClient (remoteHostAddr, ulPort);
          ulClient.SetAttribute ("PacketSize", UintegerValue (1024));
          ulClient.SetAttribute ("Interval", TimeValue (interPacketInterval));
          ulClient.SetAttribute ("MaxPackets", UintegerValue (1000000));
          clientApps.Add (ulClient.Install (ueNodes.Get(u)));
        }

      if (!disablePl && numNodePairs > 1)
        {
          ++otherPort;
          PacketSinkHelper packetSinkHelper ("ns3::UdpSocketFactory", InetSocketAddress (Ipv4Address::GetAny (), otherPort));
          serverApps.Add (packetSinkHelper.Install (ueNodes.Get (u)));

          UdpClientHelper client (ueIpIface.GetAddress (u), otherPort);
          client.SetAttribute ("PacketSize", UintegerValue (1024));
          client.SetAttribute ("Interval", TimeValue (interPacketInterval));
          client.SetAttribute ("MaxPackets", UintegerValue (1000000));
          clientApps.Add (client.Install (ueNodes.Get ((u + 1) % numNodePairs)));
        }
    }

  serverApps.Start (MilliSeconds (500));
  clientApps.Start (MilliSeconds (500));

  if (printPosition)
    {
      for (uint32_t i = 0; i < enbNodes.GetN (); i++)
        {
          double xCoordinate = enbNodes.Get (i)->GetObject<MobilityModel> ()->GetPosition ().x;
          double yCoordinate = enbNodes.Get (i)->GetObject<MobilityModel> ()->GetPosition ().y;
          double zCoordinate = enbNodes.Get (i)->GetObject<MobilityModel> ()->GetPosition ().z;
          NS_LOG_INFO ("eNB with node id = [" << enbNodes.Get (i)->GetId () << "]" << " at " << xCoordinate << "," << yCoordinate << "," << zCoordinate);
        }

      for (uint32_t i = 0; i < ueNodes.GetN (); i++)
        {
          double xCoordinate = ueNodes.Get (i)->GetObject<MobilityModel> ()->GetPosition ().x;
          double yCoordinate = ueNodes.Get (i)->GetObject<MobilityModel> ()->GetPosition ().y;
          double zCoordinate = ueNodes.Get (i)->GetObject<MobilityModel> ()->GetPosition ().z;
          NS_LOG_INFO ("UE with node id = [" << ueNodes.Get (i)->GetId () << "]" << " at " << xCoordinate << "," << yCoordinate << "," << zCoordinate);
        }
    }

  lteHelper->EnableTraces ();
  // Uncomment to enable PCAP tracing
  //p2ph.EnablePcapAll("lena-simple-epc");

  Simulator::Stop (simTime);
  Simulator::Run ();

  /*GtkConfigStore config;
  config.ConfigureAttributes();*/

  Simulator::Destroy ();
  return 0;
}
