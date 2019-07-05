/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2019 SIGNET Lab, Department of Information Engineering,
 * University of Padova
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

#include "ns3/log.h"
#include "ns3/abort.h"
#include "ns3/test.h"
#include "ns3/config.h"
#include "ns3/double.h"
#include "ns3/boolean.h"
#include "ns3/channel-condition-model.h"
#include "ns3/three-gpp-propagation-loss-model.h"
#include "ns3/constant-position-mobility-model.h"
#include "ns3/simulator.h"
#include "ns3/buildings-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("ThreeGppPropagationLossModelsTest");

// Test for the ThreeGppRmaPropagationLossModel class
class ThreeGppRmaPropagationLossModelTestCase : public TestCase
{
public:
  ThreeGppRmaPropagationLossModelTestCase ();
  virtual ~ThreeGppRmaPropagationLossModelTestCase ();

private:
  virtual void DoRun (void);

  typedef struct
  {
    double m_distance; // distance between UT and BS
    bool m_isLos; // if true LOS, if false NLOS
    double m_frequency; // carrier frequency
    double m_pt;  // transmitted power
    double m_pr;  // received power
    double m_tolerance;
  } TestVector;

  TestVectors<TestVector> m_testVectors;
};

ThreeGppRmaPropagationLossModelTestCase::ThreeGppRmaPropagationLossModelTestCase ()
  : TestCase ("Test for the ThreeGppRmaPropagationLossModel class"), m_testVectors ()
{
}

ThreeGppRmaPropagationLossModelTestCase::~ThreeGppRmaPropagationLossModelTestCase ()
{
}

void
ThreeGppRmaPropagationLossModelTestCase::DoRun (void)
{
  TestVector testVector;

  testVector.m_distance = 10.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -77.3784;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 100.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -87.2965;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 1000.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -108.5577;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 10000.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -140.3896;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 10.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -77.3784;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 100.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -95.7718;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 1000.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -133.5223;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 5000.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -160.5169;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  // Create the nodes for BS and UT
  NodeContainer nodes;
  nodes.Create (2);

  // Create the mobility models
  Ptr<MobilityModel> a = CreateObject<ConstantPositionMobilityModel> ();
  nodes.Get (0)->AggregateObject (a);
  Ptr<MobilityModel> b = CreateObject<ConstantPositionMobilityModel> ();
  nodes.Get (1)->AggregateObject (b);

  // Create a building which will be used to simulate the NLOS state
  Ptr<Building> building = Create<Building> ();
  building->SetBoundaries (Box (0.5, 0.75, 99.0, 101.0, 0.0, 50.0));
  BuildingsHelper::Install (nodes);

  // Use the building channel condition model, so that we have a deterministic
  // LOS/NLOS channel state
  Ptr<ChannelConditionModel> condModel = CreateObject<BuildingsChannelConditionModel> ();

  // Create the propagation loss model
  Ptr<ThreeGppRmaPropagationLossModel> lossModel = CreateObject<ThreeGppRmaPropagationLossModel> ();
  lossModel->SetAttribute ("ShadowingEnabled", BooleanValue (false)); // disable the shadow fading
  lossModel->SetChannelConditionModel (condModel);

  for (uint32_t i = 0; i < m_testVectors.GetN (); i++)
    {
      TestVector testVector = m_testVectors.Get (i);

      Vector posBs = Vector (0.0, 0.0, 35.0);
      Vector posUt = Vector (testVector.m_distance, 0.0, 1.5);

      // If NLOS, put the BS and the UT between the building
      if (!testVector.m_isLos)
        {
          posBs.y = +100.0;
          posUt.y = +100.0;
        }

      a->SetPosition (posBs);
      b->SetPosition (posUt);
      BuildingsHelper::MakeMobilityModelConsistent ();

      lossModel->SetAttribute ("Frequency", DoubleValue (testVector.m_frequency));
      NS_TEST_EXPECT_MSG_EQ_TOL (lossModel->CalcRxPower (testVector.m_pt, a, b), testVector.m_pr, testVector.m_tolerance, "Got unexpected rcv power");
    }
}

