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

#include "three-gpp-propagation-loss-model.h"
#include "ns3/log.h"
#include "ns3/mobility-model.h"
#include "ns3/channel-condition-model.h"
#include "ns3/double.h"
#include "ns3/boolean.h"
#include "ns3/pointer.h"
#include <cmath>

namespace ns3 {

NS_LOG_COMPONENT_DEFINE ("ThreeGppPropagationLossModel");

static const double M_C = 3.0e8; // propagation velocity in free space

// ------------------------------------------------------------------------- //

NS_OBJECT_ENSURE_REGISTERED (ThreeGppRmaPropagationLossModel);

TypeId
ThreeGppRmaPropagationLossModel::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::ThreeGppRmaPropagationLossModel")
    .SetParent<PropagationLossModel> ()
    .SetGroupName ("Propagation")
    .AddConstructor<ThreeGppRmaPropagationLossModel> ()
    .AddAttribute ("Frequency", "The centre frequency in Hz.",
                   DoubleValue (0.0),
                   MakeDoubleAccessor (&ThreeGppRmaPropagationLossModel::m_frequency),
                   MakeDoubleChecker<double> ())
    .AddAttribute ("AvgBuildingHeight", "The average building height in meters.",
                   DoubleValue (5.0),
                   MakeDoubleAccessor (&ThreeGppRmaPropagationLossModel::m_h),
                   MakeDoubleChecker<double> (5.0, 50.0))
    .AddAttribute ("AvgStreetWidth", "The average street width in meters.",
                   DoubleValue (20.0),
                   MakeDoubleAccessor (&ThreeGppRmaPropagationLossModel::m_w),
                   MakeDoubleChecker<double> (5.0, 50.0))
    .AddAttribute ("ShadowingEnabled", "Enable/disable shadowing.",
                   BooleanValue (true),
                   MakeBooleanAccessor (&ThreeGppRmaPropagationLossModel::m_shadowingEnabled),
                   MakeBooleanChecker ())
  ;
  return tid;
}
ThreeGppRmaPropagationLossModel::ThreeGppRmaPropagationLossModel ()
  : PropagationLossModel ()
{
  NS_LOG_FUNCTION (this);

  // initialize the normal random variable
  m_normRandomVariable = CreateObject<NormalRandomVariable> ();
  m_normRandomVariable->SetAttribute ("Mean", DoubleValue (0));
  m_normRandomVariable->SetAttribute ("Variance", DoubleValue (1));
}

ThreeGppRmaPropagationLossModel::~ThreeGppRmaPropagationLossModel ()
{
  NS_LOG_FUNCTION (this);
}

void
ThreeGppRmaPropagationLossModel::SetChannelConditionModel (Ptr<ChannelConditionModel> model)
{
  NS_LOG_FUNCTION (this);
  m_channelConditionModel = model;
}

Ptr<ChannelConditionModel>
ThreeGppRmaPropagationLossModel::GetChannelConditionModel () const
{
  NS_LOG_FUNCTION (this);
  return m_channelConditionModel;
}

double
ThreeGppRmaPropagationLossModel::DoCalcRxPower (double txPowerDbm,
                                                Ptr<MobilityModel> a,
                                                Ptr<MobilityModel> b) const
{
  NS_LOG_FUNCTION (this);

  // check if the model is initialized
  NS_ASSERT_MSG (m_frequency != 0.0, "First set the centre frequency");
  NS_ASSERT_MSG (m_frequency >= 500.0e6 && m_frequency <= 7.0e9, "Frequency should be between 0.5 and 7 GHz");

  // retrieve the channel condition
  NS_ASSERT_MSG (m_channelConditionModel, "First set the channel condition model");
  Ptr<ChannelCondition> cond = m_channelConditionModel->GetChannelCondition (a, b);

  double rxPow = txPowerDbm;
  if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::LOS)
    {
      rxPow -= GetLossLos (a, b);
      NS_LOG_DEBUG ("Channel codition is LOS, rxPower = " << rxPow);
    }
  else if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::NLOS)
    {
      rxPow -= GetLossNlos (a, b);
      NS_LOG_DEBUG ("Channel codition is NLOS, rxPower = " << rxPow);
    }
  else
    {
      NS_FATAL_ERROR ("Unknown channel condition");
    }

  return rxPow;
}

