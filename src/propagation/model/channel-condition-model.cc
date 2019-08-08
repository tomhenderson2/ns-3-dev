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

#include "channel-condition-model.h"
#include "ns3/log.h"
#include "ns3/double.h"
#include "ns3/mobility-model.h"
#include "ns3/mobility-building-info.h"
#include "ns3/building-list.h"
#include <cmath>
#include "ns3/node.h"
#include "ns3/simulator.h"

namespace ns3 {

NS_LOG_COMPONENT_DEFINE ("ChannelConditionModel");

// ------------------------------------------------------------------------- //
NS_OBJECT_ENSURE_REGISTERED (ChannelCondition);

TypeId
ChannelCondition::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::ChannelCondition")
    .SetParent<Object> ()
    .SetGroupName ("Propagation")
  ;
  return tid;
}

ChannelCondition::ChannelCondition ()
{
}

ChannelCondition::~ChannelCondition ()
{
}

ChannelCondition::LosConditionValue
ChannelCondition::GetLosCondition ()
{
  return m_losCondition;
}

void
ChannelCondition::SetLosCondition (LosConditionValue cond)
{
  m_losCondition = cond;
}

// ------------------------------------------------------------------------- //

NS_OBJECT_ENSURE_REGISTERED (ChannelConditionModel);

TypeId
ChannelConditionModel::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::ChannelConditionModel")
    .SetParent<Object> ()
    .SetGroupName ("Propagation")
  ;
  return tid;
}

ChannelConditionModel::ChannelConditionModel ()
{
}

ChannelConditionModel::~ChannelConditionModel ()
{
}

// ------------------------------------------------------------------------- //

NS_OBJECT_ENSURE_REGISTERED (ThreeGppChannelConditionModel);

TypeId
ThreeGppChannelConditionModel::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::ThreeGppChannelConditionModel")
    .SetParent<ChannelConditionModel> ()
    .SetGroupName ("Propagation")
    .AddAttribute ("UpdatePeriod", "Update the shadow fading after this time.",
                   TimeValue (MilliSeconds (100.0)),
                   MakeTimeAccessor (&ThreeGppChannelConditionModel::m_updatePeriod),
                   MakeTimeChecker ())
  ;
  return tid;
}

ThreeGppChannelConditionModel::ThreeGppChannelConditionModel ()
  : ChannelConditionModel ()
{
  m_uniformVar = CreateObject<UniformRandomVariable> ();
  m_uniformVar->SetAttribute ("Min", DoubleValue (0));
  m_uniformVar->SetAttribute ("Max", DoubleValue (1));
}

ThreeGppChannelConditionModel::~ThreeGppChannelConditionModel ()
{
}

Ptr<ChannelCondition>
ThreeGppChannelConditionModel::GetChannelCondition (Ptr<const MobilityModel> a,
                                                    Ptr<const MobilityModel> b)
{
  Ptr<ChannelCondition> cond;

  // get the key for this channel
  uint32_t key = GetKey (a, b);

  bool notFound = false; // indicates if the channel condition is not present in the map
  bool update = false; // indicates if the channel condition has to be updated

  // look for the channel condition in m_channelConditionMap
  if (m_channelConditionMap.find (key) != m_channelConditionMap.end ())
  {
    NS_LOG_DEBUG ("found the channel condition in the map");
    cond = m_channelConditionMap.at (key).m_condition;

    // check if it has to be updated
    if (m_updatePeriod.GetNanoSeconds () != 0.0 && Simulator::Now () - m_channelConditionMap.at (key).m_generatedTime > m_updatePeriod)
    {
      NS_LOG_DEBUG ("it has to be updated");
      update = true;
    }
  }
  else
  {
    NS_LOG_DEBUG ("channel condition not found");
    notFound = true;
  }

  // if the channel condition was not found or if it has to be updated
  // generate a new channel condition
  if (notFound || update)
  {
    // compute the LOS probability (see 3GPP TR 38.901, Sec. 7.4.2)
    double pLos = ComputePlos (a, b);

    // draw a random value
    double pRef = m_uniformVar->GetValue ();

    // get the channel condition
    cond = CreateObject<ChannelCondition> ();
    if (pRef <= pLos)
    {
      // LOS
      cond->SetLosCondition (ChannelCondition::LosConditionValue::LOS);
    }
    else
    {
      // NLOS
      cond->SetLosCondition (ChannelCondition::LosConditionValue::NLOS);
    }

    // store the channel condition in m_channelConditionMap
    Item mapItem;
    mapItem.m_condition = cond;
    mapItem.m_generatedTime = Simulator::Now ();
    m_channelConditionMap [key] = mapItem;
  }

  return cond;
}

int64_t
ThreeGppChannelConditionModel::AssignStreams (int64_t stream)
{
  m_uniformVar->SetStream (stream);
  return 1;
}

