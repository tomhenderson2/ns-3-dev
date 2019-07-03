/* -*-  Mode: C++; c-file-style: "gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2009 MIRKO BANCHI
 * Copyright (c) 2015 University of Washington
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
 */

// Benchmark error model execution time.
//
// Send 400,000 packets through a simple link, configured for different
// error and channel models
//
// ./waf --run 'wifi-error-model-bench --mode=<mode>' where mode is one of
// 
// 0) 'p2p'
// 1) 'yans'
// 2) 'table'
// 3) 'eesm-siso'
// 4) 'eesm-mimo'
// 5) 'rbir-siso'
// 6) 'rbir-mimo'
//
// 'p2p' (point-to-point) is included for comparison
//
// Build as optimized, static (./waf configure -d optimized --enable-static),
// and run as
//
//       time ./waf --run 'wifi-error-model-bench --mode=<mode>
//
// Network topology:
//
//  Wi-Fi 192.168.1.0
//
//   STA                  AP
//    * <-- distance -->  *
//    |                   |
//    n1                  n2
//
// Users may vary the following command-line arguments in addition to the
// attributes, global values, and default values typically available:
//
//    --distance:        meters separation between nodes [50]
//


#include <sstream>
#include <iomanip>

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/spectrum-module.h"
#include "ns3/internet-module.h"
#include <vector>
#include <fstream>
#include <cmath>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("WifiErrorModelBench");

Ptr<UdpServer> server;

void
PrintProgress (void)
{
  std::cout << "Progress to " << Simulator::Now ().As (Time::S) << " received " << server->GetReceived () << std::endl;
  Simulator::Schedule (Seconds (50), &PrintProgress);
}

int main (int argc, char *argv[])
{
  double distance = 10;
  // Assume 5 Mb/s user data rate, supported by MCS 0
  // Assume 625 pps (per-packet interval is 1.6ms)
  // 400000/625 = 640 seconds
  Time stopTime = Seconds (651);
  std::string mode = "yans";
  std::string errorModelType;

  CommandLine cmd;
  cmd.AddValue ("distance", "distance (m)", distance);
  cmd.AddValue ("mode", "mode (p2p, yans, table, eesm-siso, eesm-mimo, rbir-siso, rbir-mimo)", mode);
  cmd.Parse (argc,argv);

  uint32_t payloadSize = 972;
  NodeContainer nodes;
  NetDeviceContainer devices;
  nodes.Create (2);

  if (mode == "p2p")
    {
      PointToPointHelper p2p;
      p2p.SetDeviceAttribute ("DataRate", StringValue ("6Mbps"));
      devices = p2p.Install (nodes);
    }
  else
    {
      if (mode == "yans")
        {
          errorModelType = "ns3::YansErrorRateModel";
        }
      else if (mode == "table")
        {
          errorModelType = "ns3::MatlabOfdmErrorRateModel";
        }
      else if (mode == "eesm-siso")
        {
          errorModelType = "ns3::MatlabOfdmErrorRateModel";
          Config::SetDefault ("ns3::SpectrumWifiPhy::FastFadingChannelType", StringValue ("tgn-D"));
        }
      else if (mode == "eesm-mimo")
        {
          errorModelType = "ns3::MatlabOfdmErrorRateModel";
          Config::SetDefault ("ns3::SpectrumWifiPhy::FastFadingChannelType", StringValue ("tgn-D"));
        }
      else
        {
          NS_FATAL_ERROR ("Mode " << mode << " unsupported ");
        }
      SpectrumWifiPhyHelper spectrumPhy;
      Ptr<MultiModelSpectrumChannel> spectrumChannel = CreateObject<MultiModelSpectrumChannel> ();  
      Ptr<FriisPropagationLossModel> lossModel = CreateObject<FriisPropagationLossModel> ();
      lossModel->SetFrequency (5.180e9);
      spectrumChannel->AddPropagationLossModel (lossModel);
      Ptr<ConstantSpeedPropagationDelayModel> delayModel
        = CreateObject<ConstantSpeedPropagationDelayModel> ();
      spectrumChannel->SetPropagationDelayModel (delayModel);
    
      spectrumPhy.SetChannel (spectrumChannel);
      spectrumPhy.SetErrorRateModel (errorModelType);
      spectrumPhy.Set ("Frequency", UintegerValue (5180));
      spectrumPhy.Set ("TxPowerStart", DoubleValue (1)); // dBm  (1.26 mW)
      spectrumPhy.Set ("TxPowerEnd", DoubleValue (1));     
      spectrumPhy.Set ("ChannelWidth", UintegerValue (20));
    
      WifiHelper wifi;
      wifi.SetStandard (WIFI_PHY_STANDARD_80211n_5GHZ);
      WifiMacHelper mac;
      Ssid ssid = Ssid ("ns380211n");
      std::string modeString = "HtMcs0";
      StringValue DataRate;
      DataRate = StringValue (modeString);
      wifi.SetRemoteStationManager ("ns3::ConstantRateWifiManager","DataMode", DataRate,
                                    "ControlMode", DataRate);
    
      mac.SetType ("ns3::AdhocWifiMac",
                   "Ssid", SsidValue (ssid));
      devices = wifi.Install (spectrumPhy, mac, nodes);
    
      // mobility.
      MobilityHelper mobility;
      Ptr<ListPositionAllocator> positionAlloc = CreateObject<ListPositionAllocator> ();
    
      positionAlloc->Add (Vector (0.0, 0.0, 0.0));
      positionAlloc->Add (Vector (distance, 0.0, 0.0));
      mobility.SetPositionAllocator (positionAlloc);
    
      mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
    
      mobility.Install (nodes);
  }

  /* Internet stack*/
  InternetStackHelper stack;
  stack.Install (nodes);

  Ipv4AddressHelper address;

  address.SetBase ("192.168.1.0", "255.255.255.0");
  Ipv4InterfaceContainer ipInterfaces;

  ipInterfaces = address.Assign (devices);

  /* Setting applications */
  ApplicationContainer serverApp, sinkApp;
  UdpServerHelper myServer (9);
  serverApp = myServer.Install (nodes.Get (0));
  serverApp.Start (Seconds (0.0));

  UdpClientHelper myClient (ipInterfaces.GetAddress (0), 9);
  myClient.SetAttribute ("MaxPackets", UintegerValue (400000));
  myClient.SetAttribute ("Interval", TimeValue (MicroSeconds (1600)));
  myClient.SetAttribute ("PacketSize", UintegerValue (payloadSize));

  ApplicationContainer clientApp = myClient.Install (nodes.Get (1));
  clientApp.Start (Seconds (1.0));

  server = serverApp.Get (0)->GetObject<UdpServer> ();

  Simulator::Schedule (Seconds (50), &PrintProgress);
  Simulator::Stop (stopTime);
  Simulator::Run ();

  return 0;
} 

