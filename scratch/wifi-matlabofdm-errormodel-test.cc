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
 * Authors: Mirko Banchi <mk.banchi@gmail.com>
 *          Sebastien Deronne <sebastien.deronne@gmail.com>
 *          Tom Henderson <tomhend@u.washington.edu>
 *
 * Adapted from ht-wifi-network.cc example
 */

#include <iomanip>
#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/applications-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/spectrum-module.h"
#include "ns3/internet-module.h"

// This is a simple example of an IEEE 802.11n Wi-Fi network.
//
// The main use case is to enable and test SpectrumWifiPhy vs YansWifiPhy
// for packet error ratio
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
//    --simulationTime:  Simulation time in seconds [10]
//    --udp:             UDP if set to 1, TCP otherwise [true]
//    --distance:        meters separation between nodes [50]
//    --index:           restrict index to single value between 0 and 31 [256]
//    --wifiType:        select ns3::SpectrumWifiPhy or ns3::YansWifiPhy [ns3::SpectrumWifiPhy]
//    --errorModelType:  select ns3::NistErrorRateModel or ns3::YansErrorRateModel [ns3::NistErrorRateModel]
//    --enablePcap:      enable pcap output [false]
//
// By default, the program will step through 32 index values, corresponding
// to the following MCS, channel width, and guard interval combinations:
//   index 0-7:    MCS 0-7, long guard interval, 20 MHz channel
//   index 8-15:   MCS 0-7, short guard interval, 20 MHz channel
//   index 16-23:  MCS 0-7, long guard interval, 40 MHz channel
//   index 24-31:  MCS 0-7, short guard interval, 40 MHz channel
// and send UDP for 10 seconds using each MCS, using the SpectrumWifiPhy and the
// NistErrorRateModel, at a distance of 50 meters.  The program outputs
// results such as:
//
// wifiType: ns3::SpectrumWifiPhy distance: 50m; time: 10; TxPower: 1 dBm (1.3 mW)
// index   MCS  Rate (Mb/s) Tput (Mb/s) Received Signal (dBm) Noise (dBm) SNR (dB)
//     0     0      6.50        5.77    7414      -79.71      -93.97       14.25
//     1     1     13.00       11.58   14892      -79.71      -93.97       14.25
//     2     2     19.50       17.39   22358      -79.71      -93.97       14.25
//     3     3     26.00       22.96   29521      -79.71      -93.97       14.25
//   ...
//

using namespace ns3;

// Global variables for use in callbacks.
double g_signalDbm;
double g_noiseDbm;
uint32_t g_samples_RX;
uint32_t g_samples_TX;
uint16_t g_payloadsize;

void MonitorSniffRx (Ptr<const Packet> packet,
                     uint16_t channelFreqMhz,
                     WifiTxVector txVector,
                     MpduInfo aMpdu,
                     SignalNoiseDbm signalNoise)

{
  if (packet->GetSize () >= g_payloadsize) 
    { g_samples_RX++;
      g_signalDbm = signalNoise.signal;
      g_noiseDbm = signalNoise.noise;
    }
}

void MonitorSniffTx (Ptr<const Packet> packet,
                     uint16_t channelFreqMhz,
                     WifiTxVector txVector,
                     MpduInfo aMpdu)