double
ThreeGppChannelConditionModel::Calculate2dDistance (Vector a, Vector b)
{
  double x = a.x - b.x;
  double y = a.y - b.y;
  double distance2D = sqrt (x * x + y * y);

  return distance2D;
}

uint32_t
ThreeGppChannelConditionModel::GetKey (Ptr<const MobilityModel> a, Ptr<const MobilityModel> b)
{
  // use the nodes ids to obtain an unique key for the channel between a and b
  // sort the nodes ids so that the key is reciprocal
  uint32_t x1 = std::min (a->GetObject<Node> ()->GetId (), b->GetObject<Node> ()->GetId ());
  uint32_t x2 = std::max (a->GetObject<Node> ()->GetId (), b->GetObject<Node> ()->GetId ());

  // use the cantor function to obtain the key
  uint32_t key = (((x1 + x2) * (x1 + x2 + 1)) / 2) + x2;

  return key;
}

// ------------------------------------------------------------------------- //

NS_OBJECT_ENSURE_REGISTERED (ThreeGppRmaChannelConditionModel);

TypeId
ThreeGppRmaChannelConditionModel::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::ThreeGppRmaChannelConditionModel")
    .SetParent<ThreeGppChannelConditionModel> ()
    .SetGroupName ("Propagation")
    .AddConstructor<ThreeGppRmaChannelConditionModel> ()
  ;
  return tid;
}

ThreeGppRmaChannelConditionModel::ThreeGppRmaChannelConditionModel ()
  : ThreeGppChannelConditionModel ()
{
}

ThreeGppRmaChannelConditionModel::~ThreeGppRmaChannelConditionModel ()
{
}

double
ThreeGppRmaChannelConditionModel::ComputePlos (Ptr<const MobilityModel> a,
                                               Ptr<const MobilityModel> b)
{
  // compute the 2D distance between a and b
  double distance2D = Calculate2dDistance (a->GetPosition (), b->GetPosition ());

  // compute the LOS probability (see 3GPP TR 38.901, Sec. 7.4.2)
  double pLos = 0.0;
  if (distance2D <= 10.0)
    {
      pLos = 1.0;
    }
  else
    {
      pLos = exp (-(distance2D - 10.0) / 1000.0);
    }

  return pLos;
}

// ------------------------------------------------------------------------- //

NS_OBJECT_ENSURE_REGISTERED (ThreeGppUmaChannelConditionModel);

TypeId
ThreeGppUmaChannelConditionModel::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::ThreeGppUmaChannelConditionModel")
    .SetParent<ThreeGppChannelConditionModel> ()
    .SetGroupName ("Propagation")
    .AddConstructor<ThreeGppUmaChannelConditionModel> ()
  ;
  return tid;
}

ThreeGppUmaChannelConditionModel::ThreeGppUmaChannelConditionModel ()
  : ThreeGppChannelConditionModel ()
{
}

ThreeGppUmaChannelConditionModel::~ThreeGppUmaChannelConditionModel ()
{
}

double
ThreeGppUmaChannelConditionModel::ComputePlos (Ptr<const MobilityModel> a,
                                                       Ptr<const MobilityModel> b)
{
  // compute the 2D distance between a and b
  double distance2D = Calculate2dDistance (a->GetPosition (), b->GetPosition ());

  // compute the LOS probability (see 3GPP TR 38.901, Sec. 7.4.2)
  double pLos = 0.0;
  if (distance2D <= 18.0)
    {
      pLos = 1.0;
    }
  else
    {
      // retrieve h_UT, we know that h_BS = 25
      double h_UT = 0.0;
      if (a->GetPosition ().z != 25.0)
        {
          h_UT = a->GetPosition ().z;
        }
      else
        {
          h_UT = b->GetPosition ().z;
        }

      // compute C'(h_UT)
      double c = 0.0;
      if (h_UT <= 13.0)
        {
          c = 0;
        }
      else
        {
          c = pow ((h_UT - 13.0) / 10.0, 1.5);
        }

      pLos = (18.0 / distance2D + exp (-distance2D / 63.0) * (1.0 - 18.0 / distance2D)) * (1.0 + c * 5.0 / 4.0 * pow (distance2D / 100.0, 3.0) * exp (-distance2D / 150.0));
    }

  return pLos;
}

// ------------------------------------------------------------------------- //

NS_OBJECT_ENSURE_REGISTERED (ThreeGppUmiStreetCanyonChannelConditionModel);

TypeId
ThreeGppUmiStreetCanyonChannelConditionModel::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::ThreeGppUmiStreetCanyonChannelConditionModel")
    .SetParent<ThreeGppChannelConditionModel> ()
    .SetGroupName ("Propagation")
    .AddConstructor<ThreeGppUmiStreetCanyonChannelConditionModel> ()
  ;
  return tid;
}

