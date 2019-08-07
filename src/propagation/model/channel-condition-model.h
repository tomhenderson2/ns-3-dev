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

#ifndef CHANNEL_CONDITION_MODEL_H
#define CHANNEL_CONDITION_MODEL_H

#include "ns3/object.h"
#include "ns3/random-variable-stream.h"
#include "ns3/vector.h"

namespace ns3 {

class MobilityModel;

/**
 * \ingroup propagation
 *
 * \brief Carries information about the channel condition
 *
 * The information about the channel condition are aggregated to instances of
 * this class.
 */
class ChannelCondition : public Object
{

public:
  enum LosConditionValue
  {
    LOS, //!< Line of Sight
    NLOS //!< Non Line of Sight
  };

  /**
   * Get the type ID.
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);

  /**
   * Constructor for the ChannelCondition class
   */
  ChannelCondition ();

  /**
   * Destructor for the ChannelCondition class
   */
  virtual ~ChannelCondition ();

  /**
   * Get the LosConditionValue contaning the information about the LOS/NLOS
   * state of the channel
   *
   * \return the LosConditionValue
   */
  LosConditionValue GetLosCondition ();

  /**
   * Set the LosConditionValue with the information about the LOS/NLOS
   * state of the channel
   *
   * \param the LosConditionValue
   */
  void SetLosCondition (LosConditionValue losCondition);

private:
  LosConditionValue m_losCondition; //!< contains the information about the LOS/NLOS state of the channel

};

/**
 * \ingroup propagation
 *
 * \brief Models the channel condition
 *
 * Computes the condition of the channel between the transmitter and the
 * receiver
 */
class ChannelConditionModel : public Object
{
public:
  /**
   * Get the type ID.
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);

  /**
   * Constructor for the ChannelConditionModel class
   */
  ChannelConditionModel ();

  /**
   * Destructor for the ChannelConditionModel class
   */
  virtual ~ChannelConditionModel ();

  /**
   * Computes the condition of the channel between a and b

   *
   * \param a mobility model
   * \param b mobility model
   * \return the condition of the channel between a and b
   */
  virtual Ptr<ChannelCondition> GetChannelCondition (Ptr<const MobilityModel> a, Ptr<const MobilityModel> b) = 0;

  /**
   * If this  model uses objects of type RandomVariableStream,
   * set the stream numbers to the integers starting with the offset
   * 'stream'. Return the number of streams (possibly zero) that
   * have been assigned.
   *
   * \param stream
   * \return the number of stream indices assigned by this model
   */
  virtual int64_t AssignStreams (int64_t stream) = 0;

  /**
  * \brief Copy constructor
  *
  * Defined and unimplemented to avoid misuse
  */
  ChannelConditionModel (const ChannelConditionModel&) = delete;

  /**
  * \brief Copy constructor
  *
  * Defined and unimplemented to avoid misuse
  * \returns
  */
  ChannelConditionModel &operator = (const ChannelConditionModel &) = delete;
};

/**
 * \ingroup propagation
 *
 * \brief Computes the channel condition for the RMa scenario
 *
 * Computes the channel condition following the specifications for the RMa
 * scenario reported in Table 7.4.2-1 of 3GPP TR 38.901
 */
class ThreeGppRmaChannelConditionModel : public ChannelConditionModel
{
public:
  /**
   * Get the type ID.
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);

  /**
   * Constructor for the ThreeGppRmaChannelConditionModel class
   */
  ThreeGppRmaChannelConditionModel ();

  /**
   * Destructor for the ThreeGppRmaChannelConditionModel class
   */
  virtual ~ThreeGppRmaChannelConditionModel () override;

  /**
   * Computes the condition of the channel between a and b.
   *
   * \param a mobility model
   * \param b mobility model
   * \return the condition of the channel between a and b
   */
  virtual Ptr<ChannelCondition> GetChannelCondition (Ptr<const MobilityModel> a, Ptr<const MobilityModel> b) override;

