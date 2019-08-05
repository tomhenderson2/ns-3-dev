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
#include "ns3/channel-condition-model.h"
#include "ns3/constant-position-mobility-model.h"
#include "ns3/simulator.h"
#include "ns3/buildings-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("ChannelConditionModelsTest");

// ===========================================================================
// This is a test to validate the channel condition models.
// ===========================================================================
//
class ThreeGppRmaChannelConditionModelTestCase : public TestCase
{
public:
  ThreeGppRmaChannelConditionModelTestCase ();
  virtual ~ThreeGppRmaChannelConditionModelTestCase ();

private:
  virtual void DoRun (void);

  typedef struct
  {
    Vector m_position;
    double m_pLos;  //!< LOS probability
    double m_tolerance;
  } TestVector;

  TestVectors<TestVector> m_testVectors;
};

ThreeGppRmaChannelConditionModelTestCase::ThreeGppRmaChannelConditionModelTestCase ()
  : TestCase ("Test case for the ThreeGppRmaChannelConditionModel"), m_testVectors ()
{
}

ThreeGppRmaChannelConditionModelTestCase::~ThreeGppRmaChannelConditionModelTestCase ()
{
}

void
ThreeGppRmaChannelConditionModelTestCase::DoRun (void)
{
  TestVector testVector;

  testVector.m_position = Vector (10, 0, 1.5);
  testVector.m_pLos = 1;
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  testVector.m_position = Vector (100, 0, 1.5);
  testVector.m_pLos = exp (-(100.0 - 10.0) / 1000.0);
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  testVector.m_position = Vector (1000, 0, 1.5);
  testVector.m_pLos = exp (-(1000.0 - 10.0) / 1000.0);
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  // Get the channel condition multiple times and compute the LOS probability
  Ptr<MobilityModel> a = CreateObject<ConstantPositionMobilityModel> ();
  a->SetPosition (Vector (0, 0, 35.0));
  Ptr<MobilityModel> b = CreateObject<ConstantPositionMobilityModel> ();
  Ptr<ThreeGppRmaChannelConditionModel> condModel = CreateObject<ThreeGppRmaChannelConditionModel> ();

  uint32_t numberOfReps = 100000;
  for (uint32_t i = 0; i < m_testVectors.GetN (); ++i)
    {
      testVector = m_testVectors.Get (i);
      b->SetPosition (testVector.m_position);

      uint32_t numLos = 0;
      for (uint32_t j = 0; j < numberOfReps; j++)
        {
          Ptr<ChannelCondition> cond = condModel->GetChannelCondition (a, b);
          if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::LOS)
            {
              numLos++;
            }
        }
      double resultPlos = double (numLos) / double (numberOfReps);
      NS_LOG_DEBUG ("numLos " << numLos << " numberOfReps " << numberOfReps << " resultPlos " << resultPlos << " ref " << testVector.m_pLos);
      NS_TEST_EXPECT_MSG_EQ_TOL (resultPlos, testVector.m_pLos, testVector.m_tolerance, "Got unexpected LOS probability");
    }
}

class ThreeGppUmaChannelConditionModelTestCase : public TestCase
{
public:
  ThreeGppUmaChannelConditionModelTestCase ();
  virtual ~ThreeGppUmaChannelConditionModelTestCase ();

private:
  virtual void DoRun (void);

  typedef struct
  {
    Vector m_position;
    double m_pLos;  //!< LOS probability
    double m_tolerance;
  } TestVector;

  TestVectors<TestVector> m_testVectors;
};

ThreeGppUmaChannelConditionModelTestCase::ThreeGppUmaChannelConditionModelTestCase ()
  : TestCase ("Test case for the ThreeGppRmaChannelConditionModel"), m_testVectors ()
{
}

ThreeGppUmaChannelConditionModelTestCase::~ThreeGppUmaChannelConditionModelTestCase ()
{
}

