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

// This is a simple example of an IEEE 802.11n Wi-Fi network.
//
// The main use case is to enable and test different error models for
// frequency-selective channels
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
//    --index:           restrict index to single value between 0 and 7 [256]
//    --enablePcap:      enable pcap output [false]
//
// By default, the program will step through 7 index values, corresponding
// to the following MCS 0 to 7 for 20 MHz channel and send UDP packets for 10 seconds 
// through channel model-D. The program utilizes the new based PHY abstraction method
// for frequency selective channels
//
//The program outputs results such as:
//
//wifiType: ns3::SpectrumWifiPhy
//Distance:[60,50,40,30,20,10,8,5]m for MCS 0 to 7; TxPower: 1 dBm (1.3 mW)
//index   MCS Rate (Mb/s) Tput (Mb/s) Received 
//    0     0       6.5     4.04041    5196
//    1     1        13     7.63448    9818
//    2     2      19.5     6.56916    8448
//    3     3        26     13.5022   17364
//    4     4        39     13.2542   17045
//    5     5        52     29.6157   38086
//    6     6      58.5     29.4275   37844
//    7     7        65     37.4181   48120
//
// the program also outputs "" file, it contains Effective-SNR vs PER dat corresponding
// to each packet and data for AWGN SNR vs PER from MatlabOfdmErrorModel. Overlapping plot
// can be obtained using: gnuplot wifi-eesm-comparison-11n.plt

#include <sstream>
#include <iomanip>

#include "ns3/core-module.h"
#include "ns3/config-store-module.h"
#include "ns3/network-module.h"
#include "ns3/applications-module.h"
#include "ns3/wifi-module.h"
#include "ns3/mobility-module.h"
#include "ns3/spectrum-module.h"
#include "ns3/internet-module.h"
#include "ns3/spectrum-wifi-phy.h"
#include "ns3/gnuplot.h"
#include <vector>
#include <fstream>
#include <cmath>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("WifiSpectrumMultipathExample");

double m_noise_dBm = 100.965985;
double m_gainRxTxNoiseFigure = 7;
std::vector<double> m_snr;
std::vector<double> m_per;
Time m_rxdurationTh = Time (10000);