{
   if (packet->GetSize () >= g_payloadsize)
   {g_samples_TX++;}
}
void WifiPhyErrorModelTestCaseRun (std::string modetype, int mcsvalue, double distance)
{

  double simulationTime = 20;
  std::string wifiType = "ns3::SpectrumWifiPhy";
  std::string errorModelType = "ns3::MatlabOfdmErrorRateModel";
  bool enablePcap = false;
  uint16_t nStreams = 1;
  
  NodeContainer wifiStaNode;
  wifiStaNode.Create (1);
  NodeContainer wifiApNode;
  wifiApNode.Create (1);

  SpectrumWifiPhyHelper spectrumPhy = SpectrumWifiPhyHelper::Default ();

  Ptr<MultiModelSpectrumChannel> spectrumChannel
      = CreateObject<MultiModelSpectrumChannel> ();
  Ptr<FriisPropagationLossModel> lossModel
      = CreateObject<FriisPropagationLossModel> ();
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

  // Set MIMO capabilities
  spectrumPhy.Set ("Antennas", UintegerValue (nStreams));
  spectrumPhy.Set ("MaxSupportedTxSpatialStreams", UintegerValue (nStreams));
  spectrumPhy.Set ("MaxSupportedRxSpatialStreams", UintegerValue (nStreams));
  spectrumPhy.Set ("ChannelWidth", UintegerValue (20));
      
  StringValue DataRate;
  std::stringstream ss;
  WifiHelper wifi;
  Ssid ssid;
  if (modetype == "802.11n")
     {
        wifi.SetStandard (WIFI_PHY_STANDARD_80211n_5GHZ);
        ssid = Ssid ("ns380211n");
        ss <<"HtMcs" << mcsvalue;
        DataRate = StringValue(ss.str());       
     }
  else if(modetype == "802.11ac")        
     {
        wifi.SetStandard (WIFI_PHY_STANDARD_80211ac);
        ssid = Ssid ("ns380211ac");
        ss <<"VhtMcs" << mcsvalue;
        DataRate = StringValue(ss.str());
     }

  WifiMacHelper mac;
  wifi.SetRemoteStationManager ("ns3::ConstantRateWifiManager","DataMode", DataRate,
                                    "ControlMode", DataRate);
  NetDeviceContainer staDevice;
  NetDeviceContainer apDevice;

  mac.SetType ("ns3::StaWifiMac",
                       "Ssid", SsidValue (ssid));
  staDevice = wifi.Install (spectrumPhy, mac, wifiStaNode);
  mac.SetType ("ns3::ApWifiMac",
                       "Ssid", SsidValue (ssid));
  apDevice = wifi.Install (spectrumPhy, mac, wifiApNode);
      
  // mobility.
  MobilityHelper mobility;
  Ptr<ListPositionAllocator> positionAlloc = CreateObject<ListPositionAllocator> ();
  positionAlloc->Add (Vector (0.0, 0.0, 0.0));
  positionAlloc->Add (Vector (distance, 0.0, 0.0));
  mobility.SetPositionAllocator (positionAlloc);

  mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");

  mobility.Install (wifiApNode);
  mobility.Install (wifiStaNode);

  /* Internet stack*/
  InternetStackHelper stack;
  stack.Install (wifiApNode);
  stack.Install (wifiStaNode);

  Ipv4AddressHelper address;
  address.SetBase ("192.168.1.0", "255.255.255.0");
  Ipv4InterfaceContainer staNodeInterface;
  Ipv4InterfaceContainer apNodeInterface;
  staNodeInterface = address.Assign (staDevice);
  apNodeInterface = address.Assign (apDevice);

  /* Setting applications */
  ApplicationContainer serverApp;
      
  //UDP flow
  uint16_t port = 9;
  UdpServerHelper server (port);
  serverApp = server.Install (wifiStaNode.Get (0));
  serverApp.Start (Seconds (0.0));
  serverApp.Stop (Seconds (simulationTime + 1));

  UdpClientHelper client (staNodeInterface.GetAddress (0), port);
  client.SetAttribute ("MaxPackets", UintegerValue (4294967295u));
  client.SetAttribute ("Interval", TimeValue (Time ("0.00001"))); //packets/s
  client.SetAttribute ("PacketSize", UintegerValue (g_payloadsize));
  ApplicationContainer clientApp = client.Install (wifiApNode.Get (0));
  clientApp.Start (Seconds (1.0));
  clientApp.Stop (Seconds (simulationTime + 1));

  Config::ConnectWithoutContext ("/NodeList/1/DeviceList/*/Phy/MonitorSnifferTx", MakeCallback (&MonitorSniffTx)); 
  Config::ConnectWithoutContext ("/NodeList/0/DeviceList/*/Phy/MonitorSnifferRx", MakeCallback (&MonitorSniffRx));
 
  if (enablePcap)
    {
      std::stringstream ss;
      ss << "wifi-matlabofdm-errormodel-test" << modetype << "-" << mcsvalue;
      spectrumPhy.EnablePcap (ss.str (), apDevice);
    }

  g_signalDbm = 0;
  g_noiseDbm = 0;
  g_samples_RX = 0; 
  g_samples_TX = 0;
  Simulator::Stop (Seconds (simulationTime + 1));
  Simulator::Run ();
  Simulator::Destroy ();
  
  double snr = g_signalDbm - g_noiseDbm;

  Ptr <MatlabOfdmErrorRateModel> matlabofdm = CreateObject<MatlabOfdmErrorRateModel> ();
  matlabofdm->DoInitialize();
  WifiTxVector txVector;
  txVector.SetMode (ss.str());
  double headers=71; // header size in bytes

  double ps_plcpHeaderA=1;
  double ps_plcpHeaderB=1;

  if (modetype =="802.11n")
   {  
      ps_plcpHeaderA = matlabofdm->GetFrameSuccessRate (WifiMode (ss.str()), txVector, std::pow (10.0,snr / 10.0), 2);
      ps_plcpHeaderB = matlabofdm->GetFrameSuccessRate (WifiMode (ss.str()), txVector, std::pow (10.0,snr / 10.0), 12); 
   }
  else  // 802.11ac
   {  
     ps_plcpHeaderA = matlabofdm->GetFrameSuccessRate (WifiMode (ss.str()), txVector, std::pow (10.0,snr / 10.0), 8);
     ps_plcpHeaderB = matlabofdm->GetFrameSuccessRate (WifiMode (ss.str()), txVector, std::pow (10.0,snr / 10.0), 9);
   }

  double ps_plcp = matlabofdm->GetFrameSuccessRate (WifiMode (ss.str()), txVector, std::pow (10.0,snr / 10.0), g_payloadsize + headers);
    
  int Expectedpackets = g_samples_TX*(ps_plcp*ps_plcpHeaderA*ps_plcpHeaderB);

  std::cout << "Scenario: " << modetype << " Tx-Rx distance: " << distance << " mcs: " <<mcsvalue << std::endl;
  std::cout <<  " # Packets sent: " << g_samples_TX << std::endl;
  std::cout <<  " E[# received packets]: " << Expectedpackets << std::endl;
  std::cout <<  " Total # of received packets: " << g_samples_RX << std::endl;
  if (g_samples_TX >0)
     {
       double error_percent = std::abs(((double)Expectedpackets - (double)g_samples_RX)/(double)g_samples_TX*100);
       std::cout << " Percentage of Error: " << error_percent <<std::endl;
     }
  
}


NS_LOG_COMPONENT_DEFINE ("WifiSpectrumPerExample");

int main (int argc, char *argv[])
{
  
  //WifiPhyErrorModelTestCaseRun (std::string mode, uint8_t mcsvalue, double distance )
 /* g_payloadsize = 972;
  WifiPhyErrorModelTestCaseRun ("802.11n", 3, 80.0);
  
  g_payloadsize = 34;
  WifiPhyErrorModelTestCaseRun ("802.11n", 7, 28.0);
  
  g_payloadsize = 1000;
  WifiPhyErrorModelTestCaseRun ("802.11ac", 3, 91.0);
  */ 
  g_payloadsize = 1000;
  WifiPhyErrorModelTestCaseRun ("802.11ac", 8, 19);
   
  g_payloadsize = 1000; 
  WifiPhyErrorModelTestCaseRun ("802.11ac", 8, 21);
  return 0;
}
