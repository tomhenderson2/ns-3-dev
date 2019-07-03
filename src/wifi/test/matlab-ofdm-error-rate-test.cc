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

#include <sstream>
#include "ns3/simulator.h"
#include "ns3/test.h"
#include "ns3/packet.h"
#include "ns3/wifi-tx-vector.h"
#include "ns3/wifi-phy.h"
#include "ns3/wifi-helper.h"
#include "ns3/node-container.h"
#include "ns3/config.h"
#include <ns3/boolean.h>
#include "ns3/string.h"
#include <ns3/integer.h>
#include <ns3/uinteger.h>
#include <ns3/double.h>
#include "ns3/ssid.h"
#include <ns3/mobility-helper.h>
#include "ns3/spectrum-wifi-helper.h"
#include "ns3/packet-socket-helper.h"
#include "ns3/packet-socket-address.h"
#include "ns3/packet-socket-client.h"
#include "ns3/packet-socket-server.h"
#include "ns3/multi-model-spectrum-channel.h"
#include "ns3/propagation-loss-model.h"
#include "ns3/propagation-delay-model.h"
#include "ns3/wifi-mac-helper.h"
#include "ns3/position-allocator.h"
#include "ns3/application-container.h"
#include "ns3/matlab-ofdm-error-rate-model.h"
#include "ns3/rng-seed-manager.h"

using namespace ns3;


class MatlabOfdmErrorRateTestCase : public TestCase
{
public:
  MatlabOfdmErrorRateTestCase (std::string modetype, int mcsvalue, double distance, uint32_t payloadSize);
  virtual void DoRun ();
private:
  std::string m_modetype;
  int m_mcsvalue;
  double m_distance;
  uint32_t m_payloadSize;
  double m_signalDbm;
  double m_noiseDbm;
  uint32_t m_samples_RX;
  uint32_t m_samples_TX;
  void MonitorSniffRx (Ptr<const Packet> packet,
                       uint16_t channelFreqMhz,
                       WifiTxVector txVector,
                       MpduInfo aMpdu,
                       SignalNoiseDbm signalNoise);
  void MonitorSniffTx (Ptr<const Packet> packet,
                       uint16_t channelFreqMhz,
                       WifiTxVector txVector,
                       MpduInfo aMpdu);
};

MatlabOfdmErrorRateTestCase::MatlabOfdmErrorRateTestCase (std::string modetype, int mcsvalue, double distance, uint32_t payloadSize)
  : TestCase ("Test case string"),
    m_modetype (modetype),
    m_mcsvalue (mcsvalue),
    m_distance (distance),
    m_payloadSize (payloadSize)
{
}

void
MatlabOfdmErrorRateTestCase::MonitorSniffRx (Ptr<const Packet> packet,
                                             uint16_t channelFreqMhz,
                                             WifiTxVector txVector,
                                             MpduInfo aMpdu,
                                             SignalNoiseDbm signalNoise)

{
  if (packet->GetSize () >= m_payloadSize)
    {
      m_samples_RX++;
      m_signalDbm = signalNoise.signal;
      m_noiseDbm = signalNoise.noise;
    }
}

void
MatlabOfdmErrorRateTestCase::MonitorSniffTx (Ptr<const Packet> packet,
                                             uint16_t channelFreqMhz,
                                             WifiTxVector txVector,
                                             MpduInfo aMpdu)

{
  if (packet->GetSize () >= m_payloadSize)
    {
      m_samples_TX++;
    }
}