ThreeGppUmiStreetCanyonChannelConditionModel::ThreeGppUmiStreetCanyonChannelConditionModel ()
  : ThreeGppChannelConditionModel ()
{
}

ThreeGppUmiStreetCanyonChannelConditionModel::~ThreeGppUmiStreetCanyonChannelConditionModel ()
{
}

double
ThreeGppUmiStreetCanyonChannelConditionModel::ComputePlos (Ptr<const MobilityModel> a,
                                                                   Ptr<const MobilityModel> b)
{
  // compute the 2D distance between a and b
  double distance2D = Calculate2dDistance (a->GetPosition (), b->GetPosition ());

  // compute the LOS probability (see 3GPP TR 38.901, Sec. 7.4.2)
  double pLos = 0.0;
  if (distance2D <= 18.0)
    {
      pLos = 1.0;
    }
  else
    {
      pLos = 18.0 / distance2D + exp (-distance2D / 36.0) * (1.0 - 18.0 / distance2D);
    }

  return pLos;
}

// ------------------------------------------------------------------------- //

NS_OBJECT_ENSURE_REGISTERED (ThreeGppIndoorMixedOfficeChannelConditionModel);

TypeId
ThreeGppIndoorMixedOfficeChannelConditionModel::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::ThreeGppIndoorMixedOfficeChannelConditionModel")
    .SetParent<ThreeGppChannelConditionModel> ()
    .SetGroupName ("Propagation")
    .AddConstructor<ThreeGppIndoorMixedOfficeChannelConditionModel> ()
  ;
  return tid;
}

ThreeGppIndoorMixedOfficeChannelConditionModel::ThreeGppIndoorMixedOfficeChannelConditionModel ()
  : ThreeGppChannelConditionModel ()
{
}

ThreeGppIndoorMixedOfficeChannelConditionModel::~ThreeGppIndoorMixedOfficeChannelConditionModel ()
{
}

double
ThreeGppIndoorMixedOfficeChannelConditionModel::ComputePlos (Ptr<const MobilityModel> a,
                                                                     Ptr<const MobilityModel> b)
{
  // compute the 2D distance between a and b
  double distance2D = Calculate2dDistance (a->GetPosition (), b->GetPosition ());

  // compute the LOS probability (see 3GPP TR 38.901, Sec. 7.4.2)
  double pLos = 0.0;
  if (distance2D <= 1.2)
    {
      pLos = 1.0;
    }
  else if (distance2D > 1.2 && distance2D < 6.5)
    {
      pLos = exp (-(distance2D - 1.2) / 4.7);
    }
  else
    {
      pLos = exp (-(distance2D - 6.5) / 32.6) * 0.32;
    }

  return pLos;
}

// ------------------------------------------------------------------------- //

NS_OBJECT_ENSURE_REGISTERED (ThreeGppIndoorOpenOfficeChannelConditionModel);

TypeId
ThreeGppIndoorOpenOfficeChannelConditionModel::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::ThreeGppIndoorOpenOfficeChannelConditionModel")
    .SetParent<ThreeGppChannelConditionModel> ()
    .SetGroupName ("Propagation")
    .AddConstructor<ThreeGppIndoorOpenOfficeChannelConditionModel> ()
  ;
  return tid;
}

ThreeGppIndoorOpenOfficeChannelConditionModel::ThreeGppIndoorOpenOfficeChannelConditionModel ()
  : ThreeGppChannelConditionModel ()
{
}

ThreeGppIndoorOpenOfficeChannelConditionModel::~ThreeGppIndoorOpenOfficeChannelConditionModel ()
{
}

double
ThreeGppIndoorOpenOfficeChannelConditionModel::ComputePlos (Ptr<const MobilityModel> a,
                                                                    Ptr<const MobilityModel> b)
{
  // compute the 2D distance between a and b
  double distance2D = Calculate2dDistance (a->GetPosition (), b->GetPosition ());

  // compute the LOS probability (see 3GPP TR 38.901, Sec. 7.4.2)
  double pLos = 0.0;
  if (distance2D <= 5.0)
    {
      pLos = 1.0;
    }
  else if (distance2D > 5.0 && distance2D <= 49.0)
    {
      pLos = exp (-(distance2D - 5.0) / 70.8);
    }
  else
    {
      pLos = exp (-(distance2D - 49.0) / 211.7) * 0.54;
    }

  return pLos;
}

// ------------------------------------------------------------------------- //

NS_OBJECT_ENSURE_REGISTERED (BuildingsChannelConditionModel);

TypeId
BuildingsChannelConditionModel::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::BuildingsChannelConditionModel")
    .SetParent<ChannelConditionModel> ()
    .SetGroupName ("Propagation")
    .AddConstructor<BuildingsChannelConditionModel> ()
  ;
  return tid;
}