void
ThreeGppUmaChannelConditionModelTestCase::DoRun (void)
{
  TestVector testVector;

  testVector.m_position = Vector (18, 0, 1.5);
  testVector.m_pLos = 1;
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  testVector.m_position = Vector (50, 0, 1.5);
  testVector.m_pLos = (18.0 / 50.0 + exp (-50.0 / 63.0) * (1.0 - 18.0 / 50.0)) * (1.0 + 0);
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  testVector.m_position = Vector (50, 0, 15);
  testVector.m_pLos = (18.0 / 50.0 + exp (-50.0 / 63.0) * (1.0 - 18.0 / 50.0)) * (1.0 + pow (2.0 / 10.0, 1.5) * 5.0 / 4.0 * pow (50.0 / 100.0, 3) * exp (-50.0 / 150.0));
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  testVector.m_position = Vector (100, 0, 1.5);
  testVector.m_pLos = (18.0 / 100.0 + exp (-100.0 / 63.0) * (1.0 - 18.0 / 100.0)) * (1.0 + 0);
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  testVector.m_position = Vector (100, 0, 15);
  testVector.m_pLos = (18.0 / 100.0 + exp (-100.0 / 63.0) * (1.0 - 18.0 / 100.0)) * (1.0 + pow (2.0 / 10.0, 1.5) * 5.0 / 4.0 * 1.0 * exp (-100.0 / 150.0));
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  // Get the channel condition multiple times and compute the LOS probability
  Ptr<MobilityModel> a = CreateObject<ConstantPositionMobilityModel> ();
  a->SetPosition (Vector (0, 0, 25.0));
  Ptr<MobilityModel> b = CreateObject<ConstantPositionMobilityModel> ();
  Ptr<ThreeGppUmaChannelConditionModel> condModel = CreateObject<ThreeGppUmaChannelConditionModel> ();

  uint32_t numberOfReps = 500000;
  for (uint32_t i = 0; i < m_testVectors.GetN (); ++i)
    {
      testVector = m_testVectors.Get (i);
      b->SetPosition (testVector.m_position);

      uint32_t numLos = 0;
      for (uint32_t j = 0; j < numberOfReps; j++)
        {
          Ptr<ChannelCondition> cond = condModel->GetChannelCondition (a, b);
          if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::LOS)
            {
              numLos++;
            }
        }
      double resultPlos = double (numLos) / double (numberOfReps);
      NS_LOG_DEBUG ("numLos " << numLos << " numberOfReps " << numberOfReps << " resultPlos " << resultPlos << " ref " << testVector.m_pLos);
      NS_TEST_EXPECT_MSG_EQ_TOL (resultPlos, testVector.m_pLos, testVector.m_tolerance, "Got unexpected LOS probability");
    }
}

class ThreeGppUmiStreetCanyonChannelConditionModelTestCase : public TestCase
{
public:
  ThreeGppUmiStreetCanyonChannelConditionModelTestCase ();
  virtual ~ThreeGppUmiStreetCanyonChannelConditionModelTestCase ();

private:
  virtual void DoRun (void);

  typedef struct
  {
    Vector m_position;
    double m_pLos;  //!< LOS probability
    double m_tolerance;
  } TestVector;

  TestVectors<TestVector> m_testVectors;
};

ThreeGppUmiStreetCanyonChannelConditionModelTestCase::ThreeGppUmiStreetCanyonChannelConditionModelTestCase ()
  : TestCase ("Test case for the ThreeGppRmaChannelConditionModel"), m_testVectors ()
{
}

ThreeGppUmiStreetCanyonChannelConditionModelTestCase::~ThreeGppUmiStreetCanyonChannelConditionModelTestCase ()
{
}