void
MatlabOfdmErrorRateTestCase::DoRun ()
{

 /* RngSeedManager::SetSeed (1);
  RngSeedManager::SetRun (2);*/
  int64_t streamNumber = 100;

  double simulationTime = 10;
  //std::string wifiModelType = "ns3::SpectrumWifiPhy";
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


  StringValue dataRate;
  std::stringstream ss;
  WifiHelper wifi;
  Ssid ssid;
  if (m_modetype == "802.11n")
    {
      wifi.SetStandard (WIFI_PHY_STANDARD_80211n_5GHZ);
      ssid = Ssid ("ns380211n");
      ss << "HtMcs" << m_mcsvalue;
      dataRate = StringValue (ss.str ());
    }
  else if (m_modetype == "802.11ac")
    {
      wifi.SetStandard (WIFI_PHY_STANDARD_80211ac);
      ssid = Ssid ("ns380211ac");
      ss << "VhtMcs" << m_mcsvalue;
      dataRate = StringValue (ss.str ());
    }

  WifiMacHelper mac;
  wifi.SetRemoteStationManager ("ns3::ConstantRateWifiManager","DataMode", dataRate,
                                "ControlMode", dataRate);
  NetDeviceContainer staDevice;
  NetDeviceContainer apDevice;

  mac.SetType ("ns3::StaWifiMac",
               "Ssid", SsidValue (ssid));
  staDevice = wifi.Install (spectrumPhy, mac, wifiStaNode);
  // Assign fixed streams to random variables in use
  wifi.AssignStreams (staDevice, streamNumber);

  mac.SetType ("ns3::ApWifiMac",
               "Ssid", SsidValue (ssid));
  apDevice = wifi.Install (spectrumPhy, mac, wifiApNode);
  // Assign fixed streams to random variables in use
  wifi.AssignStreams (apDevice, streamNumber);

  
  // mobility.
  MobilityHelper mobility;
  Ptr<ListPositionAllocator> positionAlloc = CreateObject<ListPositionAllocator> ();
  positionAlloc->Add (Vector (0.0, 0.0, 0.0));
  positionAlloc->Add (Vector (m_distance, 0.0, 0.0));
  mobility.SetPositionAllocator (positionAlloc);

  mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");

  mobility.Install (wifiApNode);
  mobility.Install (wifiStaNode);


  PacketSocketHelper packetSocket;
  packetSocket.Install (wifiApNode);
  packetSocket.Install (wifiStaNode);
 
  PacketSocketAddress socketAddr;
  socketAddr.SetSingleDevice (apDevice.Get (0)->GetIfIndex ());
  socketAddr.SetPhysicalAddress (staDevice.Get (0)->GetAddress ());
  socketAddr.SetProtocol (1);

  // client(AP) transmit packets to server (STA)
  Ptr<PacketSocketClient> client = CreateObject<PacketSocketClient> ();
  client->SetRemote (socketAddr);
  wifiApNode.Get (0)->AddApplication (client);
  client->SetAttribute ("PacketSize", UintegerValue (m_payloadSize));
  client->SetAttribute ("MaxPackets", UintegerValue (0));
  client->SetAttribute ("Interval", TimeValue (MilliSeconds (1)));

  Ptr<PacketSocketServer> server = CreateObject<PacketSocketServer> ();
  server->SetLocal (socketAddr);
  wifiStaNode.Get (0)->AddApplication (server);

  Config::ConnectWithoutContext ("/NodeList/1/DeviceList/*/Phy/MonitorSnifferTx", MakeCallback (&MatlabOfdmErrorRateTestCase::MonitorSniffTx,this));
  Config::ConnectWithoutContext ("/NodeList/0/DeviceList/*/Phy/MonitorSnifferRx", MakeCallback (&MatlabOfdmErrorRateTestCase::MonitorSniffRx,this));

  if (enablePcap)
    {
      std::stringstream ss;
      ss << "wifi-matlabofdm-errormodel-test" << m_modetype << "-" << m_mcsvalue;
      spectrumPhy.EnablePcap (ss.str (), apDevice);
    }

  m_signalDbm = 0;
  m_noiseDbm = 0;
  m_samples_RX = 0;
  m_samples_TX = 0;
  Simulator::Stop (Seconds (simulationTime + 1));
  Simulator::Run ();
  Simulator::Destroy ();

  double snr = m_signalDbm - m_noiseDbm;

  Ptr <MatlabOfdmErrorRateModel> matlabofdm = CreateObject<MatlabOfdmErrorRateModel> ();
  matlabofdm->DoInitialize ();
  WifiTxVector txVector;
  txVector.SetMode (ss.str ());
  double headers = 71; // header size in bytes

  double ps_plcpHeaderA = 1;
  double ps_plcpHeaderB = 1;

  if (m_modetype == "802.11n")
    {
      ps_plcpHeaderA = matlabofdm->GetFrameSuccessRate (WifiMode (ss.str ()), txVector, std::pow (10.0,snr / 10.0), 2);
      ps_plcpHeaderB = matlabofdm->GetFrameSuccessRate (WifiMode (ss.str ()), txVector, std::pow (10.0,snr / 10.0), 12);
    }
  else  // 802.11ac
    {
      ps_plcpHeaderA = matlabofdm->GetFrameSuccessRate (WifiMode (ss.str ()), txVector, std::pow (10.0,snr / 10.0), 8);
      ps_plcpHeaderB = matlabofdm->GetFrameSuccessRate (WifiMode (ss.str ()), txVector, std::pow (10.0,snr / 10.0), 9);
    }

  double ps_plcp = matlabofdm->GetFrameSuccessRate (WifiMode (ss.str ()), txVector, std::pow (10.0,snr / 10.0), m_payloadSize + headers);

  int Expectedpackets = m_samples_TX * (ps_plcp * ps_plcpHeaderA * ps_plcpHeaderB);

  int toleranceRxPackets = 10;
 
  std::cout << "Scenario: " << m_modetype << " Tx-Rx distance: " << m_distance << " mcs: " << m_mcsvalue << std::endl;
  std::cout <<  " # Packets sent: " << m_samples_TX << std::endl;
  std::cout <<  " E[# received packets]: " << Expectedpackets << std::endl;
  std::cout <<  " Total # of received packets: " << m_samples_RX << std::endl;
  if (m_samples_TX > 0)
    {
      toleranceRxPackets =1000; 
    }
  
  std::cout << "samples " << m_samples_RX << " exp " << Expectedpackets << " tol " << toleranceRxPackets << std::endl;
  NS_TEST_ASSERT_MSG_EQ_TOL (static_cast<int> (m_samples_RX), Expectedpackets, toleranceRxPackets, 
                                 " too different DL RX packets reported");


}

class MatlabOfdmErrorRateTestSuite : public TestSuite
{
public:
  MatlabOfdmErrorRateTestSuite ();
};

MatlabOfdmErrorRateTestSuite::MatlabOfdmErrorRateTestSuite ()
  : TestSuite ("matlab-ofdm-error-rate", UNIT)
{

    // arguments are mode, MCS, distance, payload size
    AddTestCase (new MatlabOfdmErrorRateTestCase ("802.11n", 3, 80.0, 972), TestCase::QUICK);
    AddTestCase (new MatlabOfdmErrorRateTestCase ("802.11n", 7, 28.0, 34), TestCase::QUICK);
    AddTestCase (new MatlabOfdmErrorRateTestCase ("802.11ac", 3, 91.0, 1000), TestCase::QUICK);
    AddTestCase (new MatlabOfdmErrorRateTestCase ("802.11ac", 8, 19, 1000), TestCase::QUICK);
    AddTestCase (new MatlabOfdmErrorRateTestCase ("802.11ac", 8, 21, 1000), TestCase::QUICK);
    
}

static MatlabOfdmErrorRateTestSuite matlabOfdmErrorRateTestSuite;