double
ThreeGppRmaPropagationLossModel::GetLossLos (Ptr<MobilityModel> a,
                                             Ptr<MobilityModel> b) const
{
  NS_LOG_FUNCTION (this);

  // compute the 2D distance between a and b
  double x = a->GetPosition ().x - b->GetPosition ().x;
  double y = a->GetPosition ().y - b->GetPosition ().y;
  double distance2D = sqrt (x * x + y * y);

  // compute the breakpoint distance (see 3GPP TR 38.901, Table 7.4.1-1, note 5)
  double distanceBp = 2.0 * M_PI * a->GetPosition ().z * b->GetPosition ().z * m_frequency / M_C;
  NS_LOG_DEBUG ("breakpoint distance " << distanceBp);

  // compute the 3D distance between a and b
  double distance3D = CalculateDistance (a->GetPosition (), b->GetPosition ());

  // check if the distace is outside the validity range
  if (distance2D < 10.0 || distance2D > 10.0e3)
    {
      NS_LOG_WARN ("The 2D distance is outside the validity range, the pathloss value may not be accurate");
    }

  // compute the pathloss (see 3GPP TR 38.901, Table 7.4.1-1)
  double loss = 0;
  if (distance2D <= distanceBp)
    {
      // use PL1
      loss = Pl1 (m_frequency, distance3D, m_h, m_w);

      // add the shadow fading
      if (m_shadowingEnabled)
        {
          loss += m_normRandomVariable->GetValue () * 4.0;
        }
    }
  else
    {
      // use PL2
      loss = Pl1 (m_frequency, distanceBp, m_h, m_w) + 40 * log10 (distance3D / distanceBp);

      // add the shadow fading
      if (m_shadowingEnabled)
        {
          loss += m_normRandomVariable->GetValue () * 6.0;
        }
    }

  NS_LOG_DEBUG ("Loss " << loss);

  return loss;
}

double
ThreeGppRmaPropagationLossModel::GetLossNlos (Ptr<MobilityModel> a,
                                              Ptr<MobilityModel> b) const
{
  NS_LOG_FUNCTION (this);

  // compute the 2D distance between a and b
  double x = a->GetPosition ().x - b->GetPosition ().x;
  double y = a->GetPosition ().y - b->GetPosition ().y;
  double distance2D = sqrt (x * x + y * y);

  // compute the 3D distance between a and b
  double distance3D = CalculateDistance (a->GetPosition (), b->GetPosition ());

  // check if the distace is outside the validity range
  if (distance2D < 10.0 || distance2D > 5.0e3)
    {
      NS_LOG_WARN ("The 2D distance is outside the validity range, the pathloss value may not be accurate");
    }

  // set hBS and hUT
  // if the heights given by the mobility models are not within the validity
  // range, use the default values
  double hBs = GetBsHeight (a->GetPosition ().z, b->GetPosition ().z); // BS height
  double hUt = GetUtHeight (a->GetPosition ().z, b->GetPosition ().z); // UT height

  // compute the pathloss
  double plNlos = 161.04 - 7.1 * log10 (m_w) + 7.5 * log10 (m_h) - (24.37 - 3.7 * pow ((m_h / hBs), 2)) * log10 (hBs) + (43.42 - 3.1 * log10 (hBs)) * (log10 (distance3D) - 3.0) + 20.0 * log10 (m_frequency / 1e9) - (3.2 * pow (log10 (11.75 * hUt), 2) - 4.97);

  double loss = std::max (GetLossLos (a, b), plNlos);

  // add the shadow fading
  if (m_shadowingEnabled)
    {
      loss += m_normRandomVariable->GetValue () * 8.0;
    }

  NS_LOG_DEBUG ("Loss " << loss);

  return loss;
}

double
ThreeGppRmaPropagationLossModel::GetBsHeight (double za, double zb) const
{
  NS_LOG_FUNCTION (this);

  // the RMa scenario specifies 10 <= hBs <= 150 (see 3GPP TR 38.901, Table 7.4.1-1)
  double hBs = 0.0;
  if (za >= 10.0 && za <= 150.0)
    {
      hBs = za;
    }
  else if (zb >= 10.0 && zb <= 150.0)
    {
      hBs = zb;
    }
  else
    {
      // NOTE if the height of the nodes are set following the validity ranges
      // specified in 3GPP TR 38.901, we enter in this branch only in case
      // we need to compute the PL between UT-UT (interference).
      // 3GPP TR 38.901 does not specify how to compute the PL for this kind
      // of link. We use the same model, but we choose hBs as close
      // as possible to the actual height of the node.

      // the node with the max height will be the BS
      double hMax = std::max (za, zb);

      // set hBS as close as possible to the height of the node
      if (hMax < 10)
        {
          hBs = 10;
        }
      else
        {
          hBs = 150;
        }
    }
  return hBs;
}