BuildingsChannelConditionModel::BuildingsChannelConditionModel ()
  : ChannelConditionModel ()
{
}

BuildingsChannelConditionModel::~BuildingsChannelConditionModel ()
{
}

Ptr<ChannelCondition>
BuildingsChannelConditionModel::GetChannelCondition (Ptr<const MobilityModel> a,
                                                     Ptr<const MobilityModel> b)
{
  Ptr<MobilityBuildingInfo> a1 = a->GetObject<MobilityBuildingInfo> ();
  Ptr<MobilityBuildingInfo> b1 = b->GetObject<MobilityBuildingInfo> ();
  NS_ASSERT_MSG ((a1 != 0) && (b1 != 0), "BuildingsChannelConditionModel only works with MobilityBuildingInfo");

  Ptr<ChannelCondition> cond = CreateObject<ChannelCondition> ();

  // NOTE The IsOutdoor and IsIndoor function is only based on the initial node
  // position, it is not updated when the node is entering the building from
  // outside or vise versa.
  // See https://www.nsnam.org/bugzilla/show_bug.cgi?id=3018
  if (a1->IsOutdoor () && b1->IsOutdoor ())
    {
      // The outdoor case, determine LOS/NLOS
      // The channel condition should be NLOS if the line intersect one of the buildings, otherwise LOS
      bool intersect = IsWithinLineOfSight (a->GetPosition (), b->GetPosition ());
      if (!intersect)
        {
          cond->SetLosCondition (ChannelCondition::LosConditionValue::LOS);
        }
      else
        {
          cond->SetLosCondition (ChannelCondition::LosConditionValue::NLOS);
        }

    }
  else if (a1->IsIndoor () && b1->IsIndoor ())
    {
      // Indoor case, determine is the two nodes are inside the same building
      // or not
      if (a1->GetBuilding () == b1->GetBuilding ())
        {
          cond->SetLosCondition (ChannelCondition::LosConditionValue::LOS);
        }
      else
        {
          cond->SetLosCondition (ChannelCondition::LosConditionValue::NLOS);
        }
    }
  else //outdoor to indoor case
    {
      cond->SetLosCondition (ChannelCondition::LosConditionValue::NLOS);
    }

  return cond;
}

bool
BuildingsChannelConditionModel::IsWithinLineOfSight (Vector L1, Vector L2 ) const
{
  for (BuildingList::Iterator bit = BuildingList::Begin (); bit != BuildingList::End (); ++bit)
    {
      Box boundaries = (*bit)->GetBoundaries ();

      Vector boxSize (0.5 * (boundaries.xMax - boundaries.xMin),
                      0.5 * (boundaries.yMax - boundaries.yMin),
                      0.5 * (boundaries.zMax - boundaries.zMin));
      Vector boxCenter (boundaries.xMin + boxSize.x,
                        boundaries.yMin + boxSize.y,
                        boundaries.zMin + boxSize.z);

      // Put line in box space
      Vector LB1 (L1.x - boxCenter.x, L1.y - boxCenter.y, L1.z - boxCenter.z);
      Vector LB2 (L2.x - boxCenter.x, L2.y - boxCenter.y, L2.z - boxCenter.z);

      // Get line midpoint and extent
      Vector LMid (0.5 * (LB1.x + LB2.x), 0.5 * (LB1.y + LB2.y), 0.5 * (LB1.z + LB2.z));
      Vector L (LB1.x - LMid.x, LB1.y - LMid.y, LB1.z - LMid.z);
      Vector LExt ( abs (L.x), abs (L.y), abs (L.z) );

      // Use Separating Axis Test
      // Separation vector from box center to line center is LMid, since the line is in box space
      // If the line did not intersect this building, jump to the next building.
      if ( abs ( LMid.x ) > boxSize.x + LExt.x )
        {
          continue;
        }
      if ( abs ( LMid.y ) > boxSize.y + LExt.y )
        {
          continue;
        }
      if ( abs ( LMid.z ) > boxSize.z + LExt.z )
        {
          continue;
        }
      // Crossproducts of line and each axis
      if ( abs ( LMid.y * L.z - LMid.z * L.y)  >  (boxSize.y * LExt.z + boxSize.z * LExt.y) )
        {
          continue;
        }
      if ( abs ( LMid.x * L.z - LMid.z * L.x)  >  (boxSize.x * LExt.z + boxSize.z * LExt.x) )
        {
          continue;
        }
      if ( abs ( LMid.x * L.y - LMid.y * L.x)  >  (boxSize.x * LExt.y + boxSize.y * LExt.x) )
        {
          continue;
        }

      // No separating axis, the line intersects
      // If the line intersect this building, return true.
      return true;
    }
  return false;
}

int64_t
BuildingsChannelConditionModel::AssignStreams (int64_t stream)
{
  return 0;
}

} // end namespace ns3
