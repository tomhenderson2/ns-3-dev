
/*
 * Copyright (c) 2023 University of Washington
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
 */
#include "ns3/ampdu-tag.h"
#include "ns3/ap-wifi-mac.h"
#include "ns3/boolean.h"
#include "ns3/config.h"
#include "ns3/constant-position-mobility-model.h"
#include "ns3/double.h"
#include "ns3/eht-configuration.h"
#include "ns3/he-phy.h"
#include "ns3/he-ppdu.h"
#include "ns3/interference-helper.h"
#include "ns3/log.h"
#include "ns3/mobility-helper.h"
#include "ns3/mpdu-aggregator.h"
#include "ns3/multi-model-spectrum-channel.h"
#include "ns3/nist-error-rate-model.h"
#include "ns3/ofdm-ppdu.h"
#include "ns3/packet-socket-address.h"
#include "ns3/packet-socket-client.h"
#include "ns3/packet-socket-helper.h"
#include "ns3/packet-socket-server.h"
#include "ns3/pointer.h"
#include "ns3/rng-seed-manager.h"
#include "ns3/simple-frame-capture-model.h"
#include "ns3/single-model-spectrum-channel.h"
#include "ns3/spectrum-wifi-helper.h"
#include "ns3/spectrum-wifi-phy.h"
#include "ns3/test.h"
#include "ns3/threshold-preamble-detection-model.h"
#include "ns3/wifi-bandwidth-filter.h"
#include "ns3/wifi-mac-header.h"
#include "ns3/wifi-mpdu.h"
#include "ns3/wifi-net-device.h"
#include "ns3/wifi-phy-reception-trace-helper.h"
#include "ns3/wifi-psdu.h"
#include "ns3/wifi-spectrum-phy-interface.h"
#include "ns3/wifi-spectrum-signal-parameters.h"
#include "ns3/wifi-spectrum-value-helper.h"
#include "ns3/wifi-utils.h"
#include "ns3/yans-wifi-channel.h"
#include "ns3/yans-wifi-phy.h"
#include <ns3/propagation-loss-model.h>

#include <optional>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("WifiPhyReceptionTraceHelperTest");

/**
 * \ingroup wifi-test
 * \brief Implements a test case to evaluate the reception process of WiFi Physical Layer (PHY)
 * frames (PPDU) with multiple MAC Protocol Data Units (MPDUs).
 *
 * This class extends the TestCase class to simulate and analyze the reception of PPDUs containing
 * either one or two MPDUs. It specifically tests the PHY layer's capability to handle multiple
 * MPDUs addressed to specific receivers, measuring success and failure rates. The simulation setup
 * includes configuring transmit and receive power levels, and the class provides functionality to
 * check statistics related to PPDU and MPDU reception success and failure, as well as overlap
 * handling.
 */
class TestWifiPhyReceptionTraceHelper : public TestCase
{
  public:
    /**
     * Constructs a TestWifiPhyReceptionTraceHelper instance with a given test name.
     * \param test_name The name of the test case.
     */
    TestWifiPhyReceptionTraceHelper(std::string test_name);

    /**
     * Destructor.
     */
    ~TestWifiPhyReceptionTraceHelper() override = default;

  private:
    void DoSetup() override;
    void DoRun() override;
    void DoTeardown() override;

    /**
     * Sends a PPDU containing two MPDUs addressed to specific receivers.
     * \param rxPowerDbm The transmit power in dBm.
     * \param add1 The MAC address of the first receiver.
     * \param add2 The MAC address of the second receiver.
     * \param tx_phy The transmitting PHY object.
     */
    void SendPpduWithTwoMpdus(double rxPowerDbm,
                              Mac48Address add1,
                              Mac48Address add2,
                              Ptr<ns3::SpectrumWifiPhy> tx_phy);

    /**
     * Sends a PPDU containing one MPDU addressed to a specific receiver.
     * \param rxPowerDbm The transmit power in dBm.
     * \param add1 The MAC address of the receiver.
     * \param tx_phy The transmitting PHY object.
     */
    void SendPpduWithOneMpdu(double rxPowerDbm,
                             Mac48Address add1,
                             Ptr<ns3::SpectrumWifiPhy> tx_phy);

    /**
     * Checks the statistics of PPDU and MPDU reception success and failure.
     * \param expectedPpduSuccess The expected number of successful PPDU receptions.
     * \param expectedPpduFailure The expected number of failed PPDU receptions.
     * \param expectedMpduSuccess The expected number of successful MPDU receptions within PPDUs.
     * \param expectedMpduFailure The expected number of failed MPDU receptions within PPDUs.
     * \param expectedOverlaps The expected number of overlapping reception events.
     * \param expectedNonOverlaps The expected number of non-overlapping reception events.
     */
    void CheckAllStats(uint64_t expectedPpduSuccess,
                       uint64_t expectedPpduFailure,
                       uint64_t expectedMpduSuccess,
                       uint64_t expectedMpduFailure,
                       uint64_t expectedOverlaps,
                       uint64_t expectedNonOverlaps);

    /**
     * Checks the statistics of PPDU and MPDU reception success and failure.
     * \param expectedStats The expected counts for PPDU and MPDU reception.
     * @param nodeId The node ID for which to check the received stats.
     * @param deviceId The device ID for which to check the received stats.
     * @param linkId The link ID for which to check the received stats.
     */
    void CheckStats(WifiPhyTraceStatistics expectedStats,
                    uint32_t nodeId,
                    uint32_t deviceId,
                    uint32_t linkId);

    /**
     * Checks the statistics of PPDU and MPDU reception success and failure.
     * \param expectedRecordCount The expected number of records.
     */
    void CheckRecords(uint64_t expectedRecordCount);

    Mac48Address wrongReceiver =
        Mac48Address("00:00:00:00:00:01"); ///< The MAC address representing an incorrect receiver,
                                           ///< used for testing.
    Mac48Address correctReceiver =
        Mac48Address("00:00:00:00:00:03"); ///< The MAC address representing the correct receiver,
                                           ///< used for testing.

    std::map<ns3::Mac48Address, uint32_t> MacToNodeId = {
        {Mac48Address("00:00:00:00:00:04"), 0},
        {Mac48Address("00:00:00:00:00:05"), 1},
        {correctReceiver, 2},
        {wrongReceiver, 3}}; ///< Maps MAC addresses to node IDs. This is done since there is no MAC
                             ///< layer configured and therefore the helper cannot obtain the MAC
                             ///< addresses automatically.

    Ptr<Node> nodeRx;                    ///< The receiving node
    Ptr<SpectrumWifiPhy> m_txA{nullptr}; ///< The transmit function for node A.
    Ptr<SpectrumWifiPhy> m_txB{nullptr}; ///< The transmit function for node B.
    Ptr<SpectrumWifiPhy> m_rx{nullptr};  ///< The receive function for testing.

    WifiPhyReceptionTraceHelper
        m_receptionTraceHelper; ///< The helper being tested for tracking PHY reception events.
};

TestWifiPhyReceptionTraceHelper::TestWifiPhyReceptionTraceHelper(std::string test_name)
    : TestCase{test_name}
{
}

void
TestWifiPhyReceptionTraceHelper::DoSetup()
{
    double txPower = 20;

    Ptr<SingleModelSpectrumChannel> spectrumChannel = CreateObject<SingleModelSpectrumChannel>();

    Ptr<Node> nodeA = CreateObject<Node>();
    Ptr<WifiNetDevice> devA = CreateObject<WifiNetDevice>();
    m_txA = CreateObject<SpectrumWifiPhy>();
    m_txA->SetDevice(devA);
    m_txA->SetTxPowerStart(txPower);
    m_txA->SetTxPowerEnd(txPower);

    Ptr<Node> nodeB = CreateObject<Node>();
    Ptr<WifiNetDevice> devB = CreateObject<WifiNetDevice>();
    m_txB = CreateObject<SpectrumWifiPhy>();
    m_txB->SetDevice(devB);
    m_txB->SetTxPowerStart(txPower);
    m_txB->SetTxPowerEnd(txPower);

    nodeRx = CreateObject<Node>();
    Ptr<WifiNetDevice> devRx = CreateObject<WifiNetDevice>();
    m_rx = CreateObject<SpectrumWifiPhy>();
    m_rx->SetDevice(devRx);

    Ptr<InterferenceHelper> interferenceTxA = CreateObject<InterferenceHelper>();
    m_txA->SetInterferenceHelper(interferenceTxA);
    Ptr<ErrorRateModel> errorTxA = CreateObject<NistErrorRateModel>();
    m_txA->SetErrorRateModel(errorTxA);

    Ptr<InterferenceHelper> interferenceTxB = CreateObject<InterferenceHelper>();
    m_txB->SetInterferenceHelper(interferenceTxB);
    Ptr<ErrorRateModel> errorTxB = CreateObject<NistErrorRateModel>();
    m_txB->SetErrorRateModel(errorTxB);

    Ptr<InterferenceHelper> interferenceRx = CreateObject<InterferenceHelper>();
    m_rx->SetInterferenceHelper(interferenceRx);
    Ptr<ErrorRateModel> errorRx = CreateObject<NistErrorRateModel>();
    m_rx->SetErrorRateModel(errorRx);

    m_txA->AddChannel(spectrumChannel);
    m_txB->AddChannel(spectrumChannel);
    m_rx->AddChannel(spectrumChannel);

    m_txA->ConfigureStandard(WIFI_STANDARD_80211ax);
    m_txB->ConfigureStandard(WIFI_STANDARD_80211ax);
    m_rx->ConfigureStandard(WIFI_STANDARD_80211ax);

    m_txA->SetOperatingChannel(WifiPhy::ChannelTuple{36, 20, WIFI_PHY_BAND_5GHZ, 0});
    m_txB->SetOperatingChannel(WifiPhy::ChannelTuple{36, 20, WIFI_PHY_BAND_5GHZ, 0});
    m_rx->SetOperatingChannel(WifiPhy::ChannelTuple{36, 20, WIFI_PHY_BAND_5GHZ, 0});

    devA->SetPhy(m_txA);
    nodeA->AddDevice(devA);
    devB->SetPhy(m_txB);
    nodeB->AddDevice(devB);
    devRx->SetPhy(m_rx);
    nodeRx->AddDevice(devRx);

    NodeContainer nodes;
    nodes.Add(nodeA);
    nodes.Add(nodeB);
    nodes.Add(nodeRx);

    m_receptionTraceHelper.Enable(nodes, MacToNodeId);

    Ptr<ThresholdPreambleDetectionModel> preambleDetectionModel =
        CreateObject<ThresholdPreambleDetectionModel>();
    preambleDetectionModel->SetAttribute("Threshold", DoubleValue(4));
    preambleDetectionModel->SetAttribute("MinimumRssi", DoubleValue(-82));
    m_rx->SetPreambleDetectionModel(preambleDetectionModel);
}