double
ThreeGppRmaPropagationLossModel::GetUtHeight (double za, double zb) const
{
  NS_LOG_FUNCTION (this);

  // the RMa scenario specifies 1 m <= hUt <= 10 m
  double hUt = 0.0;
  if (za >= 1.0 && za <= 10.0)
    {
      hUt = za;
    }
  else if (zb >= 1.0 && zb <= 10.0)
    {
      hUt = zb;
    }
  else
    {
      // NOTE if the height of the nodes are set following the validity ranges
      // specified in 3GPP TR 38.901, we enter in this branch only in case
      // we need to compute the PL between BS-BS (interference).
      // 3GPP TR 38.901 does not specify how to compute the PL for this kind
      // of link. We use the same model, but we choose hUt as close
      // as possible to the actual height of the node.

      // the node with the minimum height will be the UT
      double hMin = std::min (za, zb);

      // set hUT as close as possible to the height of the node
      if (hMin < 1.0)
        {
          hUt = 1.0;
        }
      else
        {
          hUt = 10.0;
        }
    }
  return hUt;
}

double
ThreeGppRmaPropagationLossModel::Pl1 (double frequency, double distance3D, double h, double w)
{
  double loss = 20.0 * log10 (40.0 * M_PI * distance3D * frequency / 1e9 / 3.0) + std::min (0.03 * pow (h, 1.72), 10.0) * log10 (distance3D) - std::min (0.044 * pow (h, 1.72), 14.77) + 0.002 * log10 (h) * distance3D;
  return loss;
}

int64_t
ThreeGppRmaPropagationLossModel::DoAssignStreams (int64_t stream)
{
  NS_LOG_FUNCTION (this);

  m_normRandomVariable->SetStream (stream);
  return 1;
}

// ------------------------------------------------------------------------- //

NS_OBJECT_ENSURE_REGISTERED (ThreeGppUmaPropagationLossModel);

TypeId
ThreeGppUmaPropagationLossModel::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::ThreeGppUmaPropagationLossModel")
    .SetParent<PropagationLossModel> ()
    .SetGroupName ("Propagation")
    .AddConstructor<ThreeGppUmaPropagationLossModel> ()
    .AddAttribute ("Frequency", "The centre frequency in Hz.",
                   DoubleValue (0.0),
                   MakeDoubleAccessor (&ThreeGppUmaPropagationLossModel::m_frequency),
                   MakeDoubleChecker<double> ())
    .AddAttribute ("ShadowingEnabled", "Enable/disable shadowing.",
                   BooleanValue (true),
                   MakeBooleanAccessor (&ThreeGppUmaPropagationLossModel::m_shadowingEnabled),
                   MakeBooleanChecker ())
  ;
  return tid;
}
ThreeGppUmaPropagationLossModel::ThreeGppUmaPropagationLossModel ()
  : PropagationLossModel ()
{
  NS_LOG_FUNCTION (this);

  // initialize the normal random variable
  m_normRandomVariable = CreateObject<NormalRandomVariable> ();
  m_normRandomVariable->SetAttribute ("Mean", DoubleValue (0));
  m_normRandomVariable->SetAttribute ("Variance", DoubleValue (1));
}

ThreeGppUmaPropagationLossModel::~ThreeGppUmaPropagationLossModel ()
{
  NS_LOG_FUNCTION (this);
}

void
ThreeGppUmaPropagationLossModel::SetChannelConditionModel (Ptr<ChannelConditionModel> model)
{
  NS_LOG_FUNCTION (this);
  m_channelConditionModel = model;
}

Ptr<ChannelConditionModel>
ThreeGppUmaPropagationLossModel::GetChannelConditionModel () const
{
  NS_LOG_FUNCTION (this);
  return m_channelConditionModel;
}

