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
 * Author: Manuel Requena <manuel.requena@cttc.es>
 */

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/mobility-module.h"
#include "ns3/lte-module.h"
#include "ns3/config-store.h"
#include <ns3/buildings-helper.h>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>

//#include "ns3/gtk-config-store.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("LenaSimple");

// These variables are declared outside of main() so that they may be
// referenced in the callbacks below.  They are prefixed with "g_" to
// indicate global variable status.
std::ofstream g_cqiTrace;


// Parse context strings of the form "/NodeList/3/DeviceList/1/Mac/Assoc"
// to extract the NodeId
uint32_t
ContextToNodeId (std::string context)
{
  std::string sub = context.substr (10);  // skip "/NodeList/"
  uint32_t pos = sub.find ("/Device");
  return atoi (sub.substr (0,pos).c_str ());
}



void
NotifyCqiReport (std::string context, uint16_t rnti, uint8_t cqi)
{
  g_cqiTrace << std::setw (7) << std::setprecision (3) << std::fixed << Simulator::Now ().GetSeconds () << " "
    << std::setw (4) << ContextToNodeId (context) << " "
    << std::setw (4) << rnti  << " "
    << std::setw (3) << static_cast<uint16_t> (cqi) << std::endl;
}


int main (int argc, char *argv[])
{
  LogComponentEnable ("LenaSimple", LOG_LEVEL_ALL);

  //Command line arguments
  Time simTime = MilliSeconds (1050);
  bool useCa = false;
  Time rlcStatsEpoch = MilliSeconds (250);
  uint32_t numBearers = 1;
  bool connectCustomTraces = false;

  CommandLine cmd;
  cmd.AddValue ("simTime", "Total duration of the simulation", simTime);
  cmd.AddValue ("useCa", "Whether to use carrier aggregation.", useCa);
  cmd.AddValue ("rlcStatsEpoch", "RLC stats epoch duration.", rlcStatsEpoch);
  cmd.AddValue ("connectCustomTraces", "Connect custom traces.", connectCustomTraces);
  cmd.AddValue ("numBearers", "Number of data radio bearers to be activated.", numBearers);
  cmd.Parse (argc, argv);

  // to save a template default attribute file run it like this:
  // ./waf --command-template="%s --ns3::ConfigStore::Filename=input-defaults.txt --ns3::ConfigStore::Mode=Save --ns3::ConfigStore::FileFormat=RawText" --run src/lte/examples/lena-simple
  //
  // to load a previously created default attribute file
  // ./waf --command-template="%s --ns3::ConfigStore::Filename=input-defaults.txt --ns3::ConfigStore::Mode=Load --ns3::ConfigStore::FileFormat=RawText" --run src/lte/examples/lena-simple

  ConfigStore inputConfig;
  inputConfig.ConfigureDefaults ();

  // Parse again so you can override default values from the command line
  cmd.Parse (argc, argv);

  if (useCa)
   {
     Config::SetDefault ("ns3::LteHelper::UseCa", BooleanValue (useCa));
     Config::SetDefault ("ns3::LteHelper::NumberOfComponentCarriers", UintegerValue (2));
     Config::SetDefault ("ns3::LteHelper::EnbComponentCarrierManager", StringValue ("ns3::RrComponentCarrierManager"));
   }

  //Trace files prefix
  std::string traceFilePrefix = "lena-simple";

  //Add trace file prefix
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

  // Uncomment to enable logging
  // lteHelper->EnableLogComponents ();

  NS_LOG_INFO ("2. Create Nodes: eNodeB and UE");
  NodeContainer enbNodes;
  NodeContainer ueNodes;
  enbNodes.Create (1);
  ueNodes.Create (1);


  NS_LOG_INFO ("3. Install Mobility Model");
  MobilityHelper mobility;
  mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
  mobility.Install (enbNodes);
  mobility.Install (ueNodes);


  NS_LOG_INFO ("4. Create Devices and install them in the Nodes (eNB and UE)");
  NetDeviceContainer enbDevs;
  NetDeviceContainer ueDevs;
  // Default scheduler is PF, uncomment to use RR
  //lteHelper->SetSchedulerType ("ns3::RrFfMacScheduler");

  enbDevs = lteHelper->InstallEnbDevice (enbNodes);
  ueDevs = lteHelper->InstallUeDevice (ueNodes);

  NS_LOG_INFO ("5. Attach a UE to a eNB");
  lteHelper->Attach (ueDevs, enbDevs.Get (0));

  NS_LOG_INFO ("6. Activate data radio bearer");
  enum EpsBearer::Qci q = EpsBearer::GBR_CONV_VOICE;
  EpsBearer bearer (q);
  for (uint32_t i = 0; i < numBearers; i++)
    {
      lteHelper->ActivateDataRadioBearer (ueDevs, bearer);
    }

  //connect custom trace sinks
  if (connectCustomTraces)
    {
      g_cqiTrace.open ((traceFilePrefix + ".cqi.dat").c_str(), std::ofstream::out);
      g_cqiTrace << "# time   nodeId   rnti   cqi" << std::endl;

      Config::Connect ("/NodeList/*/DeviceList/*/$ns3::LteEnbNetDevice/ComponentCarrierMap/*/FfMacScheduler/$ns3::PfFfMacScheduler/RxWidebandCqi",
                       MakeCallback (&NotifyCqiReport));
    }

  // Enable traces
  lteHelper->EnableTraces ();

  //set epoch duration of the RLC stats
  Ptr<RadioBearerStatsCalculator> rlcStats = lteHelper->GetRlcStats ();
  rlcStats->SetAttribute ("EpochDuration", TimeValue (rlcStatsEpoch));

  Simulator::Stop (simTime);
  Simulator::Run ();

  // GtkConfigStore config;
  // config.ConfigureAttributes ();

  Simulator::Destroy ();

  // Close any open file descriptors
  g_cqiTrace.close ();

  return 0;
}
