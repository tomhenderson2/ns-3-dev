/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
* Copyright (c) 2021 Charles Pandian, ProjectGuideline.com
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
* Author: Charles Pandian<igs3000@gmail.com>
* Insprired from: ConstantPositionMobilityModel of ns-3 by Mathieu Lacage
*                  and circle function logic of circle mobility model of Omnet++ by Andras Varga
*/
#include "circle-mobility-model.h"
#include <ns3/double.h>
#include <ns3/boolean.h>
namespace ns3 {

NS_LOG_COMPONENT_DEFINE ("CircleMobilityModel");
NS_OBJECT_ENSURE_REGISTERED (CircleMobilityModel);

TypeId
CircleMobilityModel::GetTypeId (void)
{
  static TypeId tid =
      TypeId ("ns3::CircleMobilityModel")
          .SetParent<MobilityModel> ()
          .SetGroupName ("Mobility")
          .AddConstructor<CircleMobilityModel> ()
          .AddAttribute ("InitializeRandom",
                         "If true, use random variables (defined in other attributes) to initialize Radius, StartAngle, Speed, and Clockwise. "
                         "If false, initialize to the constants defined in the parameter attributes. ",
                         BooleanValue (false),  // or could be default true
                         MakeBooleanAccessor (&CircleMobilityModel::m_initializeRandom),
                         MakeBooleanChecker ())
          .AddAttribute ("Origin", 
                         "Origin for circular motion. CircleMobilityModel::SetPosition () "
                         "may override this value before initialization",
                         VectorValue (Vector (0, 0, 0)),
                         MakeVectorAccessor (&CircleMobilityModel::SetOrigin,
                                             &CircleMobilityModel::GetOrigin),
                         MakeVectorChecker ())
          .AddAttribute ("Radius", "Radius (m) for circular motion",
                         DoubleValue (0),
                         MakeDoubleAccessor (&CircleMobilityModel::SetRadius,
                                             &CircleMobilityModel::GetRadius),
                         MakeDoubleChecker ())
          .AddAttribute ("StartAngle", "Start angle (degrees) for circular motion",
                         DoubleValue (0),
                         MakeDoubleAccessor (&CircleMobilityModel::SetStartAngle,
                                             &CircleMobilityModel::GetStartAngle),
                         MakeDoubleChecker ())
          .AddAttribute ("Speed", "Speed (m/s) for circular motion",
                         DoubleValue (0),
                         MakeDoubleAccessor (&CircleMobilityModel::SetSpeed,
                                             &CircleMobilityModel::GetSpeed),
                         MakeDoubleChecker (0,))
          .AddAttribute ("Clockwise", "The direction of circular movement", 
                         BooleanValue (false),
                         MakeBooleanAccessor (&CircleMobilityModel::SetClockwise,
                                              &CircleMobilityModel::GetClockwise),
                         MakeBooleanChecker ())
          .AddAttribute ("RadiusRandomVariable",
                         "A random variable used to pick the radius (m).",
                         StringValue ("ns3::UniformRandomVariable[Min=100.0|Max=1500.0]"),
                         MakePointerAccessor (&CircleMobilityModel::m_radiusRv),
                         MakePointerChecker<RandomVariableStream> ());
          .AddAttribute ("StartAngleRandomVariable",
                         "A random variable used to pick the start angle (degrees).",
                         StringValue ("ns3::UniformRandomVariable[Min=0.0|Max=360.0]"),
                         MakePointerAccessor (&CircleMobilityModel::m_startAngleRv),
                         MakePointerChecker<RandomVariableStream> ());
          .AddAttribute ("SpeedRandomVariable",
                         "A random variable used to pick the speed (m/s).",
                         StringValue ("ns3::UniformRandomVariable[Min=0.0|Max=100.0]"),
                         MakePointerAccessor (&CircleMobilityModel::m_speedRv),
                         MakePointerChecker<RandomVariableStream> ());
          .AddAttribute ("ClockwiseRandomVariable",
                         "A random variable used to select clockwise (true) or counter-clockwise (false) direction." 
                         StringValue ("ns3::BernoulliRandomVariable[Mean=0.5]"),
                         MakePointerAccessor (&CircleMobilityModel::m_clockwiseRv),
                         MakePointerChecker<BernoulliRandomVariable> ());
      ;
  return tid;
}

CircleMobilityModel::CircleMobilityModel ()
{
  NS_LOG_FUNCTION (this);
}

/*
 * In the function DoGetPosition, the position of the object at the circle 
 * will be calculated by the circle function
*
* This calculations are inspired from and circle function logic of circle mobility model of Omnet++ by Andras Varga
* In Omnet++, they did radian-degree conversions
* But here we are doing the angle math in degrees only
 */

Vector
CircleMobilityModel::DoGetPosition (void) const
{ 
  Time now = Simulator::Now ();
  NS_ASSERT (m_lastUpdate <= now);
  m_lastUpdate = now;
  double direction = m_clockwise ? 1 : -1;
  double angle = m_startAngle + ((direction * m_speed / m_radius) * now.GetSeconds ());
  double cosAngle = cos (angle);
  double sinAngle = sin (angle);
  return Vector (m_origin.x + m_radius * cosAngle, m_origin.y + m_radius * sinAngle, m_origin.z);
}

Vector
CircleMobilityModel::DoGetPositionWithReference (const Vector& referencePosition) const
{
  // TODO: Implement something here if needed for HierarchicalMobility
}

void
CircleMobilityModel::DoSetPosition (const Vector &position)
{
  NS_LOG_FUNCTION (this << position);
  if (!IsInitialized ())
    {
      m_origin = position;
    }
  else
    {
      NS_FATAL_ERROR ("This model does not support SetPosition () after initialization");
    }
}

void
CircleMobilityModel::DoInitialize (void)
{ 
  NS_LOG_FUNCTION (this);
  if (m_initializeRandom)
    {
      //
      // Set m_radius, m_startAngle, m_speed, m_clockwise from random variables
      // that were configured in the other attributes
      // 
    }
  else
    {
      // Do nothing; the variables will have been set from attributes
    }
  MobilityModel::DoInitialize ();
  NotifyCourseChange ();
}

void
CircleMobilityModel::SetOrigin (Vector v)
{
  NS_LOG_FUNCTION (this << v);
  if (!IsInitialized ())
    {
      m_origin = v;
    }
  else
    {
      // Implement policy for changing origin after initialization.
      // If allowed, make sure that GetPosition and GetVelocity will
      // continue to deliver the right answer, and make sure to call
      // NotifyCourseChange ();
    }
}

Vector
CircleMobilityModel::GetOrigin (void) const
{
  return m_origin;
}

// Add similar set/get for other variables

/*
 * In the function DoGetVelocity, the velocity of the object at the circle 
 * will be calculated 
*
* This calculations are inspired from  mobility Model of Omnet++ by Andras Varga
* In Omnet++, they did radian-degree conversions 
* But here we are doing the angle math in degrees only
 */
Vector
CircleMobilityModel::DoGetVelocity (void) const
{
  Time now = Simulator::Now ();
  NS_ASSERT (m_lastUpdate <= now);
  m_lastUpdate = now;
  double direction = m_clockwise ? 1 : -1;
  double angle = m_startAngle + ((direction * m_speed / m_radius) * now.GetSeconds ());
  double cosAngle = cos (angle);
  double sinAngle = sin (angle);
  return Vector (-sinAngle * m_speed, cosAngle * m_speed, 0.0);
}

int64_t
CircleMobilityModel::AssignStreams (int64_t stream)
{
  NS_LOG_FUNCTION (this << stream);
  m_radiusRv->SetStream (stream++);
  m_startingAngleRv->SetStream (stream++);
  m_speedRv->SetStream (stream++);
  m_clockwiseRv->SetStream (stream++);
  return stream;
}

} // namespace ns3