double
ThreeGppUmaPropagationLossModel::GetBpDistance (double hA, double hB, double distance2D) const
{
  NS_LOG_FUNCTION (this);

  // NOTE we assume hUT < 13. In this way we do not need to know the actual
  // value of hUT, which is unknown since we do not know who is the UT and
  // who is the BS.
  // With this assumption, we do not need to compute g (d2D) because +
  // c (d2D, hUt) = 0 and hE = 1 m

  // No need to compute g (d2D) (see 3GPP TR 38.901, Table 7.4.1-1, Note 1)
  // No need to compute C (hUt, d2D) (see 3GPP TR 38.901, Table 7.4.1-1, Note 1)

  // compute hE (see 3GPP TR 38.901, Table 7.4.1-1, Note 1)
  double hE = 1.0;

  // compute dBP' (see 3GPP TR 38.901, Table 7.4.1-1, Note 1)
  double distanceBp = 4 * (hA - hE) * (hB - hE) * m_frequency / M_C;

  return distanceBp;
}

double
ThreeGppUmaPropagationLossModel::DoCalcRxPower (double txPowerDbm,
                                                Ptr<MobilityModel> a,
                                                Ptr<MobilityModel> b) const
{
  NS_LOG_FUNCTION (this);

  // check if the model is initialized
  NS_ASSERT_MSG (m_frequency != 0.0, "First set the centre frequency");
  NS_ASSERT_MSG (m_frequency >= 500.0e6 && m_frequency <= 100.0e9, "Frequency should be between 0.5 and 100 GHz");

  // retrieve the channel condition
  NS_ASSERT_MSG (m_channelConditionModel, "First set the channel condition model");
  Ptr<ChannelCondition> cond = m_channelConditionModel->GetChannelCondition (a, b);

  double rxPow = txPowerDbm;
  if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::LOS)
    {
      rxPow -= GetLossLos (a, b);
      NS_LOG_DEBUG ("Channel codition is LOS, rxPower = " << rxPow);
    }
  else if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::NLOS)
    {
      rxPow -= GetLossNlos (a, b);
      NS_LOG_DEBUG ("Channel codition is NLOS, rxPower = " << rxPow);
    }
  else
    {
      NS_FATAL_ERROR ("Unknown channel condition");
    }

  return rxPow;
}

double
ThreeGppUmaPropagationLossModel::GetLossLos (Ptr<MobilityModel> a,
                                             Ptr<MobilityModel> b) const
{
  NS_LOG_FUNCTION (this);

  // compute the 2D distance between a and b
  double x = a->GetPosition ().x - b->GetPosition ().x;
  double y = a->GetPosition ().y - b->GetPosition ().y;
  double distance2D = sqrt (x * x + y * y);

  // get the heights
  double hA = a->GetPosition ().z;
  double hB = b->GetPosition ().z;

  // compute the breakpoint distance (see 3GPP TR 38.901, Table 7.4.1-1, note 5)
  // NOTE for the computation of the BP distance we assume hUT < 13 m
  double distanceBp = GetBpDistance (hA, hB, distance2D);
  NS_LOG_DEBUG ("breakpoint distance " << distanceBp);

  // compute the 3D distance between a and b
  double distance3D = CalculateDistance (a->GetPosition (), b->GetPosition ());

  // check if the distace is outside the validity range
  if (distance2D < 10.0 || distance2D > 5.0e3)
    {
      NS_LOG_WARN ("The 2D distance is outside the validity range, the pathloss value may not be accurate");
    }

  // compute the pathloss (see 3GPP TR 38.901, Table 7.4.1-1)
  double loss = 0;
  if (distance2D <= distanceBp)
    {
      // use PL1
      loss = 28.0 + 22.0 * log10 (distance3D) + 20.0 * log10 (m_frequency / 1e9);
    }
  else
    {
      // use PL2
      loss = 28.0 + 40.0 * log10 (distance3D) + 20.0 * log10 (m_frequency / 1e9) - 9.0 * log10 (pow (distanceBp, 2) + pow (hA - hB, 2));
    }

  // add the shadow fading
  if (m_shadowingEnabled)
    {
      loss += m_normRandomVariable->GetValue () * 4.0;
    }
  NS_LOG_DEBUG ("Loss " << loss);

  return loss;
}

double
ThreeGppUmaPropagationLossModel::GetLossNlos (Ptr<MobilityModel> a,
                                              Ptr<MobilityModel> b) const
{
  NS_LOG_FUNCTION (this);

  // compute the 3D distance between a and b
  double distance3D = CalculateDistance (a->GetPosition (), b->GetPosition ());

  // compute the pathloss
  // NOTE we use the Optional NLOS pathloss formula
  double loss = 32.4 + 20.0 * log10 (m_frequency / 1e9) + 30 * log10 (distance3D);

  // add the shadow fading
  if (m_shadowingEnabled)
    {
      loss += m_normRandomVariable->GetValue () * 7.8;
    }

  NS_LOG_DEBUG ("Loss " << loss);

  return loss;
}