void
TestWifiPhyReceptionTraceHelper::DoTeardown()
{
    m_txA->Dispose();
    m_txB->Dispose();
    m_rx->Dispose();
}

void
TestWifiPhyReceptionTraceHelper::SendPpduWithTwoMpdus(double rxPowerDbm,
                                                      Mac48Address receiver1,
                                                      Mac48Address receiver2,
                                                      Ptr<ns3::SpectrumWifiPhy> tx_phy)
{
    double txPower = rxPowerDbm;
    tx_phy->SetTxPowerStart(txPower);
    tx_phy->SetTxPowerEnd(txPower);

    WifiTxVector txVector =
        WifiTxVector(HePhy::GetHeMcs0(), 0, WIFI_PREAMBLE_HE_SU, 800, 1, 1, 0, 20, true);

    std::vector<Ptr<WifiMpdu>> mpduList;

    WifiMacHeader hdr1;
    hdr1.SetType(WIFI_MAC_QOSDATA);
    hdr1.SetQosTid(0);
    hdr1.SetAddr1(receiver1); // Changing the expected receiver
    Ptr<Packet> p1 = Create<Packet>(750);
    mpduList.emplace_back(Create<WifiMpdu>(p1, hdr1));

    WifiMacHeader hdr2;
    hdr2.SetType(WIFI_MAC_QOSDATA);
    hdr2.SetQosTid(0);
    hdr2.SetAddr1(receiver2); // Changing the expected receiver
    Ptr<Packet> p2 = Create<Packet>(750);
    mpduList.emplace_back(Create<WifiMpdu>(p2, hdr2));

    Ptr<WifiPsdu> psdu = Create<WifiPsdu>(mpduList);

    tx_phy->Send(psdu, txVector);
}

void
TestWifiPhyReceptionTraceHelper::SendPpduWithOneMpdu(double rxPowerDbm,
                                                     Mac48Address receiver1,
                                                     Ptr<ns3::SpectrumWifiPhy> tx_phy)
{
    double txPower = rxPowerDbm;
    tx_phy->SetTxPowerStart(txPower);
    tx_phy->SetTxPowerEnd(txPower);

    WifiTxVector txVector =
        WifiTxVector(HePhy::GetHeMcs0(), 0, WIFI_PREAMBLE_HE_SU, 800, 1, 1, 0, 20, true);

    std::vector<Ptr<WifiMpdu>> mpduList;

    WifiMacHeader hdr1;
    hdr1.SetType(WIFI_MAC_QOSDATA);
    hdr1.SetQosTid(0);
    hdr1.SetAddr1(receiver1); // Changing the expected receiver
    Ptr<Packet> p1 = Create<Packet>(750);
    mpduList.emplace_back(Create<WifiMpdu>(p1, hdr1));

    Ptr<WifiPsdu> psdu = Create<WifiPsdu>(mpduList);
    tx_phy->Send(psdu, txVector);
}

void
TestWifiPhyReceptionTraceHelper::CheckAllStats(uint64_t expectedPpduSuccess,
                                               uint64_t expectedPpduFailure,
                                               uint64_t expectedMpduSuccess,
                                               uint64_t expectedMpduFailure,
                                               uint64_t expectedOverlaps,
                                               uint64_t expectedNonOverlaps)
{
    WifiPhyTraceStatistics stats = m_receptionTraceHelper.GetStatistics();

    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduSuccess,
                          expectedPpduSuccess,
                          "Didn't receive right number of successful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduFailed,
                          expectedPpduFailure,
                          "Didn't receive right number of unsuccessful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduSuccess,
                          expectedMpduSuccess,
                          "Didn't receive right number of successful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduFailed,
                          expectedMpduFailure,
                          "Didn't receive right number of unsuccessful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numOverlappingPpdu,
                          expectedOverlaps,
                          "Didn't receive right number of overlapping PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numNonOverlappingPpdu,
                          expectedNonOverlaps,
                          "Didn't receive right number of nonoverlapping PPDUs");
    m_receptionTraceHelper.Reset();
}

void
TestWifiPhyReceptionTraceHelper::CheckStats(WifiPhyTraceStatistics expectedStats,
                                            uint32_t nodeId,
                                            uint32_t deviceId,
                                            uint32_t linkId)
{
    WifiPhyTraceStatistics stats = m_receptionTraceHelper.GetStatistics(nodeId, deviceId, linkId);

    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduSuccess,
                          expectedStats.m_numPpduSuccess,
                          "Didn't receive right number of successful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduFailed,
                          expectedStats.m_numPpduFailed,
                          "Didn't receive right number of unsuccessful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduSuccess,
                          expectedStats.m_numMpduSuccess,
                          "Didn't receive right number of successful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduFailed,
                          expectedStats.m_numMpduFailed,
                          "Didn't receive right number of unsuccessful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numOverlappingPpdu,
                          expectedStats.m_numOverlappingPpdu,
                          "Didn't receive right number of overlapping PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numNonOverlappingPpdu,
                          expectedStats.m_numNonOverlappingPpdu,
                          "Didn't receive right number of nonoverlapping PPDUs");
}

void
TestWifiPhyReceptionTraceHelper::CheckRecords(uint64_t expectedRecordCount)
{
    auto records = m_receptionTraceHelper.GetPpduReceptionRecords();
    NS_TEST_ASSERT_MSG_EQ(records.size(),
                          expectedRecordCount,
                          "Didn't produce the right number of Records");
}