void
SignalSnrPer(Time rxDuration, double snr ,double per)
{
  if (rxDuration > m_rxdurationTh) // threshold check to skip managment frames
  {
   m_snr.push_back(10*log10(snr));
   m_per.push_back(per);
  }
}
int main (int argc, char *argv[])
{
  bool udp = true;
  double distance[] = {60,50,40,30,20,10,8,5};
  double simulationTime = 10; //seconds
  uint16_t index =256;
  std::string channeltype = "tgn-D";
  std::string errorModelType = "ns3::MatlabOfdmErrorRateModel";
  bool enablePcap = false;
  bool enableEesmPlot = true;      
  const uint32_t tcpPacketSize = 1448;

  CommandLine cmd;
  cmd.AddValue ("simulationTime", "Simulation time in seconds", simulationTime);
  cmd.AddValue ("udp", "UDP if set to 1, TCP otherwise", udp);
  cmd.AddValue ("enable-eesm-plot", "Plots eesm mapping curves", enableEesmPlot);
  cmd.AddValue ("index", "restrict index to single value between 0 and 7", index);
  cmd.AddValue ("enablePcap", "enable pcap output", enablePcap);
  cmd.Parse (argc,argv);

  uint16_t startIndex = 0;
  uint16_t stopIndex = 7;
  if (index < 8)
   {
      startIndex = index;
      stopIndex = index;
   }
 
  std::cout << "wifiType: ns3::SpectrumWifiPhy" << std::endl; 
  std::cout << "Distance:[60,50,40,30,20,10,8,5]m for MCS 0 to 7" << "; TxPower: 1 dBm (1.3 mW)" << std::endl;
  std::cout << std::setw (5) << "index" <<
    std::setw (6) << "MCS" <<
    std::setw (12) << "Rate (Mb/s)" <<
    std::setw (12) << "Tput (Mb/s)" <<
    std::setw (10) << "Received " <<
    std::endl;
  std::ofstream SnrPerfile;
  if (enableEesmPlot)
       {
         SnrPerfile.open("wifi-eesm-comparison-11n.plt"); 
       }
  
  Gnuplot SnrPerplot = Gnuplot ("wifi-eesm-comparison-11n.eps");
      
   
 for (uint16_t i = startIndex; i <= stopIndex; i++)
    {
      uint32_t payloadSize;
      if (udp)
        {
          payloadSize = 972; // 1000 bytes IPv4
          //payloadSize = 1458;
        }
      else
        {
          payloadSize = 1448; // 1500 bytes IPv6
          Config::SetDefault ("ns3::TcpSocket::SegmentSize", UintegerValue (payloadSize));
        }

      NodeContainer wifiStaNodes;
      wifiStaNodes.Create (2);
      
      SpectrumWifiPhyHelper spectrumPhy = SpectrumWifiPhyHelper::Default ();

      Config::SetDefault ("ns3::SpectrumWifiPhy::FastFadingChannelType", StringValue (channeltype));
    
      //Ptr<SingleModelSpectrumChannel> spectrumChannel = CreateObject<SingleModelSpectrumChannel> ();
      Ptr<MultiModelSpectrumChannel> spectrumChannel = CreateObject<MultiModelSpectrumChannel> ();  
      Ptr<FriisPropagationLossModel> lossModel = CreateObject<FriisPropagationLossModel> ();
      lossModel->SetFrequency (5.180e9);
      spectrumChannel->AddPropagationLossModel (lossModel);
      //spectrumChannel->AddSpectrumPropagationLossModel (lossModel);

      Ptr<ConstantSpeedPropagationDelayModel> delayModel
        = CreateObject<ConstantSpeedPropagationDelayModel> ();
      spectrumChannel->SetPropagationDelayModel (delayModel);

      spectrumPhy.SetChannel (spectrumChannel);
      spectrumPhy.SetErrorRateModel (errorModelType);
      spectrumPhy.Set ("Frequency", UintegerValue (5180));
      spectrumPhy.Set ("TxPowerStart", DoubleValue (1)); // dBm  (1.26 mW)
      spectrumPhy.Set ("TxPowerEnd", DoubleValue (1));     
      spectrumPhy.Set ("ChannelWidth", UintegerValue (20));

      if (i <= 7)
        {
          spectrumPhy.Set ("ChannelWidth", UintegerValue (20));
        }
     
      WifiHelper wifi;
      wifi.SetStandard (WIFI_PHY_STANDARD_80211n_5GHZ);
      WifiMacHelper mac;

      Ssid ssid = Ssid ("ns380211n");
      std::string modeString = "HtMcs0";
      Gnuplot2dDataset matlabofdmdataset ("ErrorModel");
      Gnuplot2dDataset SnrPerdataset ("EESM"); 

      double datarate = 0;
      StringValue DataRate;
      if (i == 0)
        {
          DataRate = StringValue ("HtMcs0");
          datarate = 6.5;
          modeString = "HtMcs0";    
          matlabofdmdataset.SetTitle("AWGN HtMcs0");
          SnrPerdataset.SetTitle("EESM-HtMcs0");
        }
      else if (i == 1)
        {
          DataRate = StringValue ("HtMcs1");
          datarate = 13;
          modeString = "HtMcs1";
          matlabofdmdataset.SetTitle("AWGN HtMcs1");
          SnrPerdataset.SetTitle("EESM-HtMcs1");
        }
      else if (i == 2)
        {
          DataRate = StringValue ("HtMcs2");
          datarate = 19.5;
          modeString = "HtMcs2";
          matlabofdmdataset.SetTitle("AWGN HtMcs2");
          SnrPerdataset.SetTitle("EESM-HtMcs2");
        }
      else if (i == 3)
        {
          DataRate = StringValue ("HtMcs3");
          datarate = 26;
          modeString = "HtMcs3";
          matlabofdmdataset.SetTitle("AWGN HtMcs3");
          SnrPerdataset.SetTitle("EESM-HtMcs3");
        }
      else if (i == 4)
        {
          DataRate = StringValue ("HtMcs4");
          datarate = 39;
          modeString = "HtMcs4";
          matlabofdmdataset.SetTitle("AWGN HtMcs4");
          SnrPerdataset.SetTitle("EESM-HtMcs4");
        }
      else if (i == 5)
        {
          DataRate = StringValue ("HtMcs5");
          datarate = 52;
          modeString = "HtMcs5";
          matlabofdmdataset.SetTitle("AWGN HtMcs5");
          SnrPerdataset.SetTitle("EESM-HtMcs5");
        }
      else if (i == 6)
        {
          DataRate = StringValue ("HtMcs6");
          datarate = 58.5;
          modeString = "HtMcs6";
          matlabofdmdataset.SetTitle("AWGN HtMcs6");
          SnrPerdataset.SetTitle("EESM-HtMcs6");
        }
      else
        {
          DataRate = StringValue ("HtMcs7");
          datarate = 65;
          modeString = "HtMcs7";
          matlabofdmdataset.SetTitle("AWGN HtMcs7");
          SnrPerdataset.SetTitle("EESM-HtMcs7");
        }
      m_rxdurationTh = Time (payloadSize * 8000 / datarate);  
      wifi.SetRemoteStationManager ("ns3::ConstantRateWifiManager","DataMode", DataRate,
                                    "ControlMode", DataRate);

      NetDeviceContainer staDevices;

      mac.SetType ("ns3::AdhocWifiMac",
                   "Ssid", SsidValue (ssid));
      staDevices = wifi.Install (spectrumPhy, mac, wifiStaNodes);
      
      // mobility.
      MobilityHelper mobility;
      Ptr<ListPositionAllocator> positionAlloc = CreateObject<ListPositionAllocator> ();

      positionAlloc->Add (Vector (0.0, 0.0, 0.0));
      positionAlloc->Add (Vector (distance[i], 0.0, 0.0));
      mobility.SetPositionAllocator (positionAlloc);

      mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");

      mobility.Install (wifiStaNodes);

      /* Internet stack*/
      InternetStackHelper stack;
      stack.Install (wifiStaNodes);

      Ipv4AddressHelper address;

      address.SetBase ("192.168.1.0", "255.255.255.0");
      Ipv4InterfaceContainer staNodeInterfaces;

      staNodeInterfaces = address.Assign (staDevices);

      /* Setting applications */
      ApplicationContainer serverApp, sinkApp;
      if (udp)
        {
          //UDP flow
          UdpServerHelper myServer (9);
          serverApp = myServer.Install (wifiStaNodes.Get (0));
          serverApp.Start (Seconds (0.0));
          serverApp.Stop (Seconds (simulationTime + 1));

          UdpClientHelper myClient (staNodeInterfaces.GetAddress (0), 9);
          myClient.SetAttribute ("MaxPackets", UintegerValue (100000));
          myClient.SetAttribute ("Interval", TimeValue (MicroSeconds (100)));
          myClient.SetAttribute ("PacketSize", UintegerValue (payloadSize));

          ApplicationContainer clientApp = myClient.Install (wifiStaNodes.Get (1));
          clientApp.Start (Seconds (1.0));
          clientApp.Stop (Seconds (simulationTime + 1));
        }
      else
        {
          //TCP flow
          uint16_t port = 50000;
          Address apLocalAddress (InetSocketAddress (Ipv4Address::GetAny (), port));
          PacketSinkHelper packetSinkHelper ("ns3::TcpSocketFactory", apLocalAddress);
          sinkApp = packetSinkHelper.Install (wifiStaNodes.Get (0));

          sinkApp.Start (Seconds (0.0));
          sinkApp.Stop (Seconds (simulationTime + 1));

          OnOffHelper onoff ("ns3::TcpSocketFactory",Ipv4Address::GetAny ());
          onoff.SetAttribute ("OnTime",  StringValue ("ns3::ConstantRandomVariable[Constant=1]"));
          onoff.SetAttribute ("OffTime", StringValue ("ns3::ConstantRandomVariable[Constant=0]"));
          onoff.SetAttribute ("PacketSize", UintegerValue (payloadSize));
          onoff.SetAttribute ("DataRate", DataRateValue (1000000000)); //bit/s
          ApplicationContainer apps;

          AddressValue remoteAddress (InetSocketAddress (staNodeInterfaces.GetAddress (0), port));
          onoff.SetAttribute ("Remote", remoteAddress);
          apps.Add (onoff.Install (wifiStaNodes.Get (1)));
          apps.Start (Seconds (1.0));
          apps.Stop (Seconds (simulationTime + 1));
        }

      if (enableEesmPlot)  
        {      
          Config::ConnectWithoutContext ("/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phy/$ns3::WifiPhy/SignalSnrPer", MakeCallback (&SignalSnrPer));
        }
      if (enablePcap)
        {
          std::stringstream ss;
          ss << "wifi-spectrum-multipath-example-" << i;
          spectrumPhy.EnablePcap (ss.str (), staDevices);
        }

      Simulator::Stop (Seconds (simulationTime + 1));
      Simulator::Run ();

      double throughput = 0;
      uint32_t totalPacketsThrough = 0;
      if (udp)
        {
          //UDP
          totalPacketsThrough = DynamicCast<UdpServer> (serverApp.Get (0))->GetReceived ();
          throughput = totalPacketsThrough * payloadSize * 8 / (simulationTime * 1000000.0); //Mbit/s
        }
      else
        {
          //TCP
          uint32_t totalBytesRx = DynamicCast<PacketSink> (sinkApp.Get (0))->GetTotalRx ();
          totalPacketsThrough = totalBytesRx / tcpPacketSize;
          throughput = totalBytesRx * 8 / (simulationTime * 1000000.0); //Mbit/s
        }
        std::cout << std::setw (5) << i <<
        std::setw (6) << (i % 8) <<
        std::setw (10) << datarate <<
        std::setw (12) << throughput <<
        std::setw (8) << totalPacketsThrough << std::endl;
      
      Simulator::Destroy ();

      // plot of PER vs SNR         
      if (enableEesmPlot)  
        {      
          WifiTxVector txV1;
          txV1.SetMode (modeString);
          Ptr <MatlabOfdmErrorRateModel> matlabofdm = CreateObject<MatlabOfdmErrorRateModel> ();
          matlabofdm->DoInitialize();
          for (double snr = -5.0; snr <= 30.0; snr += 0.1)
             {
               WifiMode mode(modeString);
               double coderate= (double)mode.GetDataRate(txV1)/(double)mode.GetPhyRate (txV1);
               double ps = matlabofdm->GetChunkSuccessRate (mode , txV1, std::pow (10.0,snr / 10.0), payloadSize * 8 /coderate);
               matlabofdmdataset.Add (snr, 1-ps);
             }          
          SnrPerdataset.SetStyle (Gnuplot2dDataset::DOTS);
          for (unsigned i=0; i < m_per.size(); i++) 
             {
              SnrPerdataset.Add(m_snr[i],m_per[i]);
             }
          m_snr.clear();
          m_per.clear();
          SnrPerplot.AddDataset(SnrPerdataset);
          SnrPerplot.AddDataset (matlabofdmdataset);
        }  
 
    } // end for loop

    if (enableEesmPlot)  
      {       
        SnrPerplot.SetTerminal ("postscript eps color enh \"Times-BoldItalic\"");
        SnrPerplot.SetLegend ("SNR(dB)", "Packet Error Rate");
        SnrPerplot.SetExtra  ("set xrange [-5:30]\n\
set log y\n\
set yrange [0.0001:1]\n\
set style line 1 linewidth 5 linecolor rgb \"red\" \n\
set style line 3 linewidth 5 linecolor rgb \"red\" \n\
set style line 5 linewidth 5 linecolor rgb \"red\" \n\
set style line 7 linewidth 5 linecolor rgb \"red\" \n\
set style line 9 linewidth 5 linecolor rgb \"red\" \n\
set style line 11 linewidth 5 linecolor rgb \"red\" \n\
set style line 13 linewidth 5 linecolor rgb \"red\" \n\
set style line 15 linewidth 5 linecolor rgb \"red\" \n\
set style increment user"                                                                                                                                                                                                                                                         );
       SnrPerplot.GenerateOutput (SnrPerfile);
       SnrPerfile.close ();
      }

  return 0;
} 

