/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright 2020 National Technology & Engineering Solutions of Sandia,
 * LLC (NTESS). Under the terms of Contract DE-NA0003525 with NTESS,
 * the U.S. Government retains certain rights in this software.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301,
 * USA.
 *
 */

/* DESCRIPTION:
 * This test is intended to test the basic functionality of the PositionAware class
 * We create two nodes and install mobility models on them. One of the nodes is moving
 * a specific speed and the other is stationary. We expect the mobile to node
 * to trigger the position change callback and the stationary node to trigger the timeout.
 * We also expect that each node will NOT trigger the unintended callback. */

#include "ns3/config.h"
#include "ns3/constant-velocity-mobility-model.h"
#include "ns3/mobility-helper.h"
#include "ns3/mobility-model.h"
#include "ns3/nstime.h"
#include "ns3/position-aware-helper.h"
#include "ns3/position-aware.h"
#include "ns3/string.h"
#include "ns3/vector.h"
#include <iostream>
using namespace ns3;

/** An example/test class that utilizes position-aware */

NS_LOG_COMPONENT_DEFINE ("PositionChangeTest");

class PositionChange
{
protected:
  using ThisType = PositionChange; ///< type of this

public:
  /** callback for tracking position changes
   * @param _position_aware The PositionAware that triggered the callback */
  void PositionChangeCallback (Ptr<const PositionAware> _position_aware);
  /** callback for tracking timeouts
   * @param _position_aware The PositionAware that triggered the callback */
  void TimeoutCallback (Ptr<const PositionAware> _position_aware);

  /** Sets up the simulation */
  void Create ();
  /** Runs the simulation */
  void Run ();

  Vector3D m_lastPosition;  ///< tracks the last position of node in question
  Time m_lastTime;          ///< tracks the last time a node moved
  NodeContainer m_nodes;    ///< nodes to be used
};

int
main (int argc, char **argv)
{
  PositionChange test;
  test.Create ();
  test.Run ();
  return 0;
}

void
PositionChange::Create ()
{
  NS_LOG_FUNCTION (this);
  NS_LOG_DEBUG ("Creating Nodes");
  m_nodes.Create (2);

  NS_LOG_DEBUG ("Installing Mobility");
  MobilityHelper mobility;
  mobility.SetPositionAllocator ("ns3::GridPositionAllocator");
  mobility.SetMobilityModel ("ns3::ConstantPositionMobilityModel");
  mobility.Install (m_nodes.Get (0));
  mobility.SetMobilityModel ("ns3::ConstantVelocityMobilityModel");
  mobility.Install (m_nodes.Get (1));
  m_nodes.Get (1)->GetObject<ConstantVelocityMobilityModel> ()->SetVelocity (
    ns3::Vector3D (100.0, 0.0, 0.0));

  NS_LOG_DEBUG ("Install Position Aware");
  /* We want to create a position aware object that notifies us when the object has
   * moved by 50. If it fails to do so in 4 seconds, it notifies us that it timed out. */
  PositionAwareHelper position_aware (Seconds (4), 50.0);
  // Install this position aware on two distinct nodes, one that is moving and one that is not
  position_aware.Install (m_nodes);

  NS_LOG_DEBUG ("Connecting Callbacks");
  // Here we connect the callback that we expect to be called
  m_nodes.Get (0)->GetObject<PositionAware> ()->TraceConnectWithoutContext (
    "Timeout", MakeCallback (&ThisType::TimeoutCallback, this));
  m_nodes.Get (1)->GetObject<PositionAware> ()->TraceConnectWithoutContext (
    "PositionChange", MakeCallback (&ThisType::PositionChangeCallback, this));

  // Then we connect the callbacks that would be considered an error if they get called.
  m_nodes.Get (1)->GetObject<PositionAware> ()->TraceConnectWithoutContext (
    "Timeout", MakeCallback (&ThisType::TimeoutCallback, this));
  m_nodes.Get (0)->GetObject<PositionAware> ()->TraceConnectWithoutContext (
    "PositionChange", MakeCallback (&ThisType::PositionChangeCallback, this));

  m_lastPosition = m_nodes.Get (1)->GetObject<MobilityModel> ()->GetPosition ();
  m_lastTime = ns3::Time ("0s");
}

void
PositionChange::Run ()
{
  NS_LOG_FUNCTION (this);
  Simulator::Stop (Seconds (12));
  Simulator::Run ();
  Simulator::Destroy ();
}

void
PositionChange::PositionChangeCallback (Ptr<const PositionAware> _position_aware)
{
  NS_LOG_FUNCTION (this);
  Ptr<Node> node = _position_aware->GetObject<Node> ();
  Ptr<MobilityModel> mobility = _position_aware->GetObject<MobilityModel> ();
  NS_LOG_DEBUG ("[Node " << node->GetId () << "]" << " Position Change: " << mobility->GetPosition () );
  if (50.0 != CalculateDistance (m_lastPosition, mobility->GetPosition ()))
    {
      NS_FATAL_ERROR ("Position change error");
    }
  m_lastPosition = mobility->GetPosition ();
}

void
PositionChange::TimeoutCallback (Ptr<const PositionAware> _position_aware)
{
  NS_LOG_FUNCTION (this);
  Ptr<Node> node = _position_aware->GetObject<Node> ();
  Ptr<MobilityModel> mobility = _position_aware->GetObject<MobilityModel> ();
  NS_LOG_DEBUG ("[Node " << node->GetId () << "]" << " Position Change: " << mobility->GetPosition () );

  if (Seconds (4) != Simulator::Now () - m_lastTime)
    {
      NS_FATAL_ERROR ("Timeout at wrong time");
    }
  m_lastTime = Simulator::Now ();
}