  /**
   * If this  model uses objects of type RandomVariableStream,
   * set the stream numbers to the integers starting with the offset
   * 'stream'. Return the number of streams (possibly zero) that
   * have been assigned.
   *
   * \param stream
   * \return the number of stream indices assigned by this model
   */
  virtual int64_t AssignStreams (int64_t stream) override;

private:
  Ptr<UniformRandomVariable> m_uniformVar; //!< uniform random variable
};

/**
 * \ingroup propagation
 *
 * \brief Computes the channel condition for the UMa scenario
 *
 * Computes the channel condition following the specifications for the UMa
 * scenario reported in Table 7.4.2-1 of 3GPP TR 38.901
 */
class ThreeGppUmaChannelConditionModel : public ChannelConditionModel
{
public:
  /**
   * Get the type ID.
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);

  /**
   * Constructor for the ThreeGppUmaChannelConditionModel class
   */
  ThreeGppUmaChannelConditionModel ();

  /**
   * Destructor for the ThreeGppUmaChannelConditionModel class
   */
  virtual ~ThreeGppUmaChannelConditionModel () override;

  /**
   * Computes the condition of the channel between a and b.
   *
   * \param a mobility model
   * \param b mobility model
   * \return the condition of the channel between a and b
   */
  virtual Ptr<ChannelCondition> GetChannelCondition (Ptr<const MobilityModel> a, Ptr<const MobilityModel> b) override;

  /**
   * If this  model uses objects of type RandomVariableStream,
   * set the stream numbers to the integers starting with the offset
   * 'stream'. Return the number of streams (possibly zero) that
   * have been assigned.
   *
   * \param stream
   * \return the number of stream indices assigned by this model
   */
  virtual int64_t AssignStreams (int64_t stream) override;

private:
  Ptr<UniformRandomVariable> m_uniformVar; //!< uniform random variable
};

/**
 * \ingroup propagation
 *
 * \brief Computes the channel condition for the UMi-Street canyon scenario
 *
 * Computes the channel condition following the specifications for the
 * UMi-Street canyon scenario reported in Table 7.4.2-1 of 3GPP TR 38.901
 */
class ThreeGppUmiStreetCanyonChannelConditionModel : public ChannelConditionModel
{
public:
  /**
   * Get the type ID.
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);

  /**
   * Constructor for the ThreeGppUmiStreetCanyonChannelConditionModel class
   */
  ThreeGppUmiStreetCanyonChannelConditionModel ();

  /**
   * Destructor for the ThreeGppUmiStreetCanyonChannelConditionModel class
   */
  virtual ~ThreeGppUmiStreetCanyonChannelConditionModel () override;

  /**
   * Computes the condition of the channel between a and b.
   *
   * \param a mobility model
   * \param b mobility model
   * \return the condition of the channel between a and b
   */
  virtual Ptr<ChannelCondition> GetChannelCondition (Ptr<const MobilityModel> a, Ptr<const MobilityModel> b) override;

  /**
   * If this  model uses objects of type RandomVariableStream,
   * set the stream numbers to the integers starting with the offset
   * 'stream'. Return the number of streams (possibly zero) that
   * have been assigned.
   *
   * \param stream
   * \return the number of stream indices assigned by this model
   */
  virtual int64_t AssignStreams (int64_t stream) override;

private:
  Ptr<UniformRandomVariable> m_uniformVar; //!< uniform random variable
};

/**
 * \ingroup propagation
 *
 * \brief Computes the channel condition for the Indoor Mixed Office scenario
 *
 * Computes the channel condition following the specifications for the
 * Indoor Mixed Office scenario reported in Table 7.4.2-1 of 3GPP TR 38.901
 */
class ThreeGppIndoorMixedOfficeChannelConditionModel : public ChannelConditionModel
{
public:
  /**
   * Get the type ID.
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);

  /**
   * Constructor for the ThreeGppIndoorMixedOfficeChannelConditionModel class
   */
  ThreeGppIndoorMixedOfficeChannelConditionModel ();

