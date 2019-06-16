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

#ifndef MM1_QUEUE_HEADER_H
#define MM1_QUEUE_HEADER_H

#include <ns3/header.h>
#include <ns3/nstime.h>

namespace ns3 {

/**
 */
class Mm1QueueHeader : public Header
{

public:

  Mm1QueueHeader (void);
  ~Mm1QueueHeader (void);

  /**
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);
  virtual TypeId GetInstanceTypeId (void) const;

  void SetTimestamp (Time timestamp);
  Time GetTimestamp (void) const;

  // These methods are defined in Header base class
  void Print (std::ostream &os) const;
  uint32_t GetSerializedSize (void) const;
  void Serialize (Buffer::Iterator start) const;
  uint32_t Deserialize (Buffer::Iterator start);

private:
  Time m_timestamp {Seconds (0)} ;
};

}; // namespace ns-3

#endif 