// Test for the ThreeGppUmaPropagationLossModel class
class ThreeGppUmaPropagationLossModelTestCase : public TestCase
{
public:
  ThreeGppUmaPropagationLossModelTestCase ();
  virtual ~ThreeGppUmaPropagationLossModelTestCase ();

private:
  virtual void DoRun (void);

  typedef struct
  {
    double m_distance; // distance between UT and BS
    bool m_isLos; // if true LOS, if false NLOS
    double m_frequency; // carrier frequency
    double m_pt;  // transmitted power
    double m_pr;  // received power
    double m_tolerance;
  } TestVector;

  TestVectors<TestVector> m_testVectors;
};

ThreeGppUmaPropagationLossModelTestCase::ThreeGppUmaPropagationLossModelTestCase ()
  : TestCase ("Test for the ThreeGppUmaPropagationLossModel class"), m_testVectors ()
{
}

ThreeGppUmaPropagationLossModelTestCase::~ThreeGppUmaPropagationLossModelTestCase ()
{
}

void
ThreeGppUmaPropagationLossModelTestCase::DoRun (void)
{
  TestVector testVector;

  testVector.m_distance = 10.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -72.9380;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 100.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -86.2362;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 1000.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -109.7252;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 5000.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -137.6794;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 10.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -88.5956;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 100.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -106.7296;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 1000.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -136.3830;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 5000.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -157.3486;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  // Create the nodes for BS and UT
  NodeContainer nodes;
  nodes.Create (2);

  // Create the mobility models
  Ptr<MobilityModel> a = CreateObject<ConstantPositionMobilityModel> ();
  nodes.Get (0)->AggregateObject (a);
  Ptr<MobilityModel> b = CreateObject<ConstantPositionMobilityModel> ();
  nodes.Get (1)->AggregateObject (b);

  // Create a building which will be used to simulate the NLOS state
  Ptr<Building> building = Create<Building> ();
  building->SetBoundaries (Box (0.5, 0.75, 99.0, 101.0, 0.0, 50.0));
  BuildingsHelper::Install (nodes);

  // Use the building channel condition model, so that we have a deterministic
  // LOS/NLOS channel state
  Ptr<ChannelConditionModel> condModel = CreateObject<BuildingsChannelConditionModel> ();

  // Create the propagation loss model
  Ptr<ThreeGppUmaPropagationLossModel> lossModel = CreateObject<ThreeGppUmaPropagationLossModel> ();
  lossModel->SetAttribute ("ShadowingEnabled", BooleanValue (false)); // disable the shadow fading
  lossModel->SetChannelConditionModel (condModel);

  for (uint32_t i = 0; i < m_testVectors.GetN (); i++)
    {
      TestVector testVector = m_testVectors.Get (i);

      Vector posBs = Vector (0.0, 0.0, 25.0);
      Vector posUt = Vector (testVector.m_distance, 0.0, 1.5);

      // If NLOS, put the BS and the UT between the building
      if (!testVector.m_isLos)
        {
          posBs.y = +100.0;
          posUt.y = +100.0;
        }

      a->SetPosition (posBs);
      b->SetPosition (posUt);
      BuildingsHelper::MakeMobilityModelConsistent ();

      lossModel->SetAttribute ("Frequency", DoubleValue (testVector.m_frequency));
      NS_TEST_EXPECT_MSG_EQ_TOL (lossModel->CalcRxPower (testVector.m_pt, a, b), testVector.m_pr, testVector.m_tolerance, "Got unexpected rcv power");
    }
}

// Test for the ThreeGppUmiPropagationLossModel class
class ThreeGppUmiPropagationLossModelTestCase : public TestCase
{
public:
  ThreeGppUmiPropagationLossModelTestCase ();
  virtual ~ThreeGppUmiPropagationLossModelTestCase ();

private:
  virtual void DoRun (void);