int64_t
ThreeGppUmaPropagationLossModel::DoAssignStreams (int64_t stream)
{
  NS_LOG_FUNCTION (this);

  m_normRandomVariable->SetStream (stream);
  return 1;
}

// ------------------------------------------------------------------------- //

NS_OBJECT_ENSURE_REGISTERED (ThreeGppUmiStreetCanyonPropagationLossModel);

TypeId
ThreeGppUmiStreetCanyonPropagationLossModel::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::ThreeGppUmiStreetCanyonPropagationLossModel")
    .SetParent<PropagationLossModel> ()
    .SetGroupName ("Propagation")
    .AddConstructor<ThreeGppUmiStreetCanyonPropagationLossModel> ()
    .AddAttribute ("Frequency", "The centre frequency in Hz.",
                   DoubleValue (0.0),
                   MakeDoubleAccessor (&ThreeGppUmiStreetCanyonPropagationLossModel::m_frequency),
                   MakeDoubleChecker<double> ())
    .AddAttribute ("ShadowingEnabled", "Enable/disable shadowing.",
                   BooleanValue (true),
                   MakeBooleanAccessor (&ThreeGppUmiStreetCanyonPropagationLossModel::m_shadowingEnabled),
                   MakeBooleanChecker ())
  ;
  return tid;
}
ThreeGppUmiStreetCanyonPropagationLossModel::ThreeGppUmiStreetCanyonPropagationLossModel ()
  : PropagationLossModel ()
{
  NS_LOG_FUNCTION (this);

  // initialize the normal random variable
  m_normRandomVariable = CreateObject<NormalRandomVariable> ();
  m_normRandomVariable->SetAttribute ("Mean", DoubleValue (0));
  m_normRandomVariable->SetAttribute ("Variance", DoubleValue (1));
}

ThreeGppUmiStreetCanyonPropagationLossModel::~ThreeGppUmiStreetCanyonPropagationLossModel ()
{
  NS_LOG_FUNCTION (this);
}

void
ThreeGppUmiStreetCanyonPropagationLossModel::SetChannelConditionModel (Ptr<ChannelConditionModel> model)
{
  NS_LOG_FUNCTION (this);
  m_channelConditionModel = model;
}

Ptr<ChannelConditionModel>
ThreeGppUmiStreetCanyonPropagationLossModel::GetChannelConditionModel () const
{
  NS_LOG_FUNCTION (this);
  return m_channelConditionModel;
}

double
ThreeGppUmiStreetCanyonPropagationLossModel::GetBpDistance (double hA, double hB, double distance2D) const
{
  NS_LOG_FUNCTION (this);

  // compute hE (see 3GPP TR 38.901, Table 7.4.1-1, Note 1)
  double hE = 1.0;

  // compute dBP' (see 3GPP TR 38.901, Table 7.4.1-1, Note 1)
  double distanceBp = 4 * (hA - hE) * (hB - hE) * m_frequency / M_C;

  return distanceBp;
}

double
ThreeGppUmiStreetCanyonPropagationLossModel::DoCalcRxPower (double txPowerDbm,
                                                            Ptr<MobilityModel> a,
                                                            Ptr<MobilityModel> b) const
{
  NS_LOG_FUNCTION (this);

  // check if the model is initialized
  NS_ASSERT_MSG (m_frequency != 0.0, "First set the centre frequency");
  NS_ASSERT_MSG (m_frequency >= 500.0e6 && m_frequency <= 100.0e9, "Frequency should be between 0.5 and 100 GHz");

  // retrieve the channel condition
  NS_ASSERT_MSG (m_channelConditionModel, "First set the channel condition model");
  Ptr<ChannelCondition> cond = m_channelConditionModel->GetChannelCondition (a, b);

  double rxPow = txPowerDbm;
  if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::LOS)
    {
      rxPow -= GetLossLos (a, b);
      NS_LOG_DEBUG ("Channel codition is LOS, rxPower = " << rxPow);
    }
  else if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::NLOS)
    {
      rxPow -= GetLossNlos (a, b);
      NS_LOG_DEBUG ("Channel codition is NLOS, rxPower = " << rxPow);
    }
  else
    {
      NS_FATAL_ERROR ("Unknown channel condition");
    }

  return rxPow;
}