void
ThreeGppUmiStreetCanyonChannelConditionModelTestCase::DoRun (void)
{
  TestVector testVector;

  testVector.m_position = Vector (18, 0, 1.5);
  testVector.m_pLos = 1;
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  testVector.m_position = Vector (50, 0, 1.5);
  testVector.m_pLos = (18.0 / 50.0 + exp (-50.0 / 36.0) * (1.0 - 18.0 / 50.0));
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  testVector.m_position = Vector (100, 0, 15);
  testVector.m_pLos = (18.0 / 100.0 + exp (-100.0 / 36.0) * (1.0 - 18.0 / 100.0));
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  // Get the channel condition multiple times and compute the LOS probability
  Ptr<MobilityModel> a = CreateObject<ConstantPositionMobilityModel> ();
  a->SetPosition (Vector (0, 0, 10.0));
  Ptr<MobilityModel> b = CreateObject<ConstantPositionMobilityModel> ();
  Ptr<ThreeGppUmiStreetCanyonChannelConditionModel> condModel = CreateObject<ThreeGppUmiStreetCanyonChannelConditionModel> ();

  uint32_t numberOfReps = 1000000;
  for (uint32_t i = 0; i < m_testVectors.GetN (); ++i)
    {
      testVector = m_testVectors.Get (i);
      b->SetPosition (testVector.m_position);

      uint32_t numLos = 0;
      for (uint32_t j = 0; j < numberOfReps; j++)
        {
          Ptr<ChannelCondition> cond = condModel->GetChannelCondition (a, b);
          if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::LOS)
            {
              numLos++;
            }
        }
      double resultPlos = double (numLos) / double (numberOfReps);
      NS_LOG_DEBUG ("numLos " << numLos << " numberOfReps " << numberOfReps << " resultPlos " << resultPlos << " ref " << testVector.m_pLos);
      NS_TEST_EXPECT_MSG_EQ_TOL (resultPlos, testVector.m_pLos, testVector.m_tolerance, "Got unexpected LOS probability");
    }
}

class ThreeGppIndoorMixedOfficeChannelConditionModelTestCase : public TestCase
{
public:
  ThreeGppIndoorMixedOfficeChannelConditionModelTestCase ();
  virtual ~ThreeGppIndoorMixedOfficeChannelConditionModelTestCase ();

private:
  virtual void DoRun (void);

  typedef struct
  {
    Vector m_position;
    double m_pLos;  //!< LOS probability
    double m_tolerance;
  } TestVector;

  TestVectors<TestVector> m_testVectors;
};

ThreeGppIndoorMixedOfficeChannelConditionModelTestCase::ThreeGppIndoorMixedOfficeChannelConditionModelTestCase ()
  : TestCase ("Test case for the ThreeGppRmaChannelConditionModel"), m_testVectors ()
{
}

ThreeGppIndoorMixedOfficeChannelConditionModelTestCase::~ThreeGppIndoorMixedOfficeChannelConditionModelTestCase ()
{
}

void
ThreeGppIndoorMixedOfficeChannelConditionModelTestCase::DoRun (void)
{
  TestVector testVector;

  testVector.m_position = Vector (5, 0, 1.5);
  testVector.m_pLos = 1;
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  testVector.m_position = Vector (30, 0, 1.5);
  testVector.m_pLos = exp (-(30.0 - 5.0) / 70.8);
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  testVector.m_position = Vector (100, 0, 1.5);
  testVector.m_pLos = exp (-(100.0 - 49.0) / 211.7) * 0.54;
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  // Get the channel condition multiple times and compute the LOS probability
  Ptr<MobilityModel> a = CreateObject<ConstantPositionMobilityModel> ();
  a->SetPosition (Vector (0, 0, 2.0));
  Ptr<MobilityModel> b = CreateObject<ConstantPositionMobilityModel> ();
  Ptr<ThreeGppIndoorOpenOfficeChannelConditionModel> condModel = CreateObject<ThreeGppIndoorOpenOfficeChannelConditionModel> ();

  uint32_t numberOfReps = 1000000;
  for (uint32_t i = 0; i < m_testVectors.GetN (); ++i)
    {
      testVector = m_testVectors.Get (i);
      b->SetPosition (testVector.m_position);

      uint32_t numLos = 0;
      for (uint32_t j = 0; j < numberOfReps; j++)
        {
          Ptr<ChannelCondition> cond = condModel->GetChannelCondition (a, b);
          if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::LOS)
            {
              numLos++;
            }
        }
      double resultPlos = double (numLos) / double (numberOfReps);
      NS_LOG_DEBUG ("numLos " << numLos << " numberOfReps " << numberOfReps << " resultPlos " << resultPlos << " ref " << testVector.m_pLos);
      NS_TEST_EXPECT_MSG_EQ_TOL (resultPlos, testVector.m_pLos, testVector.m_tolerance, "Got unexpected LOS probability");
    }
}

