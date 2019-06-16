/* -*-  Mode: C++; c-file-style: "gnu"; indent-tabs-mode:nil; -*- */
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
 */
#include "mm1-queue-header.h"

namespace ns3 {

NS_OBJECT_ENSURE_REGISTERED (Mm1QueueHeader);


Mm1QueueHeader::Mm1QueueHeader ()
{
}

Mm1QueueHeader::~Mm1QueueHeader ()
{
}

TypeId
Mm1QueueHeader::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::Mm1QueueHeader")
    .SetParent<Header> ()
    .AddConstructor<Mm1QueueHeader> ();
  return tid;
}

TypeId
Mm1QueueHeader::GetInstanceTypeId (void) const
{
  return GetTypeId ();
}

void
Mm1QueueHeader::SetTimestamp (Time timestamp)
{
  m_timestamp = timestamp;
}

Time
Mm1QueueHeader::GetTimestamp (void) const
{
  return m_timestamp;
}

void
Mm1QueueHeader::Print (std::ostream &os) const
{
  os << "  Timestamp (s) " << m_timestamp.GetSeconds ();
}

uint32_t
Mm1QueueHeader::GetSerializedSize (void) const
{
  return 8;
}


void
Mm1QueueHeader::Serialize (Buffer::Iterator start) const
{
  Buffer::Iterator i = start;
  i.WriteU64 (m_timestamp.GetNanoSeconds ());
}

uint32_t
Mm1QueueHeader::Deserialize (Buffer::Iterator start)
{

  Buffer::Iterator i = start;
  m_timestamp = NanoSeconds (i.ReadU64 ());
  return i.GetDistanceFrom (start);
}

} //namespace ns3


