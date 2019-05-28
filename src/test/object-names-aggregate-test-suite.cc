/*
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
 * Author:  Jared Dulmage
 */

// This is a testcase for issue #57 of ns-3-dev GitLab.com issue tracker
// In some cases prior to ns-3.30, although a node object is named, it can
// change during the execution of the program.

#include <iostream>
#include "ns3/object.h"
#include "ns3/node.h"
#include "ns3/uinteger.h"
#include "ns3/ipv4-l3-protocol.h"
#include "ns3/names.h"
#include "ns3/config.h"
#include "ns3/test.h"
#include "ns3/log.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("ObjectNamesAggregateTestSuite");

class ObjectNamesAggregateTestCase : public TestCase
{
public:
  ObjectNamesAggregateTestCase ();
  virtual ~ObjectNamesAggregateTestCase ();

private:
  virtual void DoRun (void);
};

// Add some help text to this case to describe what it is intended to test
ObjectNamesAggregateTestCase::ObjectNamesAggregateTestCase ()
  : TestCase ("Check whether object names work correctly with aggregation")
{
}

ObjectNamesAggregateTestCase::~ObjectNamesAggregateTestCase ()
{
}

void
ObjectNamesAggregateTestCase::DoRun ()
{
  Ptr<Node> n = CreateObject <Node> ();
  NS_LOG_DEBUG ("NODE has address " << n);
  Ptr<Ipv4L3Protocol> ipv4 = CreateObject <Ipv4L3Protocol> ();
  NS_LOG_DEBUG ("Ipv4 has address " << ipv4);
  n->AggregateObject (ipv4);
  Names::Add ("NODE", n);
  UintegerValue val;
  std::string name;
  Config::MatchContainer matches;
  Ptr<Object> obj;
  bool found;
  matches = Config::LookupMatches ("NODE");
  obj = matches.Get (0);
  name = Names::FindName (obj);
  NS_TEST_ASSERT_MSG_EQ (name, "NODE", "Did not find Name of NODE");
  NS_TEST_ASSERT_MSG_EQ (obj->GetInstanceTypeId (), Node::GetTypeId (), "Did not find InstanceTypeId of ns3::Node");
  NS_LOG_DEBUG ((!name.empty ()? name: "NO NAME") << " has address " << obj
            << " with TypeId " << obj->GetInstanceTypeId ());
  found = obj->GetAttributeFailSafe ("Id", val);
  NS_TEST_ASSERT_MSG_EQ (found, true, "Did not find Node Id attribute");
  NS_TEST_ASSERT_MSG_EQ (val.Get (), 0, "Did not find correct Node Id");
  if (found)
    {
      NS_LOG_DEBUG ("Node Id " << val.Get ());
    }
  // GetObject() should not perturb names
  NS_LOG_DEBUG ("GetObject () called on node pointer");
  n->GetObject<Ipv4L3Protocol> ();
  matches = Config::LookupMatches ("NODE");
  obj = matches.Get (0);
  name = Names::FindName (obj);
  NS_TEST_ASSERT_MSG_EQ (name, "NODE", "Did not find Name of NODE");
  NS_TEST_ASSERT_MSG_EQ (obj->GetInstanceTypeId (), Node::GetTypeId (), "Did not find InstanceTypeId of ns3::Node");
  NS_LOG_DEBUG ((!name.empty ()? name: "NO NAME") << " has address " << obj
            << " with TypeId " << obj->GetInstanceTypeId ());
  found = obj->GetAttributeFailSafe ("Id", val);
  NS_TEST_ASSERT_MSG_EQ (found, true, "Did not find Node Id attribute");
  NS_TEST_ASSERT_MSG_EQ (val.Get (), 0, "Did not find Node Id");
  if (found)
    {
      NS_LOG_DEBUG ("Node Id " << val.Get ());
    }
}

class ObjectNamesAggregateTestSuite : public TestSuite
{
public:
  ObjectNamesAggregateTestSuite ();
};

ObjectNamesAggregateTestSuite::ObjectNamesAggregateTestSuite ()
  : TestSuite ("object-names-aggregate", UNIT)
{
  AddTestCase (new ObjectNamesAggregateTestCase, TestCase::QUICK);
}

// Do not forget to allocate an instance of this TestSuite
static ObjectNamesAggregateTestSuite objectNamesAggregateSystemTestSuite;