  /**
   * Destructor for the ThreeGppIndoorMixedOfficeChannelConditionModel class
   */
  virtual ~ThreeGppIndoorMixedOfficeChannelConditionModel () override;

  /**
   * Computes the condition of the channel between a and b.
   *
   * \param a mobility model
   * \param b mobility model
   * \return the condition of the channel between a and b
   */
  virtual Ptr<ChannelCondition> GetChannelCondition (Ptr<const MobilityModel> a, Ptr<const MobilityModel> b) override;

  /**
   * If this  model uses objects of type RandomVariableStream,
   * set the stream numbers to the integers starting with the offset
   * 'stream'. Return the number of streams (possibly zero) that
   * have been assigned.
   *
   * \param stream
   * \return the number of stream indices assigned by this model
   */
  virtual int64_t AssignStreams (int64_t stream) override;

private:
  Ptr<UniformRandomVariable> m_uniformVar; //!< uniform random variable
};

/**
 * \ingroup propagation
 *
 * \brief Computes the channel condition for the Indoor Open Office scenario
 *
 * Computes the channel condition following the specifications for the
 * Indoor Open Office scenario reported in Table 7.4.2-1 of 3GPP TR 38.901
 */
class ThreeGppIndoorOpenOfficeChannelConditionModel : public ChannelConditionModel
{
public:
  /**
   * Get the type ID.
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);

  /**
   * Constructor for the ThreeGppIndoorOpenOfficeChannelConditionModel class
   */
  ThreeGppIndoorOpenOfficeChannelConditionModel ();

  /**
   * Destructor for the ThreeGppIndoorOpenOfficeChannelConditionModel class
   */
  virtual ~ThreeGppIndoorOpenOfficeChannelConditionModel () override;

  /**
   * Computes the condition of the channel between a and b.
   *
   * \param a mobility model
   * \param b mobility model
   * \return the condition of the channel between a and b
   */
  virtual Ptr<ChannelCondition> GetChannelCondition (Ptr<const MobilityModel> a, Ptr<const MobilityModel> b) override;

  /**
   * If this  model uses objects of type RandomVariableStream,
   * set the stream numbers to the integers starting with the offset
   * 'stream'. Return the number of streams (possibly zero) that
   * have been assigned.
   *
   * \param stream
   * \return the number of stream indices assigned by this model
   */
  virtual int64_t AssignStreams (int64_t stream) override;

private:
  Ptr<UniformRandomVariable> m_uniformVar; //!< uniform random variable
};

/**
 * \ingroup propagation
 *
 * \brief Determines the channel condition based on the buildings deployed in the
 * scenario
 *
 * Code adapted from MmWave3gppBuildingsPropagationLossModel
 */
class BuildingsChannelConditionModel : public ChannelConditionModel
{
public:
  /**
   * Get the type ID.
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);


  /**
   * Constructor for the BuildingsChannelConditionModel class
   */
  BuildingsChannelConditionModel ();

  /**
   * Destructor for the BuildingsChannelConditionModel class
   */
  virtual ~BuildingsChannelConditionModel () override;

  /**
   * Computes the condition of the channel between a and b.
   *
   * \param a mobility model
   * \param b mobility model
   * \return the condition of the channel between a and b
   */
  virtual Ptr<ChannelCondition> GetChannelCondition (Ptr<const MobilityModel> a, Ptr<const MobilityModel> b) override;

  /**
   * If this model uses objects of type RandomVariableStream,
   * set the stream numbers to the integers starting with the offset
   * 'stream'. Return the number of streams (possibly zero) that
   * have been assigned.
   *
   * \param stream
   * \return the number of stream indices assigned by this model
   */
  virtual int64_t AssignStreams (int64_t stream) override;

private:
  /**
   * Checks if the is a building in between position L1 and position L2
   *
   * \param L1 position
   * \param L2 position
   * \return true if there is a building in between L1 and L2, false otherwise
   */
  bool IsWithinLineOfSight (Vector L1, Vector L2) const;
};

} // end ns3 namespace

#endif /* CHANNEL_CONDITION_MODEL_H */