class ThreeGppIndoorOpenOfficeChannelConditionModelTestCase : public TestCase
{
public:
  ThreeGppIndoorOpenOfficeChannelConditionModelTestCase ();
  virtual ~ThreeGppIndoorOpenOfficeChannelConditionModelTestCase ();

private:
  virtual void DoRun (void);

  typedef struct
  {
    Vector m_position;
    double m_pLos;  //!< LOS probability
    double m_tolerance;
  } TestVector;

  TestVectors<TestVector> m_testVectors;
};

ThreeGppIndoorOpenOfficeChannelConditionModelTestCase::ThreeGppIndoorOpenOfficeChannelConditionModelTestCase ()
  : TestCase ("Test case for the ThreeGppRmaChannelConditionModel"), m_testVectors ()
{
}

ThreeGppIndoorOpenOfficeChannelConditionModelTestCase::~ThreeGppIndoorOpenOfficeChannelConditionModelTestCase ()
{
}

void
ThreeGppIndoorOpenOfficeChannelConditionModelTestCase::DoRun (void)
{
  TestVector testVector;

  testVector.m_position = Vector (1.2, 0, 1.5);
  testVector.m_pLos = 1;
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  testVector.m_position = Vector (5, 0, 1.5);
  testVector.m_pLos = exp (-(5.0 - 1.2) / 4.7);
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  testVector.m_position = Vector (10, 0, 1.5);
  testVector.m_pLos = exp (-(10.0 - 6.5) / 32.6) * 0.32;
  testVector.m_tolerance = 2e-3;
  m_testVectors.Add (testVector);

  // Get the channel condition multiple times and compute the LOS probability
  Ptr<MobilityModel> a = CreateObject<ConstantPositionMobilityModel> ();
  a->SetPosition (Vector (0, 0, 2.0));
  Ptr<MobilityModel> b = CreateObject<ConstantPositionMobilityModel> ();
  Ptr<ThreeGppIndoorMixedOfficeChannelConditionModel> condModel = CreateObject<ThreeGppIndoorMixedOfficeChannelConditionModel> ();

  uint32_t numberOfReps = 1000000;
  for (uint32_t i = 0; i < m_testVectors.GetN (); ++i)
    {
      testVector = m_testVectors.Get (i);
      b->SetPosition (testVector.m_position);

      uint32_t numLos = 0;
      for (uint32_t j = 0; j < numberOfReps; j++)
        {
          Ptr<ChannelCondition> cond = condModel->GetChannelCondition (a, b);
          if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::LOS)
            {
              numLos++;
            }
        }
      double resultPlos = double (numLos) / double (numberOfReps);
      NS_LOG_DEBUG ("numLos " << numLos << " numberOfReps " << numberOfReps << " resultPlos " << resultPlos << " ref " << testVector.m_pLos);
      NS_TEST_EXPECT_MSG_EQ_TOL (resultPlos, testVector.m_pLos, testVector.m_tolerance, "Got unexpected LOS probability");
    }
}

class BuildingsChannelConditionModelTestCase : public TestCase
{
public:
  BuildingsChannelConditionModelTestCase ();
  virtual ~BuildingsChannelConditionModelTestCase ();

private:
  virtual void DoRun (void);

  typedef struct
  {
    Vector m_positionA;
    Vector m_positionB;
    ChannelCondition::LosConditionValue m_losCond;
  } TestVector;

  TestVectors<TestVector> m_testVectors;
};