  typedef struct
  {
    double m_distance; // distance between UT and BS
    bool m_isLos; // if true LOS, if false NLOS
    double m_frequency; // carrier frequency
    double m_pt;  // transmitted power
    double m_pr;  // received power
    double m_tolerance;
  } TestVector;

  TestVectors<TestVector> m_testVectors;
};

ThreeGppUmiPropagationLossModelTestCase::ThreeGppUmiPropagationLossModelTestCase ()
  : TestCase ("Test for the ThreeGppUmiPropagationLossModel class"), m_testVectors ()
{
}

ThreeGppUmiPropagationLossModelTestCase::~ThreeGppUmiPropagationLossModelTestCase ()
{
}

void
ThreeGppUmiPropagationLossModelTestCase::DoRun (void)
{
  TestVector testVector;

  testVector.m_distance = 10.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -69.8591;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 100.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -88.4122;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 1000.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -119.3114;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 5000.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -147.2696;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 10.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -82.0461;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 100.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -110.2293;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 1000.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -142.0799;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 5000.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -164.3766;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  // Create the nodes for BS and UT
  NodeContainer nodes;
  nodes.Create (2);

  // Create the mobility models
  Ptr<MobilityModel> a = CreateObject<ConstantPositionMobilityModel> ();
  nodes.Get (0)->AggregateObject (a);
  Ptr<MobilityModel> b = CreateObject<ConstantPositionMobilityModel> ();
  nodes.Get (1)->AggregateObject (b);

  // Create a building which will be used to simulate the NLOS state
  Ptr<Building> building = Create<Building> ();
  building->SetBoundaries (Box (0.5, 0.75, 99.0, 101.0, 0.0, 50.0));
  BuildingsHelper::Install (nodes);

  // Use the building channel condition model, so that we have a deterministic
  // LOS/NLOS channel state
  Ptr<ChannelConditionModel> condModel = CreateObject<BuildingsChannelConditionModel> ();

  // Create the propagation loss model
  Ptr<ThreeGppUmiStreetCanyonPropagationLossModel> lossModel = CreateObject<ThreeGppUmiStreetCanyonPropagationLossModel> ();
  lossModel->SetAttribute ("ShadowingEnabled", BooleanValue (false)); // disable the shadow fading
  lossModel->SetChannelConditionModel (condModel);

  for (uint32_t i = 0; i < m_testVectors.GetN (); i++)
    {
      TestVector testVector = m_testVectors.Get (i);

      Vector posBs = Vector (0.0, 0.0, 10.0);
      Vector posUt = Vector (testVector.m_distance, 0.0, 1.5);

      // If NLOS, put the BS and the UT between the building
      if (!testVector.m_isLos)
        {
          posBs.y = +100.0;
          posUt.y = +100.0;
        }

      a->SetPosition (posBs);
      b->SetPosition (posUt);
      BuildingsHelper::MakeMobilityModelConsistent ();

      lossModel->SetAttribute ("Frequency", DoubleValue (testVector.m_frequency));
      NS_TEST_EXPECT_MSG_EQ_TOL (lossModel->CalcRxPower (testVector.m_pt, a, b), testVector.m_pr, testVector.m_tolerance, "Got unexpected rcv power");
    }
}

// Test for the ThreeGppIndoorOfficePropagationLossModel class
class ThreeGppIndoorOfficePropagationLossModelTestCase : public TestCase
{
public:
  ThreeGppIndoorOfficePropagationLossModelTestCase ();
  virtual ~ThreeGppIndoorOfficePropagationLossModelTestCase ();

private:
  virtual void DoRun (void);

  typedef struct
  {
    double m_distance; // distance between UT and BS
    bool m_isLos; // if true LOS, if false NLOS
    double m_frequency; // carrier frequency
    double m_pt;  // transmitted power
    double m_pr;  // received power
    double m_tolerance;
  } TestVector;

  TestVectors<TestVector> m_testVectors;
};