double
ThreeGppUmiStreetCanyonPropagationLossModel::GetLossLos (Ptr<MobilityModel> a,
                                                         Ptr<MobilityModel> b) const
{
  NS_LOG_FUNCTION (this);

  // compute the 2D distance between a and b
  double x = a->GetPosition ().x - b->GetPosition ().x;
  double y = a->GetPosition ().y - b->GetPosition ().y;
  double distance2D = sqrt (x * x + y * y);

  // get the height of the nodes
  double hA = a->GetPosition ().z;
  double hB = b->GetPosition ().z;

  // compute the breakpoint distance (see 3GPP TR 38.901, Table 7.4.1-1, note 5)
  double distanceBp = GetBpDistance (hA, hB, distance2D);
  NS_LOG_DEBUG ("breakpoint distance " << distanceBp);

  // compute the 3D distance between a and b
  double distance3D = CalculateDistance (a->GetPosition (), b->GetPosition ());

  // check if the distace is outside the validity range
  if (distance2D < 10.0 || distance2D > 5.0e3)
    {
      NS_LOG_WARN ("The 2D distance is outside the validity range, the pathloss value may not be accurate");
    }

  // compute the pathloss (see 3GPP TR 38.901, Table 7.4.1-1)
  double loss = 0;
  if (distance2D <= distanceBp)
    {
      // use PL1
      loss = 32.4 + 21.0 * log10 (distance3D) + 20.0 * log10 (m_frequency / 1e9);
    }
  else
    {
      // use PL2
      loss = 32.4 + 40.0 * log10 (distance3D) + 20.0 * log10 (m_frequency / 1e9) - 9.5 * log10 (pow (distanceBp, 2) + pow (hA - hB, 2));
    }

  // add the shadow fading
  if (m_shadowingEnabled)
    {
      loss += m_normRandomVariable->GetValue () * 4.0;
    }
  NS_LOG_DEBUG ("Loss " << loss);

  return loss;
}

double
ThreeGppUmiStreetCanyonPropagationLossModel::GetLossNlos (Ptr<MobilityModel> a,
                                                          Ptr<MobilityModel> b) const
{
  NS_LOG_FUNCTION (this);

  // compute the 3D distance between a and b
  double distance3D = CalculateDistance (a->GetPosition (), b->GetPosition ());

  // compute the pathloss
  // NOTE we use the Optional NLOS pathloss formula
  double loss = 32.4 + 20.0 * log10 (m_frequency / 1e9) + 31.9 * log10 (distance3D);

  // add the shadow fading
  if (m_shadowingEnabled)
    {
      loss += m_normRandomVariable->GetValue () * 8.2;
    }
  NS_LOG_DEBUG ("Loss " << loss);

  return loss;
}

int64_t
ThreeGppUmiStreetCanyonPropagationLossModel::DoAssignStreams (int64_t stream)
{
  NS_LOG_FUNCTION (this);

  m_normRandomVariable->SetStream (stream);
  return 1;
}

// ------------------------------------------------------------------------- //

NS_OBJECT_ENSURE_REGISTERED (ThreeGppIndoorOfficePropagationLossModel);

TypeId
ThreeGppIndoorOfficePropagationLossModel::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::ThreeGppIndoorOfficePropagationLossModel")
    .SetParent<PropagationLossModel> ()
    .SetGroupName ("Propagation")
    .AddConstructor<ThreeGppIndoorOfficePropagationLossModel> ()
    .AddAttribute ("Frequency", "The centre frequency in Hz.",
                   DoubleValue (0.0),
                   MakeDoubleAccessor (&ThreeGppIndoorOfficePropagationLossModel::m_frequency),
                   MakeDoubleChecker<double> ())
    .AddAttribute ("ShadowingEnabled", "Enable/disable shadowing.",
                   BooleanValue (true),
                   MakeBooleanAccessor (&ThreeGppIndoorOfficePropagationLossModel::m_shadowingEnabled),
                   MakeBooleanChecker ())
  ;
  return tid;
}
ThreeGppIndoorOfficePropagationLossModel::ThreeGppIndoorOfficePropagationLossModel ()
  : PropagationLossModel ()
{
  NS_LOG_FUNCTION (this);

  // initialize the normal random variable
  m_normRandomVariable = CreateObject<NormalRandomVariable> ();
  m_normRandomVariable->SetAttribute ("Mean", DoubleValue (0));
  m_normRandomVariable->SetAttribute ("Variance", DoubleValue (1));

}