BuildingsChannelConditionModelTestCase::BuildingsChannelConditionModelTestCase ()
  : TestCase ("Test case for the ThreeGppRmaChannelConditionModel"), m_testVectors ()
{
}

BuildingsChannelConditionModelTestCase::~BuildingsChannelConditionModelTestCase ()
{
}

void
BuildingsChannelConditionModelTestCase::DoRun (void)
{
  TestVector testVector;

  testVector.m_positionA = Vector (0.0, 5.0, 1.5);
  testVector.m_positionB = Vector (20.0, 5.0, 1.5);
  testVector.m_losCond = ChannelCondition::LosConditionValue::NLOS;
  m_testVectors.Add (testVector);

  testVector.m_positionA = Vector (0.0, 11.0, 1.5);
  testVector.m_positionB = Vector (20.0, 11.0, 1.5);
  testVector.m_losCond = ChannelCondition::LosConditionValue::LOS;
  m_testVectors.Add (testVector);

  testVector.m_positionA = Vector (5.0, 5.0, 1.5);
  testVector.m_positionB = Vector (20.0, 5.0, 1.5);
  testVector.m_losCond = ChannelCondition::LosConditionValue::NLOS;
  m_testVectors.Add (testVector);

  testVector.m_positionA = Vector (4.0, 5.0, 1.5);
  testVector.m_positionB = Vector (5.0, 5.0, 1.5);
  testVector.m_losCond = ChannelCondition::LosConditionValue::LOS;
  m_testVectors.Add (testVector);

  // Deploy nodes and building and get the channel condition
  NodeContainer nodes;
  nodes.Create (2);

  Ptr<MobilityModel> a = CreateObject<ConstantPositionMobilityModel> ();
  nodes.Get (0)->AggregateObject (a);

  Ptr<MobilityModel> b = CreateObject<ConstantPositionMobilityModel> ();
  nodes.Get (1)->AggregateObject (b);

  Ptr<BuildingsChannelConditionModel> condModel = CreateObject<BuildingsChannelConditionModel> ();

  Ptr<Building> building = Create<Building> ();
  building->SetNRoomsX (1);
  building->SetNRoomsY (1);
  building->SetNFloors (1);
  building->SetBoundaries (Box (0.0, 10.0, 0.0, 10.0, 0.0, 5.0));

  BuildingsHelper::Install (nodes);

  for (uint32_t i = 0; i < m_testVectors.GetN (); ++i)
    {
      testVector = m_testVectors.Get (i);
      a->SetPosition (testVector.m_positionA);
      b->SetPosition (testVector.m_positionB);
      BuildingsHelper::MakeMobilityModelConsistent ();
      Ptr<ChannelCondition> cond = condModel->GetChannelCondition (a, b);

      NS_LOG_DEBUG ("Got " << cond->GetLosCondition () << " expected condition " << testVector.m_losCond);
      NS_TEST_ASSERT_MSG_EQ (cond->GetLosCondition (), testVector.m_losCond, " Got unexpected channel condition");
    }
}

class ChannelConditionModelsTestSuite : public TestSuite
{
public:
  ChannelConditionModelsTestSuite ();
};

ChannelConditionModelsTestSuite::ChannelConditionModelsTestSuite ()
  : TestSuite ("channel-condition-model", UNIT)
{
  AddTestCase (new ThreeGppRmaChannelConditionModelTestCase, TestCase::QUICK);
  AddTestCase (new ThreeGppUmaChannelConditionModelTestCase, TestCase::QUICK);
  AddTestCase (new ThreeGppUmiStreetCanyonChannelConditionModelTestCase, TestCase::QUICK);
  AddTestCase (new ThreeGppIndoorMixedOfficeChannelConditionModelTestCase, TestCase::QUICK);
  AddTestCase (new ThreeGppIndoorOpenOfficeChannelConditionModelTestCase, TestCase::QUICK);
  AddTestCase (new BuildingsChannelConditionModelTestCase, TestCase::QUICK);
}

static ChannelConditionModelsTestSuite ChannelConditionModelsTestSuite;