ThreeGppIndoorOfficePropagationLossModelTestCase::ThreeGppIndoorOfficePropagationLossModelTestCase ()
  : TestCase ("Test for the ThreeGppIndoorOfficePropagationLossModel class"), m_testVectors ()
{
}

ThreeGppIndoorOfficePropagationLossModelTestCase::~ThreeGppIndoorOfficePropagationLossModelTestCase ()
{
}

void
ThreeGppIndoorOfficePropagationLossModelTestCase::DoRun (void)
{
  TestVector testVector;

  testVector.m_distance = 1.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -50.8072;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 10.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -63.7630;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 50.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -75.7750;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 100.0;
  testVector.m_isLos = true;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -80.9802;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 1.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -50.8072;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 10.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -73.1894;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 50.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -99.7824;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  testVector.m_distance = 100.0;
  testVector.m_isLos = false;
  testVector.m_frequency = 5.0e9;
  testVector.m_pt = 0.0;
  testVector.m_pr = -111.3062;
  testVector.m_tolerance = 5e-2;
  m_testVectors.Add (testVector);

  // Create the nodes for BS and UT
  NodeContainer nodes;
  nodes.Create (2);

  // Create the mobility models
  Ptr<MobilityModel> a = CreateObject<ConstantPositionMobilityModel> ();
  nodes.Get (0)->AggregateObject (a);
  Ptr<MobilityModel> b = CreateObject<ConstantPositionMobilityModel> ();
  nodes.Get (1)->AggregateObject (b);

  // Create a building which will be used to simulate the NLOS state
  Ptr<Building> building = Create<Building> ();
  building->SetBoundaries (Box (0.25, 0.75, 99.0, 101.0, 0.0, 50.0));
  BuildingsHelper::Install (nodes);

  // Use the building channel condition model, so that we have a deterministic
  // LOS/NLOS channel state
  Ptr<ChannelConditionModel> condModel = CreateObject<BuildingsChannelConditionModel> ();

  // Create the propagation loss model
  Ptr<ThreeGppIndoorOfficePropagationLossModel> lossModel = CreateObject<ThreeGppIndoorOfficePropagationLossModel> ();
  lossModel->SetAttribute ("ShadowingEnabled", BooleanValue (false)); // disable the shadow fading
  lossModel->SetChannelConditionModel (condModel);

  for (uint32_t i = 0; i < m_testVectors.GetN (); i++)
    {
      TestVector testVector = m_testVectors.Get (i);

      Vector posBs = Vector (0.0, 0.0, 3.0);
      Vector posUt = Vector (testVector.m_distance, 0.0, 1.5);

      // If NLOS, put the BS and the UT between the building
      if (!testVector.m_isLos)
        {
          posBs.y = +100.0;
          posUt.y = +100.0;
        }

      a->SetPosition (posBs);
      b->SetPosition (posUt);
      BuildingsHelper::MakeMobilityModelConsistent ();

      lossModel->SetAttribute ("Frequency", DoubleValue (testVector.m_frequency));
      NS_TEST_EXPECT_MSG_EQ_TOL (lossModel->CalcRxPower (testVector.m_pt, a, b), testVector.m_pr, testVector.m_tolerance, "Got unexpected rcv power");
    }
}

class ThreeGppPropagationLossModelsTestSuite : public TestSuite
{
public:
  ThreeGppPropagationLossModelsTestSuite ();
};

ThreeGppPropagationLossModelsTestSuite::ThreeGppPropagationLossModelsTestSuite ()
  : TestSuite ("three-gpp-propagation-loss-model", UNIT)
{
  AddTestCase (new ThreeGppRmaPropagationLossModelTestCase, TestCase::QUICK);
  AddTestCase (new ThreeGppUmaPropagationLossModelTestCase, TestCase::QUICK);
  AddTestCase (new ThreeGppUmiPropagationLossModelTestCase, TestCase::QUICK);
  AddTestCase (new ThreeGppIndoorOfficePropagationLossModelTestCase, TestCase::QUICK);
}

static ThreeGppPropagationLossModelsTestSuite propagationLossModelsTestSuite;