void
TestWifiPhyReceptionTraceHelper::DoRun()
{
    RngSeedManager::SetSeed(1);
    RngSeedManager::SetRun(2);
    int64_t streamNumber = 1;
    double rxPowerDbm = -80;
    streamNumber += m_txA->AssignStreams(streamNumber);
    streamNumber += m_txB->AssignStreams(streamNumber);
    streamNumber += m_rx->AssignStreams(streamNumber);
    WifiPhyTraceStatistics expectedStats;

    m_receptionTraceHelper.Start(Seconds(0.01));

    // CASE 1: PPDU Reception with Sufficient RSSI With SOME Frames Addressed to Receiver
    expectedStats.m_numPpduSuccess = 1;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 1;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 1;

    // A-MPDU 1
    Simulator::Schedule(Seconds(0.1),
                        &TestWifiPhyReceptionTraceHelper::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        wrongReceiver,   // One MPDU addressed to
                        m_txA);

    Simulator::Schedule(Seconds(0.19),
                        &TestWifiPhyReceptionTraceHelper::CheckRecords,
                        this,
                        2); // Total Records

    Simulator::Schedule(Seconds(0.2),
                        &TestWifiPhyReceptionTraceHelper::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(0.2),
                        &TestWifiPhyReceptionTraceHelper::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 2: PPDU Reception with inSufficient RSSI With SOME Frames Addressed to Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 1;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 1;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 1;
    rxPowerDbm = -83;
    // A-MPDU 1
    Simulator::Schedule(Seconds(0.3),
                        &TestWifiPhyReceptionTraceHelper::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        wrongReceiver,   // One MPDU addressed to
                        m_txA);

    Simulator::Schedule(Seconds(0.39),
                        &TestWifiPhyReceptionTraceHelper::CheckRecords,
                        this,
                        2); // TotalRecords

    Simulator::Schedule(Seconds(0.4),
                        &TestWifiPhyReceptionTraceHelper::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(0.4),
                        &TestWifiPhyReceptionTraceHelper::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 3: PPDU Reception with Sufficient RSSI/SNR With NO Frames Addressed to Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;
    // A-MPDU 1
    Simulator::Schedule(Seconds(0.5),
                        &TestWifiPhyReceptionTraceHelper::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        wrongReceiver, // One MPDU addressed to
                        wrongReceiver, // One MPDU addressed to
                        m_txA);

    Simulator::Schedule(Seconds(0.59),
                        &TestWifiPhyReceptionTraceHelper::CheckRecords,
                        this,
                        2); // TotalRecords

    Simulator::Schedule(Seconds(0.6),
                        &TestWifiPhyReceptionTraceHelper::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(0.6),
                        &TestWifiPhyReceptionTraceHelper::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 4: PPDU Reception with Insufficient RSSI/SNR With NO Frames Addressed to Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -83;
    // A-MPDU 1
    Simulator::Schedule(Seconds(0.7),
                        &TestWifiPhyReceptionTraceHelper::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        wrongReceiver, // One MPDU addressed to
                        wrongReceiver, // One MPDU addressed to
                        m_txA);

    Simulator::Schedule(Seconds(0.79),
                        &TestWifiPhyReceptionTraceHelper::CheckRecords,
                        this,
                        2); // TotalRecords

    Simulator::Schedule(Seconds(0.8),
                        &TestWifiPhyReceptionTraceHelper::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(0.8),
                        &TestWifiPhyReceptionTraceHelper::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 5: PPDU Overlapping Reception with sufficient RSSI/SNR With ALL Frames Addressed to
    // Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 2;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 2;
    expectedStats.m_numOverlappingPpdu = 2;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;
    // A-MPDU 1
    Simulator::Schedule(Seconds(0.9),
                        &TestWifiPhyReceptionTraceHelper::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txA);
    // A-MPDU 2
    Simulator::Schedule(Seconds(0.9),
                        &TestWifiPhyReceptionTraceHelper::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txB);

    Simulator::Schedule(Seconds(0.99),
                        &TestWifiPhyReceptionTraceHelper::CheckRecords,
                        this,
                        4); // TotalRecords

    Simulator::Schedule(Seconds(1),
                        &TestWifiPhyReceptionTraceHelper::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(1),
                        &TestWifiPhyReceptionTraceHelper::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 6: PPDU Overlapping Reception with sufficient RSSI/SNR With SOME Frames Addressed to
    // Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 1;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 1;
    expectedStats.m_numOverlappingPpdu = 1;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;
    // A-MPDU 1
    Simulator::Schedule(Seconds(1.1),
                        &TestWifiPhyReceptionTraceHelper::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txA);
    // A-MPDU 2
    Simulator::Schedule(Seconds(1.1),
                        &TestWifiPhyReceptionTraceHelper::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        wrongReceiver, // One MPDU addressed to
                        m_txB);

    Simulator::Schedule(Seconds(1.19),
                        &TestWifiPhyReceptionTraceHelper::CheckRecords,
                        this,
                        4); // TotalRecords

    Simulator::Schedule(Seconds(1.2),
                        &TestWifiPhyReceptionTraceHelper::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(1.2),
                        &TestWifiPhyReceptionTraceHelper::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // Stop Statistics Collection Period Since following testcases evaluate the Start and Stop
    // methods
    m_receptionTraceHelper.Stop(Seconds(1.21));

    // CASE 7: Execution of "Start()" Before Signal Injection
    expectedStats.m_numPpduSuccess = 1;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 1;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 1;
    rxPowerDbm = -80;
    m_receptionTraceHelper.Start(Seconds(1.29));

    // A-MPDU 1
    Simulator::Schedule(Seconds(1.3),
                        &TestWifiPhyReceptionTraceHelper::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txA);

    Simulator::Schedule(Seconds(1.39),
                        &TestWifiPhyReceptionTraceHelper::CheckRecords,
                        this,
                        2); // TotalRecords

    Simulator::Schedule(Seconds(1.4),
                        &TestWifiPhyReceptionTraceHelper::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(1.4),
                        &TestWifiPhyReceptionTraceHelper::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    m_receptionTraceHelper.Stop(Seconds(1.4));

    // CASE 8: Activation of "Start()" Followed by "Stop()" Before Signal Injection
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;

    m_receptionTraceHelper.Start(Seconds(1.41));

    m_receptionTraceHelper.Stop(Seconds(1.42));

    // A-MPDU 1
    Simulator::Schedule(Seconds(1.45),
                        &TestWifiPhyReceptionTraceHelper::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txA);

    Simulator::Schedule(Seconds(1.549),
                        &TestWifiPhyReceptionTraceHelper::CheckRecords,
                        this,
                        0); // TotalRecords

    Simulator::Schedule(Seconds(1.55),
                        &TestWifiPhyReceptionTraceHelper::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(1.55),
                        &TestWifiPhyReceptionTraceHelper::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 9: "Start()" Method Initiated During Ongoing PPDU Reception
    expectedStats.m_numPpduSuccess = 1;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 1;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 1;
    rxPowerDbm = -80;

    // A-MPDU 1
    Simulator::Schedule(Seconds(1.6),
                        &TestWifiPhyReceptionTraceHelper::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txA);

    m_receptionTraceHelper.Start(Seconds(1.6) + MicroSeconds(10));

    Simulator::Schedule(Seconds(1.69),
                        &TestWifiPhyReceptionTraceHelper::CheckRecords,
                        this,
                        2); // TotalRecords

    Simulator::Schedule(Seconds(1.7),
                        &TestWifiPhyReceptionTraceHelper::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(1.7),
                        &TestWifiPhyReceptionTraceHelper::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    m_receptionTraceHelper.Stop(Seconds(1.7));

    // CASE 10: Execution of "Stop()" During Ongoing PPDU Reception
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;

    m_receptionTraceHelper.Start(Seconds(1.79));

    // A-MPDU 1
    Simulator::Schedule(Seconds(1.8),
                        &TestWifiPhyReceptionTraceHelper::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txA);

    m_receptionTraceHelper.Stop(Seconds(1.8) + MicroSeconds(10));

    Simulator::Schedule(Seconds(1.89),
                        &TestWifiPhyReceptionTraceHelper::CheckRecords,
                        this,
                        0); // TotalRecords

    Simulator::Schedule(Seconds(1.9),
                        &TestWifiPhyReceptionTraceHelper::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(1.9),
                        &TestWifiPhyReceptionTraceHelper::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    Simulator::Run();
    Simulator::Destroy();
}

/**
 * \ingroup wifi-test
 * \brief Implements a test case to evaluate the reception process of WiFi Physical Layer (PHY)
 * frames (PPDU) containing multiple MAC Protocol Data Units (MPDUs) in Multi-Link Operation (MLO)
 * contexts.
 *
 * This class extends the TestCase class to simulate and analyze the reception of PPDUs containing
 * either one or two MPDUs in MLO setups. It specifically assesses the WifiPhyReceptionTraceHelper
 * ability to manage MLO by handling multiple MPDUs addressed to specific receivers across different
 * links, measuring success and failure rates. The simulation setup includes configuring transmit
 * and receive power levels and provides functionality to check statistics related to PPDU and MPDU
 * reception success and failure, as well overlaps and non-overlaps in reception
 * events.
 */
class TestWifiPhyReceptionTraceHelperMloStr : public TestCase
{
  public:
    /**
     * Constructs a TestWifiPhyReceptionTraceHelperMloStr instance for MLO reception testing.
     */
    TestWifiPhyReceptionTraceHelperMloStr();

  private:
    void DoSetup() override;
    void DoRun() override;

    void DoTeardown() override;

    /**
     * Sends a PPDU containing two MPDUs addressed to specific receivers, simulating an MLO
     * scenario.
     * \param rxPowerDbm The transmit power in dBm.
     * \param add1 The MAC address of the first receiver.
     * \param add2 The MAC address of the second receiver.
     * \param tx_phy The transmitting PHY object for MLO.
     */
    void SendPpduWithTwoMpdus(double rxPowerDbm,
                              Mac48Address add1,
                              Mac48Address add2,
                              Ptr<ns3::SpectrumWifiPhy> tx_phy);

    /**
     * Sends a PPDU containing one MPDU addressed to a specific receiver, within an MLO setup.
     * \param rxPowerDbm The transmit power in dBm.
     * \param add1 The MAC address of the receiver.
     * \param tx_phy The transmitting PHY object for MLO.
     */
    void SendPpduWithOneMpdu(double rxPowerDbm,
                             Mac48Address add1,
                             Ptr<ns3::SpectrumWifiPhy> tx_phy);

    /**
     * Checks the statistics of PPDU and MPDU reception success and failure.
     * \param expectedStats The expected counts for PPDU and MPDU reception.
     * @param nodeId The node ID for which to check the received stats.
     */
    void CheckStats(WifiPhyTraceStatistics expectedStats, uint32_t nodeId);

    /**
     * Checks the statistics of PPDU and MPDU reception success and failure.
     * \param expectedStats The expected counts for PPDU and MPDU reception.
     * @param nodeId The node ID for which to check the received stats.
     * @param deviceId The device ID for which to check the received stats.
     */
    void CheckStats(WifiPhyTraceStatistics expectedStats, uint32_t nodeId, uint32_t deviceId);

    /**
     * Checks the statistics of PPDU and MPDU reception success and failure.
     * \param expectedStats The expected counts for PPDU and MPDU reception.
     * @param nodeId The node ID for which to check the received stats.
     * @param deviceId The device ID for which to check the received stats.
     * @param linkId The link ID for which to check the received stats.
     */
    void CheckStats(WifiPhyTraceStatistics expectedStats,
                    uint32_t nodeId,
                    uint32_t deviceId,
                    uint32_t linkId);

    /**
     * Checks the statistics of PPDU and MPDU reception success and failure in MLO scenarios.
     * \param expectedPpduSuccess The expected number of successful PPDU receptions.
     * \param expectedPpduFailure The expected number of failed PPDU receptions.
     * \param expectedMpduSuccess The expected number of successful MPDU receptions within PPDUs.
     * \param expectedMpduFailure The expected number of failed MPDU receptions within PPDUs.
     * \param expectedOverlaps The expected number of overlapping reception events.
     * \param expectedNonOverlaps The expected number of non-overlapping reception events.
     */
    void CheckAllStats(uint64_t expectedPpduSuccess,
                       uint64_t expectedPpduFailure,
                       uint64_t expectedMpduSuccess,
                       uint64_t expectedMpduFailure,
                       uint64_t expectedOverlaps,
                       uint64_t expectedNonOverlaps);

    /**
     * Checks the statistics of PPDU and MPDU reception success and failure.
     * \param expectedRecordCount The expected number of records.
     */
    void CheckRecords(uint64_t expectedRecordCount);

    Mac48Address wrongReceiver =
        Mac48Address("00:00:00:00:00:01"); ///< The MAC address representing an incorrect receiver,
                                           ///< used for testing in MLO.
    Mac48Address correctReceiver =
        Mac48Address("00:00:00:00:00:03"); ///< The MAC address representing the correct receiver,
                                           ///< used for testing in MLO.

    std::map<ns3::Mac48Address, uint32_t> MacToNodeId = {
        {Mac48Address("00:00:00:00:00:04"), 0},
        {Mac48Address("00:00:00:00:00:05"), 1},
        {correctReceiver, 2},
        {wrongReceiver, 3}}; ///< Maps MAC addresses to node IDs for MLO test configuration. This is
                             ///< done since there is no MAC layer configured and therefore the
                             ///< helper cannot obtain the MAC addresses automatically.

    NodeContainer wifiNodes;              ///< All wifi nodes
    Ptr<SpectrumWifiPhy> m_tx0A{nullptr}; ///< The transmit function for node 0, link A.
    Ptr<SpectrumWifiPhy> m_tx0B{nullptr}; ///< The transmit function for node 0, link B.
    Ptr<SpectrumWifiPhy> m_tx1A{nullptr}; ///< The transmit function for node 1, link A.
    Ptr<SpectrumWifiPhy> m_tx1B{nullptr}; ///< The transmit function for node 1, link B.
    Ptr<SpectrumWifiPhy> m_rxA{nullptr};  ///< The receive function for node 2, link A.
    Ptr<SpectrumWifiPhy> m_rxB{nullptr};  ///< The receive function for node 2, link B.

    WifiPhyReceptionTraceHelper m_receptionTraceHelper; ///< The helper being tested for tracking
                                                        ///< PHY reception events in MLO scenarios.
};

TestWifiPhyReceptionTraceHelperMloStr::TestWifiPhyReceptionTraceHelperMloStr()
    : TestCase("Test for correct MLO operation")
{
}

void
TestWifiPhyReceptionTraceHelperMloStr::DoSetup()
{
    double txPower = 20;
    auto ehtConfiguration = CreateObject<EhtConfiguration>();

    Ptr<Node> nodeA = CreateObject<Node>();
    Ptr<WifiNetDevice> devA = CreateObject<WifiNetDevice>();
    devA->SetStandard(WIFI_STANDARD_80211be);
    devA->SetEhtConfiguration(ehtConfiguration);

    m_tx0A = CreateObject<SpectrumWifiPhy>();
    m_tx0A->SetDevice(devA);
    m_tx0A->SetTxPowerStart(txPower);
    m_tx0A->SetTxPowerEnd(txPower);

    m_tx0B = CreateObject<SpectrumWifiPhy>();
    m_tx0B->SetDevice(devA);
    m_tx0B->SetTxPowerStart(txPower);
    m_tx0B->SetTxPowerEnd(txPower);

    Ptr<Node> nodeB = CreateObject<Node>();
    Ptr<WifiNetDevice> devB = CreateObject<WifiNetDevice>();
    devB->SetStandard(WIFI_STANDARD_80211be);
    devB->SetEhtConfiguration(ehtConfiguration);

    m_tx1A = CreateObject<SpectrumWifiPhy>();
    m_tx1A->SetDevice(devB);
    m_tx1A->SetTxPowerStart(txPower);
    m_tx1A->SetTxPowerEnd(txPower);

    m_tx1B = CreateObject<SpectrumWifiPhy>();
    m_tx1B->SetDevice(devB);
    m_tx1B->SetTxPowerStart(txPower);
    m_tx1B->SetTxPowerEnd(txPower);

    Ptr<Node> nodeRx = CreateObject<Node>();
    Ptr<WifiNetDevice> devRx = CreateObject<WifiNetDevice>();
    devRx->SetStandard(WIFI_STANDARD_80211be);
    devRx->SetEhtConfiguration(ehtConfiguration);
    m_rxA = CreateObject<SpectrumWifiPhy>();
    m_rxA->SetDevice(devRx);
    m_rxB = CreateObject<SpectrumWifiPhy>();
    m_rxB->SetDevice(devRx);

    Ptr<InterferenceHelper> interferenceTx0A = CreateObject<InterferenceHelper>();
    m_tx0A->SetInterferenceHelper(interferenceTx0A);
    Ptr<ErrorRateModel> errorTx0A = CreateObject<NistErrorRateModel>();
    m_tx0A->SetErrorRateModel(errorTx0A);

    Ptr<InterferenceHelper> interferenceTx0B = CreateObject<InterferenceHelper>();
    m_tx0B->SetInterferenceHelper(interferenceTx0B);
    Ptr<ErrorRateModel> errorTx0B = CreateObject<NistErrorRateModel>();
    m_tx0B->SetErrorRateModel(errorTx0B);

    Ptr<InterferenceHelper> interferenceTx1A = CreateObject<InterferenceHelper>();
    m_tx1A->SetInterferenceHelper(interferenceTx1A);
    Ptr<ErrorRateModel> errorTx1A = CreateObject<NistErrorRateModel>();
    m_tx1A->SetErrorRateModel(errorTx1A);

    Ptr<InterferenceHelper> interferenceTx1B = CreateObject<InterferenceHelper>();
    m_tx1B->SetInterferenceHelper(interferenceTx1B);
    Ptr<ErrorRateModel> errorTx1B = CreateObject<NistErrorRateModel>();
    m_tx1B->SetErrorRateModel(errorTx1B);

    Ptr<InterferenceHelper> interferenceRxA = CreateObject<InterferenceHelper>();
    m_rxA->SetInterferenceHelper(interferenceRxA);
    Ptr<ErrorRateModel> errorRxA = CreateObject<NistErrorRateModel>();
    m_rxA->SetErrorRateModel(errorRxA);

    Ptr<InterferenceHelper> interferenceRxB = CreateObject<InterferenceHelper>();
    m_rxB->SetInterferenceHelper(interferenceRxB);
    Ptr<ErrorRateModel> errorRxB = CreateObject<NistErrorRateModel>();
    m_rxB->SetErrorRateModel(errorRxB);

    Ptr<MultiModelSpectrumChannel> spectrumChannelA = CreateObject<MultiModelSpectrumChannel>();
    Ptr<MultiModelSpectrumChannel> spectrumChannelB = CreateObject<MultiModelSpectrumChannel>();

    m_tx0A->SetOperatingChannel(WifiPhy::ChannelTuple{2, 0, WIFI_PHY_BAND_2_4GHZ, 0});
    m_tx0B->SetOperatingChannel(WifiPhy::ChannelTuple{36, 20, WIFI_PHY_BAND_5GHZ, 0});

    m_tx1A->SetOperatingChannel(WifiPhy::ChannelTuple{2, 0, WIFI_PHY_BAND_2_4GHZ, 0});
    m_tx1B->SetOperatingChannel(WifiPhy::ChannelTuple{36, 20, WIFI_PHY_BAND_5GHZ, 0});

    m_rxA->SetOperatingChannel(WifiPhy::ChannelTuple{2, 0, WIFI_PHY_BAND_2_4GHZ, 0});
    m_rxB->SetOperatingChannel(WifiPhy::ChannelTuple{36, 20, WIFI_PHY_BAND_5GHZ, 0});

    m_tx0A->AddChannel(spectrumChannelA, WIFI_SPECTRUM_2_4_GHZ);
    m_tx0B->AddChannel(spectrumChannelB, WIFI_SPECTRUM_5_GHZ);

    m_tx1A->AddChannel(spectrumChannelA, WIFI_SPECTRUM_2_4_GHZ);
    m_tx1B->AddChannel(spectrumChannelB, WIFI_SPECTRUM_5_GHZ);

    m_rxA->AddChannel(spectrumChannelA, WIFI_SPECTRUM_2_4_GHZ);
    m_rxB->AddChannel(spectrumChannelB, WIFI_SPECTRUM_5_GHZ);

    m_tx0A->ConfigureStandard(WIFI_STANDARD_80211be);
    m_tx0B->ConfigureStandard(WIFI_STANDARD_80211be);

    m_tx1A->ConfigureStandard(WIFI_STANDARD_80211be);
    m_tx1B->ConfigureStandard(WIFI_STANDARD_80211be);

    m_rxA->ConfigureStandard(WIFI_STANDARD_80211be);
    m_rxB->ConfigureStandard(WIFI_STANDARD_80211be);

    std::vector<Ptr<WifiPhy>> phys0;
    phys0.emplace_back(m_tx0A);
    phys0.emplace_back(m_tx0B);

    std::vector<Ptr<WifiPhy>> phys1;
    phys1.emplace_back(m_tx1A);
    phys1.emplace_back(m_tx1B);

    std::vector<Ptr<WifiPhy>> physRx;
    physRx.emplace_back(m_rxA);
    physRx.emplace_back(m_rxB);

    devA->SetPhys(phys0);
    nodeA->AddDevice(devA);

    devB->SetPhys(phys1);
    nodeB->AddDevice(devB);

    devRx->SetPhys(physRx);
    nodeRx->AddDevice(devRx);

    wifiNodes.Add(nodeA);
    wifiNodes.Add(nodeB);
    wifiNodes.Add(nodeRx);

    m_receptionTraceHelper.Enable(wifiNodes, MacToNodeId);

    Ptr<ThresholdPreambleDetectionModel> preambleDetectionModel =
        CreateObject<ThresholdPreambleDetectionModel>();
    preambleDetectionModel->SetAttribute("Threshold", DoubleValue(4));
    preambleDetectionModel->SetAttribute("MinimumRssi", DoubleValue(-82));
    m_rxA->SetPreambleDetectionModel(preambleDetectionModel);
    m_rxB->SetPreambleDetectionModel(preambleDetectionModel);
}

void
TestWifiPhyReceptionTraceHelperMloStr::DoTeardown()
{
    m_tx0A->Dispose();
    m_tx0B->Dispose();
    m_tx1A->Dispose();
    m_tx1B->Dispose();
    m_rxA->Dispose();
    m_rxB->Dispose();
}

void
TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithTwoMpdus(double rxPowerDbm,
                                                            Mac48Address receiver1,
                                                            Mac48Address receiver2,
                                                            Ptr<ns3::SpectrumWifiPhy> tx_phy)
{
    double txPower = rxPowerDbm;
    tx_phy->SetTxPowerStart(txPower);
    tx_phy->SetTxPowerEnd(txPower);

    WifiTxVector txVector =
        WifiTxVector(HePhy::GetHeMcs0(), 0, WIFI_PREAMBLE_HE_SU, 800, 1, 1, 0, 20, true);

    std::vector<Ptr<WifiMpdu>> mpduList;

    WifiMacHeader hdr1;
    hdr1.SetType(WIFI_MAC_QOSDATA);
    hdr1.SetQosTid(0);
    hdr1.SetAddr1(receiver1); // Changing the expected receiver
    Ptr<Packet> p1 = Create<Packet>(750);
    mpduList.emplace_back(Create<WifiMpdu>(p1, hdr1));

    WifiMacHeader hdr2;
    hdr2.SetType(WIFI_MAC_QOSDATA);
    hdr2.SetQosTid(0);
    hdr2.SetAddr1(receiver2); // Changing the expected receiver
    Ptr<Packet> p2 = Create<Packet>(750);
    mpduList.emplace_back(Create<WifiMpdu>(p2, hdr2));

    Ptr<WifiPsdu> psdu = Create<WifiPsdu>(mpduList);

    tx_phy->Send(psdu, txVector);
}

void
TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithOneMpdu(double rxPowerDbm,
                                                           Mac48Address receiver1,
                                                           Ptr<ns3::SpectrumWifiPhy> tx_phy)
{
    double txPower = rxPowerDbm;
    tx_phy->SetTxPowerStart(txPower);
    tx_phy->SetTxPowerEnd(txPower);

    WifiTxVector txVector =
        WifiTxVector(HePhy::GetHeMcs0(),
                     0,
                     WIFI_PREAMBLE_HE_SU,
                     800,
                     1,
                     1,
                     0,
                     20,
                     true); // for some reason needs to be set to true even though only one MPDU

    std::vector<Ptr<WifiMpdu>> mpduList;

    WifiMacHeader hdr1;
    hdr1.SetType(WIFI_MAC_QOSDATA);
    hdr1.SetQosTid(0);
    hdr1.SetAddr1(receiver1); // Changing the expected receiver
    Ptr<Packet> p1 = Create<Packet>(750);
    mpduList.emplace_back(Create<WifiMpdu>(p1, hdr1));

    Ptr<WifiPsdu> psdu = Create<WifiPsdu>(mpduList);
    tx_phy->Send(psdu, txVector);
}

void
TestWifiPhyReceptionTraceHelperMloStr::CheckStats(WifiPhyTraceStatistics expectedStats,
                                                  uint32_t nodeId)
{
    WifiPhyTraceStatistics stats;
    for (uint32_t i = 0; i < wifiNodes.Get(nodeId)->GetNDevices(); i++)
    {
        for (uint32_t j = 0;
             j < DynamicCast<WifiNetDevice>(wifiNodes.Get(nodeId)->GetDevice(i))->GetNPhys();
             j++)
        {
            stats = stats + m_receptionTraceHelper.GetStatistics(nodeId, i, j);
        }
    }

    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduSuccess,
                          expectedStats.m_numPpduSuccess,
                          "Didn't receive right number of successful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduFailed,
                          expectedStats.m_numPpduFailed,
                          "Didn't receive right number of unsuccessful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduSuccess,
                          expectedStats.m_numMpduSuccess,
                          "Didn't receive right number of successful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduFailed,
                          expectedStats.m_numMpduFailed,
                          "Didn't receive right number of unsuccessful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numOverlappingPpdu,
                          expectedStats.m_numOverlappingPpdu,
                          "Didn't receive right number of overlapping PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numNonOverlappingPpdu,
                          expectedStats.m_numNonOverlappingPpdu,
                          "Didn't receive right number of nonoverlapping PPDUs");
}

void
TestWifiPhyReceptionTraceHelperMloStr::CheckStats(WifiPhyTraceStatistics expectedStats,
                                                  uint32_t nodeId,
                                                  uint32_t deviceId)
{
    WifiPhyTraceStatistics stats;

    for (uint32_t i = 0;
         i < DynamicCast<WifiNetDevice>(wifiNodes.Get(nodeId)->GetDevice(deviceId))->GetNPhys();
         i++)
    {
        stats = stats + m_receptionTraceHelper.GetStatistics(nodeId, deviceId, i);
    }

    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduSuccess,
                          expectedStats.m_numPpduSuccess,
                          "Didn't receive right number of successful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduFailed,
                          expectedStats.m_numPpduFailed,
                          "Didn't receive right number of unsuccessful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduSuccess,
                          expectedStats.m_numMpduSuccess,
                          "Didn't receive right number of successful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduFailed,
                          expectedStats.m_numMpduFailed,
                          "Didn't receive right number of unsuccessful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numOverlappingPpdu,
                          expectedStats.m_numOverlappingPpdu,
                          "Didn't receive right number of overlapping PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numNonOverlappingPpdu,
                          expectedStats.m_numNonOverlappingPpdu,
                          "Didn't receive right number of nonoverlapping PPDUs");
}

void
TestWifiPhyReceptionTraceHelperMloStr::CheckStats(WifiPhyTraceStatistics expectedStats,
                                                  uint32_t nodeId,
                                                  uint32_t deviceId,
                                                  uint32_t linkId)
{
    WifiPhyTraceStatistics stats = m_receptionTraceHelper.GetStatistics(nodeId, deviceId, linkId);

    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduSuccess,
                          expectedStats.m_numPpduSuccess,
                          "Didn't receive right number of successful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduFailed,
                          expectedStats.m_numPpduFailed,
                          "Didn't receive right number of unsuccessful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduSuccess,
                          expectedStats.m_numMpduSuccess,
                          "Didn't receive right number of successful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduFailed,
                          expectedStats.m_numMpduFailed,
                          "Didn't receive right number of unsuccessful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numOverlappingPpdu,
                          expectedStats.m_numOverlappingPpdu,
                          "Didn't receive right number of overlapping PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numNonOverlappingPpdu,
                          expectedStats.m_numNonOverlappingPpdu,
                          "Didn't receive right number of nonoverlapping PPDUs");
}

void
TestWifiPhyReceptionTraceHelperMloStr::CheckAllStats(uint64_t expectedPpduSuccess,
                                                     uint64_t expectedPpduFailure,
                                                     uint64_t expectedMpduSuccess,
                                                     uint64_t expectedMpduFailure,
                                                     uint64_t expectedOverlaps,
                                                     uint64_t expectedNonOverlaps)
{
    WifiPhyTraceStatistics stats = m_receptionTraceHelper.GetStatistics();

    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduSuccess,
                          expectedPpduSuccess,
                          "Didn't receive right number of successful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduFailed,
                          expectedPpduFailure,
                          "Didn't receive right number of unsuccessful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduSuccess,
                          expectedMpduSuccess,
                          "Didn't receive right number of successful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduFailed,
                          expectedMpduFailure,
                          "Didn't receive right number of unsuccessful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numOverlappingPpdu,
                          expectedOverlaps,
                          "Didn't receive right number of overlapping PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numNonOverlappingPpdu,
                          expectedNonOverlaps,
                          "Didn't receive right number of nonoverlapping PPDUs");

    m_receptionTraceHelper.Reset();
}

void
TestWifiPhyReceptionTraceHelperMloStr::CheckRecords(uint64_t expectedRecordCount)
{
    auto records = m_receptionTraceHelper.GetPpduReceptionRecords();
    NS_TEST_ASSERT_MSG_EQ(records.size(),
                          expectedRecordCount,
                          "Didn't produce the right number of Records");
}

void
TestWifiPhyReceptionTraceHelperMloStr::DoRun()
{
    RngSeedManager::SetSeed(1);
    RngSeedManager::SetRun(2);
    int64_t streamNumber = 1;
    double rxPowerDbm = -80;
    streamNumber += m_tx0A->AssignStreams(streamNumber);
    streamNumber += m_tx0B->AssignStreams(streamNumber);
    streamNumber += m_tx1A->AssignStreams(streamNumber);
    streamNumber += m_tx1B->AssignStreams(streamNumber);
    streamNumber += m_rxA->AssignStreams(streamNumber);
    streamNumber += m_rxB->AssignStreams(streamNumber);
    WifiPhyTraceStatistics expectedStats;

    m_receptionTraceHelper.Start(Seconds(0.01));

    // CASE 1: PPDU Reception with Sufficient RSSI With SOME Frames Addressed to Receiver
    expectedStats.m_numPpduSuccess = 2;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 2;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 2;

    // A-MPDU 1
    Simulator::Schedule(Seconds(0.1),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        wrongReceiver,   // One MPDU addressed to
                        m_tx0A);

    Simulator::Schedule(Seconds(0.1),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        wrongReceiver,   // One MPDU addressed to
                        m_tx0B);

    Simulator::Schedule(Seconds(0.19),
                        &TestWifiPhyReceptionTraceHelperMloStr::CheckRecords,
                        this,
                        4); // Total Records

    Simulator::Schedule(
        Seconds(0.2),
        static_cast<void (TestWifiPhyReceptionTraceHelperMloStr::*)(WifiPhyTraceStatistics,
                                                                    uint32_t)>(
            &TestWifiPhyReceptionTraceHelperMloStr::CheckStats),
        this,
        expectedStats,
        wifiNodes.Get(2)->GetId());

    Simulator::Schedule(Seconds(0.2),
                        &TestWifiPhyReceptionTraceHelperMloStr::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 2: PPDU Reception with Insufficient RSSI With SOME Frames Addressed to Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 2;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 2;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 2;
    rxPowerDbm = -83;
    // A-MPDU 1
    Simulator::Schedule(Seconds(0.3),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        wrongReceiver,   // One MPDU addressed to
                        m_tx0A);

    Simulator::Schedule(Seconds(0.3),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        wrongReceiver,   // One MPDU addressed to
                        m_tx0B);

    Simulator::Schedule(Seconds(0.39),
                        &TestWifiPhyReceptionTraceHelperMloStr::CheckRecords,
                        this,
                        4); // TotalRecords

    Simulator::Schedule(
        Seconds(0.4),
        static_cast<void (TestWifiPhyReceptionTraceHelperMloStr::*)(WifiPhyTraceStatistics,
                                                                    uint32_t)>(
            &TestWifiPhyReceptionTraceHelperMloStr::CheckStats),
        this,
        expectedStats,
        wifiNodes.Get(2)->GetId());

    Simulator::Schedule(Seconds(0.4),
                        &TestWifiPhyReceptionTraceHelperMloStr::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 3: PPDU Reception with Sufficient RSSI/SNR With NO Frames Addressed to Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;
    // A-MPDU 1
    Simulator::Schedule(Seconds(0.5),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        wrongReceiver, // One MPDU addressed to
                        wrongReceiver, // One MPDU addressed to
                        m_tx0A);

    // A-MPDU 1
    Simulator::Schedule(Seconds(0.5),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        wrongReceiver, // One MPDU addressed to
                        wrongReceiver, // One MPDU addressed to
                        m_tx0B);

    Simulator::Schedule(Seconds(0.59),
                        &TestWifiPhyReceptionTraceHelperMloStr::CheckRecords,
                        this,
                        4); // TotalRecords

    Simulator::Schedule(
        Seconds(0.6),
        static_cast<void (TestWifiPhyReceptionTraceHelperMloStr::*)(WifiPhyTraceStatistics,
                                                                    uint32_t)>(
            &TestWifiPhyReceptionTraceHelperMloStr::CheckStats),
        this,
        expectedStats,
        wifiNodes.Get(2)->GetId());

    Simulator::Schedule(Seconds(0.6),
                        &TestWifiPhyReceptionTraceHelperMloStr::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 4: PPDU Reception with Insufficient RSSI/SNR With NO Frames Addressed to Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -83;
    // A-MPDU 1
    Simulator::Schedule(Seconds(0.7),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        wrongReceiver, // One MPDU addressed to
                        wrongReceiver, // One MPDU addressed to
                        m_tx0A);

    // A-MPDU 1
    Simulator::Schedule(Seconds(0.7),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        wrongReceiver, // One MPDU addressed to
                        wrongReceiver, // One MPDU addressed to
                        m_tx0B);

    Simulator::Schedule(Seconds(0.79),
                        &TestWifiPhyReceptionTraceHelperMloStr::CheckRecords,
                        this,
                        4); // TotalRecords

    Simulator::Schedule(
        Seconds(0.8),
        static_cast<void (TestWifiPhyReceptionTraceHelperMloStr::*)(WifiPhyTraceStatistics,
                                                                    uint32_t)>(
            &TestWifiPhyReceptionTraceHelperMloStr::CheckStats),
        this,
        expectedStats,
        wifiNodes.Get(2)->GetId());

    Simulator::Schedule(Seconds(0.8),
                        &TestWifiPhyReceptionTraceHelperMloStr::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 5: PPDU Overlapping Reception with sufficient RSSI/SNR With ALL Frames Addressed to
    // Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 4;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 4;
    expectedStats.m_numOverlappingPpdu = 4;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;
    // A-MPDU 1
    Simulator::Schedule(Seconds(0.9),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_tx0A);
    // A-MPDU 2
    Simulator::Schedule(Seconds(0.9),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_tx1A);

    // A-MPDU 1
    Simulator::Schedule(Seconds(0.9),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_tx0B);
    // A-MPDU 2
    Simulator::Schedule(Seconds(0.9),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_tx1B);

    Simulator::Schedule(Seconds(0.99),
                        &TestWifiPhyReceptionTraceHelperMloStr::CheckRecords,
                        this,
                        8); // TotalRecords

    Simulator::Schedule(
        Seconds(1),
        static_cast<void (TestWifiPhyReceptionTraceHelperMloStr::*)(WifiPhyTraceStatistics,
                                                                    uint32_t)>(
            &TestWifiPhyReceptionTraceHelperMloStr::CheckStats),
        this,
        expectedStats,
        wifiNodes.Get(2)->GetId());

    Simulator::Schedule(Seconds(1),
                        &TestWifiPhyReceptionTraceHelperMloStr::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 6: PPDU Overlapping Reception with sufficient RSSI/SNR With SOME Frames Addressed to
    // Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 2;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 2;
    expectedStats.m_numOverlappingPpdu = 2;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;
    // A-MPDU 1
    Simulator::Schedule(Seconds(1.1),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_tx0A);
    // A-MPDU 2
    Simulator::Schedule(Seconds(1.1),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        wrongReceiver, // One MPDU addressed to
                        m_tx1A);

    // A-MPDU 1
    Simulator::Schedule(Seconds(1.1),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_tx0B);
    // A-MPDU 2
    Simulator::Schedule(Seconds(1.1),
                        &TestWifiPhyReceptionTraceHelperMloStr::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        wrongReceiver, // One MPDU addressed to
                        m_tx1B);

    Simulator::Schedule(Seconds(1.19),
                        &TestWifiPhyReceptionTraceHelperMloStr::CheckRecords,
                        this,
                        8); // TotalRecords

    Simulator::Schedule(
        Seconds(1.2),
        static_cast<void (TestWifiPhyReceptionTraceHelperMloStr::*)(WifiPhyTraceStatistics,
                                                                    uint32_t)>(
            &TestWifiPhyReceptionTraceHelperMloStr::CheckStats),
        this,
        expectedStats,
        wifiNodes.Get(2)->GetId());

    Simulator::Schedule(Seconds(1.2),
                        &TestWifiPhyReceptionTraceHelperMloStr::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    m_receptionTraceHelper.Stop(Seconds(1.21));

    Simulator::Run();
    Simulator::Destroy();
}

/**
 * \ingroup wifi-test
 * \brief Implements a test case to evaluate the reception process of WiFi Physical Layer (PHY)
 * frames (PPDU) with multiple MAC Protocol Data Units (MPDUs) when using YansWifiPhy.
 *
 * This class extends the TestCase class to simulate and analyze the reception of PPDUs containing
 * either one or two MPDUs. It specifically tests the PHY layer's capability to handle multiple
 * MPDUs addressed to specific receivers, measuring success and failure rates. The simulation setup
 * includes configuring transmit and receive power levels, and the class provides functionality to
 * check statistics related to PPDU and MPDU reception success and failure, as well as overlap
 * handling.
 */
class TestWifiPhyReceptionTraceHelperYans : public TestCase
{
  public:
    /**
     * Constructs a TestWifiPhyReceptionTraceHelperYans instance for testing the trace helper with
     * Yans.
     */
    TestWifiPhyReceptionTraceHelperYans();

  private:
    void DoSetup() override;
    void DoRun() override;

    void DoTeardown() override;

    /**
     * Sends a PPDU containing two MPDUs addressed to specific receivers.
     * \param rxPowerDbm The transmit power in dBm.
     * \param add1 The MAC address of the first receiver.
     * \param add2 The MAC address of the second receiver.
     * \param tx_phy The transmitting PHY object.
     */
    void SendPpduWithTwoMpdus(double rxPowerDbm,
                              Mac48Address add1,
                              Mac48Address add2,
                              Ptr<ns3::YansWifiPhy> tx_phy);

    /**
     * Sends a PPDU containing one MPDU addressed to a specific receiver.
     * \param rxPowerDbm The transmit power in dBm.
     * \param add1 The MAC address of the receiver.
     * \param tx_phy The transmitting PHY object.
     */
    void SendPpduWithOneMpdu(double rxPowerDbm, Mac48Address add1, Ptr<ns3::YansWifiPhy> tx_phy);

    /**
     * Checks the statistics of PPDU and MPDU reception success and failure.
     * \param expectedPpduSuccess The expected number of successful PPDU receptions.
     * \param expectedPpduFailure The expected number of failed PPDU receptions.
     * \param expectedMpduSuccess The expected number of successful MPDU receptions within PPDUs.
     * \param expectedMpduFailure The expected number of failed MPDU receptions within PPDUs.
     * \param expectedOverlaps The expected number of overlapping reception events.
     * \param expectedNonOverlaps The expected number of non-overlapping reception events.
     */
    void CheckAllStats(uint64_t expectedPpduSuccess,
                       uint64_t expectedPpduFailure,
                       uint64_t expectedMpduSuccess,
                       uint64_t expectedMpduFailure,
                       uint64_t expectedOverlaps,
                       uint64_t expectedNonOverlaps);

    /**
     * Checks the statistics of PPDU and MPDU reception success and failure.
     * \param expectedStats The expected counts for PPDU and MPDU reception.
     * @param nodeId The node ID for which to check the received stats.
     * @param deviceId The device ID for which to check the received stats.
     * @param linkId The link ID for which to check the received stats.
     */
    void CheckStats(WifiPhyTraceStatistics expectedStats,
                    uint32_t nodeId,
                    uint32_t deviceId,
                    uint32_t linkId);

    /**
     * Checks the statistics of PPDU and MPDU reception success and failure.
     * \param expectedRecordCount The expected number of records.
     */
    void CheckRecords(uint64_t expectedRecordCount);

    Mac48Address wrongReceiver =
        Mac48Address("00:00:00:00:00:01"); ///< The MAC address representing an incorrect receiver,
                                           ///< used for testing.
    Mac48Address correctReceiver =
        Mac48Address("00:00:00:00:00:03"); ///< The MAC address representing the correct receiver,
                                           ///< used for testing.

    std::map<ns3::Mac48Address, uint32_t> MacToNodeId = {
        {Mac48Address("00:00:00:00:00:04"), 0},
        {Mac48Address("00:00:00:00:00:05"), 1},
        {correctReceiver, 2},
        {wrongReceiver, 3}}; ///< Maps MAC addresses to node IDs. This is done since there is no MAC
                             ///< layer configured and therefore the helper cannot obtain the MAC
                             ///< addresses automatically.

    Ptr<Node> nodeRx;                ///< The receiving node
    Ptr<YansWifiPhy> m_txA{nullptr}; ///< The transmit function for node A.
    Ptr<YansWifiPhy> m_txB{nullptr}; ///< The transmit function for node B.
    Ptr<YansWifiPhy> m_rx{nullptr};  ///< The receive function for testing.

    Ptr<FixedRssLossModel> propLoss; ///< The propagation loss model used to configure RSSI

    WifiPhyReceptionTraceHelper
        m_receptionTraceHelper; ///< The helper being tested for tracking PHY reception events.

    uint64_t m_uid{0}; //!< The unique identifier used for the PPDU in the test.
};

TestWifiPhyReceptionTraceHelperYans::TestWifiPhyReceptionTraceHelperYans()
    : TestCase("Test for correct operation when using Yans")
{
}

void
TestWifiPhyReceptionTraceHelperYans::DoSetup()
{
    double txPower = 20;

    Ptr<YansWifiChannel> yansChannel = CreateObject<YansWifiChannel>();
    Ptr<ConstantSpeedPropagationDelayModel> propDelay =
        CreateObject<ConstantSpeedPropagationDelayModel>();
    propLoss = CreateObject<FixedRssLossModel>();
    yansChannel->SetPropagationDelayModel(propDelay);
    yansChannel->SetPropagationLossModel(propLoss);

    Ptr<Node> nodeA = CreateObject<Node>();
    Ptr<WifiNetDevice> devA = CreateObject<WifiNetDevice>();
    m_txA = CreateObject<YansWifiPhy>();
    m_txA->SetDevice(devA);
    m_txA->SetTxPowerStart(txPower);
    m_txA->SetTxPowerEnd(txPower);

    Ptr<Node> nodeB = CreateObject<Node>();
    Ptr<WifiNetDevice> devB = CreateObject<WifiNetDevice>();
    m_txB = CreateObject<YansWifiPhy>();
    m_txB->SetDevice(devB);
    m_txB->SetTxPowerStart(txPower);
    m_txB->SetTxPowerEnd(txPower);

    nodeRx = CreateObject<Node>();
    Ptr<WifiNetDevice> devRx = CreateObject<WifiNetDevice>();
    m_rx = CreateObject<YansWifiPhy>();
    m_rx->SetDevice(devRx);

    Ptr<InterferenceHelper> interferenceTxA = CreateObject<InterferenceHelper>();
    m_txA->SetInterferenceHelper(interferenceTxA);
    Ptr<ErrorRateModel> errorTxA = CreateObject<NistErrorRateModel>();
    m_txA->SetErrorRateModel(errorTxA);

    Ptr<InterferenceHelper> interferenceTxB = CreateObject<InterferenceHelper>();
    m_txB->SetInterferenceHelper(interferenceTxB);
    Ptr<ErrorRateModel> errorTxB = CreateObject<NistErrorRateModel>();
    m_txB->SetErrorRateModel(errorTxB);

    Ptr<InterferenceHelper> interferenceRx = CreateObject<InterferenceHelper>();
    m_rx->SetInterferenceHelper(interferenceRx);
    Ptr<ErrorRateModel> errorRx = CreateObject<NistErrorRateModel>();
    m_rx->SetErrorRateModel(errorRx);

    m_txA->SetChannel(yansChannel);
    m_txB->SetChannel(yansChannel);
    m_rx->SetChannel(yansChannel);

    m_txA->ConfigureStandard(WIFI_STANDARD_80211ax);
    m_txB->ConfigureStandard(WIFI_STANDARD_80211ax);
    m_rx->ConfigureStandard(WIFI_STANDARD_80211ax);

    m_txA->SetOperatingChannel(WifiPhy::ChannelTuple{36, 20, WIFI_PHY_BAND_5GHZ, 0});
    m_txB->SetOperatingChannel(WifiPhy::ChannelTuple{36, 20, WIFI_PHY_BAND_5GHZ, 0});
    m_rx->SetOperatingChannel(WifiPhy::ChannelTuple{36, 20, WIFI_PHY_BAND_5GHZ, 0});

    devA->SetPhy(m_txA);
    nodeA->AddDevice(devA);
    devB->SetPhy(m_txB);
    nodeB->AddDevice(devB);
    devRx->SetPhy(m_rx);
    nodeRx->AddDevice(devRx);

    auto mobilityA = CreateObject<ConstantPositionMobilityModel>();
    mobilityA->SetPosition(Vector(0.0, 0.0, 0.0));
    nodeA->AggregateObject(mobilityA);

    auto mobilityB = CreateObject<ConstantPositionMobilityModel>();
    mobilityB->SetPosition(Vector(0.0, 0.0, 0.0));
    nodeB->AggregateObject(mobilityB);

    auto mobilityRx = CreateObject<ConstantPositionMobilityModel>();
    mobilityRx->SetPosition(Vector(0.0, 0.0, 0.0));
    nodeRx->AggregateObject(mobilityRx);

    NodeContainer nodes;
    nodes.Add(nodeA);
    nodes.Add(nodeB);
    nodes.Add(nodeRx);

    m_receptionTraceHelper.Enable(nodes, MacToNodeId);

    Ptr<ThresholdPreambleDetectionModel> preambleDetectionModel =
        CreateObject<ThresholdPreambleDetectionModel>();
    preambleDetectionModel->SetAttribute("Threshold", DoubleValue(4));
    preambleDetectionModel->SetAttribute("MinimumRssi", DoubleValue(-82));
    m_rx->SetPreambleDetectionModel(preambleDetectionModel);
}

void
TestWifiPhyReceptionTraceHelperYans::DoTeardown()
{
    m_txA->Dispose();
    m_txB->Dispose();
    m_rx->Dispose();
}

void
TestWifiPhyReceptionTraceHelperYans::SendPpduWithTwoMpdus(double rxPowerDbm,
                                                          Mac48Address receiver1,
                                                          Mac48Address receiver2,
                                                          Ptr<ns3::YansWifiPhy> tx_phy)
{
    propLoss->SetRss(rxPowerDbm);

    WifiTxVector txVector =
        WifiTxVector(HePhy::GetHeMcs0(), 0, WIFI_PREAMBLE_HE_SU, 800, 1, 1, 0, 20, true);

    std::vector<Ptr<WifiMpdu>> mpduList;

    WifiMacHeader hdr1;
    hdr1.SetType(WIFI_MAC_QOSDATA);
    hdr1.SetQosTid(0);
    hdr1.SetAddr1(receiver1); // Changing the expected receiver
    Ptr<Packet> p1 = Create<Packet>(750);
    mpduList.emplace_back(Create<WifiMpdu>(p1, hdr1));

    WifiMacHeader hdr2;
    hdr2.SetType(WIFI_MAC_QOSDATA);
    hdr2.SetQosTid(0);
    hdr2.SetAddr1(receiver2); // Changing the expected receiver
    Ptr<Packet> p2 = Create<Packet>(750);
    mpduList.emplace_back(Create<WifiMpdu>(p2, hdr2));

    Ptr<WifiPsdu> psdu = Create<WifiPsdu>(mpduList);
    Ptr<WifiPpdu> ppdu =
        Create<HePpdu>(psdu,
                       txVector,
                       tx_phy->GetOperatingChannel(),
                       tx_phy->CalculateTxDuration(psdu->GetSize(), txVector, tx_phy->GetPhyBand()),
                       m_uid);

    m_uid++;

    tx_phy->StartTx(ppdu);
}

void
TestWifiPhyReceptionTraceHelperYans::SendPpduWithOneMpdu(double rxPowerDbm,
                                                         Mac48Address receiver1,
                                                         Ptr<ns3::YansWifiPhy> tx_phy)
{
    propLoss->SetRss(rxPowerDbm);

    WifiTxVector txVector =
        WifiTxVector(HePhy::GetHeMcs0(), 0, WIFI_PREAMBLE_HE_SU, 800, 1, 1, 0, 20, true);

    std::vector<Ptr<WifiMpdu>> mpduList;

    WifiMacHeader hdr1;
    hdr1.SetType(WIFI_MAC_QOSDATA);
    hdr1.SetQosTid(0);
    hdr1.SetAddr1(receiver1); // Changing the expected receiver
    Ptr<Packet> p1 = Create<Packet>(750);
    mpduList.emplace_back(Create<WifiMpdu>(p1, hdr1));

    Ptr<WifiPsdu> psdu = Create<WifiPsdu>(mpduList);
    Ptr<WifiPpdu> ppdu =
        Create<HePpdu>(psdu,
                       txVector,
                       tx_phy->GetOperatingChannel(),
                       tx_phy->CalculateTxDuration(psdu->GetSize(), txVector, tx_phy->GetPhyBand()),
                       m_uid);

    m_uid++;

    tx_phy->StartTx(ppdu);
}

void
TestWifiPhyReceptionTraceHelperYans::CheckAllStats(uint64_t expectedPpduSuccess,
                                                   uint64_t expectedPpduFailure,
                                                   uint64_t expectedMpduSuccess,
                                                   uint64_t expectedMpduFailure,
                                                   uint64_t expectedOverlaps,
                                                   uint64_t expectedNonOverlaps)
{
    WifiPhyTraceStatistics stats = m_receptionTraceHelper.GetStatistics();

    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduSuccess,
                          expectedPpduSuccess,
                          "Didn't receive right number of successful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduFailed,
                          expectedPpduFailure,
                          "Didn't receive right number of unsuccessful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduSuccess,
                          expectedMpduSuccess,
                          "Didn't receive right number of successful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduFailed,
                          expectedMpduFailure,
                          "Didn't receive right number of unsuccessful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numOverlappingPpdu,
                          expectedOverlaps,
                          "Didn't receive right number of overlapping PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numNonOverlappingPpdu,
                          expectedNonOverlaps,
                          "Didn't receive right number of nonoverlapping PPDUs");

    m_receptionTraceHelper.Reset();
}

void
TestWifiPhyReceptionTraceHelperYans::CheckStats(WifiPhyTraceStatistics expectedStats,
                                                uint32_t nodeId,
                                                uint32_t deviceId,
                                                uint32_t linkId)
{
    WifiPhyTraceStatistics stats = m_receptionTraceHelper.GetStatistics(nodeId, deviceId, linkId);

    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduSuccess,
                          expectedStats.m_numPpduSuccess,
                          "Didn't receive right number of successful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numPpduFailed,
                          expectedStats.m_numPpduFailed,
                          "Didn't receive right number of unsuccessful PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduSuccess,
                          expectedStats.m_numMpduSuccess,
                          "Didn't receive right number of successful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numMpduFailed,
                          expectedStats.m_numMpduFailed,
                          "Didn't receive right number of unsuccessful MPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numOverlappingPpdu,
                          expectedStats.m_numOverlappingPpdu,
                          "Didn't receive right number of overlapping PPDUs");
    NS_TEST_ASSERT_MSG_EQ(stats.m_numNonOverlappingPpdu,
                          expectedStats.m_numNonOverlappingPpdu,
                          "Didn't receive right number of nonoverlapping PPDUs");
}

void
TestWifiPhyReceptionTraceHelperYans::CheckRecords(uint64_t expectedRecordCount)
{
    auto records = m_receptionTraceHelper.GetPpduReceptionRecords();
    NS_TEST_ASSERT_MSG_EQ(records.size(),
                          expectedRecordCount,
                          "Didn't produce the right number of Records");
}

void
TestWifiPhyReceptionTraceHelperYans::DoRun()
{
    RngSeedManager::SetSeed(1);
    RngSeedManager::SetRun(2);
    int64_t streamNumber = 1;
    double rxPowerDbm = -80;
    streamNumber += m_txA->AssignStreams(streamNumber);
    streamNumber += m_txB->AssignStreams(streamNumber);
    streamNumber += m_rx->AssignStreams(streamNumber);
    WifiPhyTraceStatistics expectedStats;

    m_receptionTraceHelper.Start(Seconds(0.01));

    // CASE 1: PPDU Reception with Sufficient RSSI With SOME Frames Addressed to Receiver
    expectedStats.m_numPpduSuccess = 1;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 1;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 1;

    // A-MPDU 1
    Simulator::Schedule(Seconds(0.1),
                        &TestWifiPhyReceptionTraceHelperYans::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        wrongReceiver,   // One MPDU addressed to
                        m_txA);

    Simulator::Schedule(Seconds(0.19),
                        &TestWifiPhyReceptionTraceHelperYans::CheckRecords,
                        this,
                        2); // Total Records

    Simulator::Schedule(Seconds(0.2),
                        &TestWifiPhyReceptionTraceHelperYans::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(0.2),
                        &TestWifiPhyReceptionTraceHelperYans::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);
    // CASE 2: PPDU Reception with inSufficient RSSI With SOME Frames Addressed to Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 1;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 1;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 1;
    rxPowerDbm = -83;
    // A-MPDU 1
    Simulator::Schedule(Seconds(0.3),
                        &TestWifiPhyReceptionTraceHelperYans::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        wrongReceiver,   // One MPDU addressed to
                        m_txA);

    Simulator::Schedule(Seconds(0.39),
                        &TestWifiPhyReceptionTraceHelperYans::CheckRecords,
                        this,
                        2); // TotalRecords

    Simulator::Schedule(Seconds(0.4),
                        &TestWifiPhyReceptionTraceHelperYans::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(0.4),
                        &TestWifiPhyReceptionTraceHelperYans::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 3: PPDU Reception with Sufficient RSSI/SNR With NO Frames Addressed to Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;
    // A-MPDU 1
    Simulator::Schedule(Seconds(0.5),
                        &TestWifiPhyReceptionTraceHelperYans::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        wrongReceiver, // One MPDU addressed to
                        wrongReceiver, // One MPDU addressed to
                        m_txA);

    Simulator::Schedule(Seconds(0.59),
                        &TestWifiPhyReceptionTraceHelperYans::CheckRecords,
                        this,
                        2); // TotalRecords

    Simulator::Schedule(Seconds(0.6),
                        &TestWifiPhyReceptionTraceHelperYans::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(0.6),
                        &TestWifiPhyReceptionTraceHelperYans::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 4: PPDU Reception with Insufficient RSSI/SNR With NO Frames Addressed to Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -83;
    // A-MPDU 1
    Simulator::Schedule(Seconds(0.7),
                        &TestWifiPhyReceptionTraceHelperYans::SendPpduWithTwoMpdus,
                        this,
                        rxPowerDbm,
                        wrongReceiver, // One MPDU addressed to
                        wrongReceiver, // One MPDU addressed to
                        m_txA);

    Simulator::Schedule(Seconds(0.79),
                        &TestWifiPhyReceptionTraceHelperYans::CheckRecords,
                        this,
                        2); // TotalRecords

    Simulator::Schedule(Seconds(0.8),
                        &TestWifiPhyReceptionTraceHelperYans::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(0.8),
                        &TestWifiPhyReceptionTraceHelperYans::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 5: PPDU Overlapping Reception with sufficient RSSI/SNR With ALL Frames Addressed to
    // Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 2;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 2;
    expectedStats.m_numOverlappingPpdu = 2;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;
    // A-MPDU 1
    Simulator::Schedule(Seconds(0.9),
                        &TestWifiPhyReceptionTraceHelperYans::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txA);
    // A-MPDU 2
    Simulator::Schedule(Seconds(0.9),
                        &TestWifiPhyReceptionTraceHelperYans::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txB);

    Simulator::Schedule(Seconds(0.99),
                        &TestWifiPhyReceptionTraceHelperYans::CheckRecords,
                        this,
                        4); // TotalRecords

    Simulator::Schedule(Seconds(1),
                        &TestWifiPhyReceptionTraceHelperYans::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(1),
                        &TestWifiPhyReceptionTraceHelperYans::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 6: PPDU Overlapping Reception with sufficient RSSI/SNR With SOME Frames Addressed to
    // Receiver
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 1;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 1;
    expectedStats.m_numOverlappingPpdu = 1;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;
    // A-MPDU 1
    Simulator::Schedule(Seconds(1.1),
                        &TestWifiPhyReceptionTraceHelperYans::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txA);
    // A-MPDU 2
    Simulator::Schedule(Seconds(1.1),
                        &TestWifiPhyReceptionTraceHelperYans::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        wrongReceiver, // One MPDU addressed to
                        m_txB);

    Simulator::Schedule(Seconds(1.19),
                        &TestWifiPhyReceptionTraceHelperYans::CheckRecords,
                        this,
                        4); // TotalRecords

    Simulator::Schedule(Seconds(1.2),
                        &TestWifiPhyReceptionTraceHelperYans::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(1.2),
                        &TestWifiPhyReceptionTraceHelperYans::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // Stop Statistics Collection Period Since following testcases evaluate the Start and Stop
    // methods
    m_receptionTraceHelper.Stop(Seconds(1.21));

    // CASE 7: Execution of "Start()" Before Signal Injection
    expectedStats.m_numPpduSuccess = 1;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 1;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 1;
    rxPowerDbm = -80;
    m_receptionTraceHelper.Start(Seconds(1.29));

    // A-MPDU 1
    Simulator::Schedule(Seconds(1.3),
                        &TestWifiPhyReceptionTraceHelperYans::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txA);

    Simulator::Schedule(Seconds(1.39),
                        &TestWifiPhyReceptionTraceHelperYans::CheckRecords,
                        this,
                        2); // TotalRecords

    Simulator::Schedule(Seconds(1.4),
                        &TestWifiPhyReceptionTraceHelperYans::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(1.4),
                        &TestWifiPhyReceptionTraceHelperYans::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    m_receptionTraceHelper.Stop(Seconds(1.4));

    // CASE 8: Activation of "Start()" Followed by "Stop()" Before Signal Injection
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;

    m_receptionTraceHelper.Start(Seconds(1.41));

    m_receptionTraceHelper.Stop(Seconds(1.42));

    // A-MPDU 1
    Simulator::Schedule(Seconds(1.45),
                        &TestWifiPhyReceptionTraceHelperYans::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txA);

    Simulator::Schedule(Seconds(1.549),
                        &TestWifiPhyReceptionTraceHelperYans::CheckRecords,
                        this,
                        0); // TotalRecords

    Simulator::Schedule(Seconds(1.55),
                        &TestWifiPhyReceptionTraceHelperYans::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(1.55),
                        &TestWifiPhyReceptionTraceHelperYans::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    // CASE 9: "Start()" Method Initiated During Ongoing PPDU Reception
    expectedStats.m_numPpduSuccess = 1;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 1;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 1;
    rxPowerDbm = -80;

    // A-MPDU 1
    Simulator::Schedule(Seconds(1.6),
                        &TestWifiPhyReceptionTraceHelperYans::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txA);

    m_receptionTraceHelper.Start(Seconds(1.6) + MicroSeconds(10));

    Simulator::Schedule(Seconds(1.69),
                        &TestWifiPhyReceptionTraceHelperYans::CheckRecords,
                        this,
                        2); // TotalRecords

    Simulator::Schedule(Seconds(1.7),
                        &TestWifiPhyReceptionTraceHelperYans::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(1.7),
                        &TestWifiPhyReceptionTraceHelperYans::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    m_receptionTraceHelper.Stop(Seconds(1.7));

    // CASE 10: Execution of "Stop()" During Ongoing PPDU Reception
    expectedStats.m_numPpduSuccess = 0;
    expectedStats.m_numPpduFailed = 0;
    expectedStats.m_numMpduSuccess = 0;
    expectedStats.m_numMpduFailed = 0;
    expectedStats.m_numOverlappingPpdu = 0;
    expectedStats.m_numNonOverlappingPpdu = 0;
    rxPowerDbm = -80;

    m_receptionTraceHelper.Start(Seconds(1.79));

    // A-MPDU 1
    Simulator::Schedule(Seconds(1.8),
                        &TestWifiPhyReceptionTraceHelperYans::SendPpduWithOneMpdu,
                        this,
                        rxPowerDbm,
                        correctReceiver, // One MPDU addressed to
                        m_txA);

    m_receptionTraceHelper.Stop(Seconds(1.8) + MicroSeconds(10));

    Simulator::Schedule(Seconds(1.89),
                        &TestWifiPhyReceptionTraceHelperYans::CheckRecords,
                        this,
                        0); // TotalRecords

    Simulator::Schedule(Seconds(1.9),
                        &TestWifiPhyReceptionTraceHelperYans::CheckStats,
                        this,
                        expectedStats,
                        nodeRx->GetId(),
                        0,
                        0);

    Simulator::Schedule(Seconds(1.9),
                        &TestWifiPhyReceptionTraceHelperYans::CheckAllStats,
                        this,
                        expectedStats.m_numPpduSuccess,
                        expectedStats.m_numPpduFailed,
                        expectedStats.m_numMpduSuccess,
                        expectedStats.m_numMpduFailed,
                        expectedStats.m_numOverlappingPpdu,
                        expectedStats.m_numNonOverlappingPpdu);

    Simulator::Run();
    Simulator::Destroy();
}

/**
 * \ingroup wifi-test
 * \ingroup tests
 *
 * \brief wifi PHY reception Test Suite
 */
class WifiPhyReceptionTraceHelperTestSuite : public TestSuite
{
  public:
    WifiPhyReceptionTraceHelperTestSuite();
};

WifiPhyReceptionTraceHelperTestSuite::WifiPhyReceptionTraceHelperTestSuite()
    : TestSuite("wifi-phy-reception-trace-helper", Type::UNIT)
{
    AddTestCase(new TestWifiPhyReceptionTraceHelper("test-statistics"), TestCase::Duration::QUICK);
    AddTestCase(new TestWifiPhyReceptionTraceHelperMloStr, TestCase::Duration::QUICK);
    AddTestCase(new TestWifiPhyReceptionTraceHelperYans, TestCase::Duration::QUICK);
}

static WifiPhyReceptionTraceHelperTestSuite wifiPhyReceptionTestSuite; ///< the test suite