ThreeGppIndoorOfficePropagationLossModel::~ThreeGppIndoorOfficePropagationLossModel ()
{
  NS_LOG_FUNCTION (this);
}

void
ThreeGppIndoorOfficePropagationLossModel::SetChannelConditionModel (Ptr<ChannelConditionModel> model)
{
  NS_LOG_FUNCTION (this);
  m_channelConditionModel = model;
}

Ptr<ChannelConditionModel>
ThreeGppIndoorOfficePropagationLossModel::GetChannelConditionModel () const
{
  NS_LOG_FUNCTION (this);
  return m_channelConditionModel;
}

double
ThreeGppIndoorOfficePropagationLossModel::DoCalcRxPower (double txPowerDbm,
                                                         Ptr<MobilityModel> a,
                                                         Ptr<MobilityModel> b) const
{
  NS_LOG_FUNCTION (this);

  // check if the model is initialized
  NS_ASSERT_MSG (m_frequency != 0.0, "First set the centre frequency");
  NS_ASSERT_MSG (m_frequency >= 500.0e6 && m_frequency <= 100.0e9, "Frequency should be between 0.5 and 100 GHz");

  // retrieve the channel condition
  NS_ASSERT_MSG (m_channelConditionModel, "First set the channel condition model");
  Ptr<ChannelCondition> cond = m_channelConditionModel->GetChannelCondition (a, b);

  double rxPow = txPowerDbm;
  if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::LOS)
    {
      rxPow -= GetLossLos (a, b);
      NS_LOG_DEBUG ("Channel codition is LOS, rxPower = " << rxPow);
    }
  else if (cond->GetLosCondition () == ChannelCondition::LosConditionValue::NLOS)
    {
      rxPow -= GetLossNlos (a, b);
      NS_LOG_DEBUG ("Channel codition is NLOS, rxPower = " << rxPow);
    }
  else
    {
      NS_FATAL_ERROR ("Unknown channel condition");
    }

  return rxPow;
}

double
ThreeGppIndoorOfficePropagationLossModel::GetLossLos (Ptr<MobilityModel> a,
                                                      Ptr<MobilityModel> b) const
{
  NS_LOG_FUNCTION (this);

  // compute the 3D distance between a and b
  double distance3D = CalculateDistance (a->GetPosition (), b->GetPosition ());

  // check if the distace is outside the validity range
  if (distance3D < 1.0 || distance3D > 150.0)
    {
      NS_LOG_WARN ("The 2D distance is outside the validity range, the pathloss value may not be accurate");
    }

  // compute the pathloss (see 3GPP TR 38.901, Table 7.4.1-1)
  double loss = 32.4 + 17.3 * log10 (distance3D) + 20.0 * log10 (m_frequency / 1e9);

  // add the shadow fading
  if (m_shadowingEnabled)
    {
      loss += m_normRandomVariable->GetValue () * 3.0;
    }
  NS_LOG_DEBUG ("Loss " << loss);

  return loss;
}

double
ThreeGppIndoorOfficePropagationLossModel::GetLossNlos (Ptr<MobilityModel> a,
                                                       Ptr<MobilityModel> b) const
{
  NS_LOG_FUNCTION (this);

  // compute the 3D distance between a and b
  double distance3D = CalculateDistance (a->GetPosition (), b->GetPosition ());

  // check if the distace is outside the validity range
  if (distance3D < 1.0 || distance3D > 150.0)
    {
      NS_LOG_WARN ("The 2D distance is outside the validity range, the pathloss value may not be accurate");
    }

  // compute the pathloss
  double plNlos = 17.3 + 38.3 * log10 (distance3D) + 24.9 * log10 (m_frequency / 1e9);
  double loss = std::max (GetLossLos (a, b), plNlos);

  // add the shadow fading
  if (m_shadowingEnabled)
    {
      loss += m_normRandomVariable->GetValue () * 8.03;
    }
  NS_LOG_DEBUG ("Loss " << loss);

  return loss;
}

int64_t
ThreeGppIndoorOfficePropagationLossModel::DoAssignStreams (int64_t stream)
{
  NS_LOG_FUNCTION (this);

  m_normRandomVariable->SetStream (stream);
  return 1;
}

} // namespace ns3
