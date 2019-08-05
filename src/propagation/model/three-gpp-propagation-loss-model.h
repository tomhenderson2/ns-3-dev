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

#ifndef THREE_GPP_PROPAGATION_LOSS_MODEL_H
#define THREE_GPP_PROPAGATION_LOSS_MODEL_H

#include "ns3/propagation-loss-model.h"
#include "ns3/channel-condition-model.h"

namespace ns3 {

/**
 * \defgroup propagation Propagation Models
 *
 */

/**
 * \ingroup propagation
 *
 * \brief Implements the pathloss model defined in 3GPP TR 38.901, Table 7.4.1-1
 * for the RMa scenario.
 */
class ThreeGppRmaPropagationLossModel : public PropagationLossModel
{
public:
  /**
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);

  /**
   * Constructor
   */
  ThreeGppRmaPropagationLossModel ();

  /**
   * Destructor
   */
  virtual ~ThreeGppRmaPropagationLossModel () override;

  /**
   * \brief Set the channel condition model used to determine the channel
   * state (e.g., the LOS/NLOS condition)
   * \param model pointer to the channel condition model
   */
  void SetChannelConditionModel (Ptr<ChannelConditionModel> model);

  /**
   * \brief Returns the associated channel condition model
   * \return the channel condition model
   */
  Ptr<ChannelConditionModel> GetChannelConditionModel (void) const;

  /**
   * \brief Copy constructor
   *
   * Defined and unimplemented to avoid misuse
   */
  ThreeGppRmaPropagationLossModel (const ThreeGppRmaPropagationLossModel &) = delete;

  /**
   * \brief Copy constructor
   *
   * Defined and unimplemented to avoid misuse
   * \returns
   */
  ThreeGppRmaPropagationLossModel & operator = (const ThreeGppRmaPropagationLossModel &) = delete;

private:
  /**
   * Computes the received power by applying the pathloss model described in
   * 3GPP TR 38.901 for the RMa scenario
   *
   * \param txPowerDbm tx power in dBm
   * \param a tx mobility model
   * \param b rx mobility model
   * \return the rx power in dBm
   */
  virtual double DoCalcRxPower (double txPowerDbm,
                                Ptr<MobilityModel> a,
                                Ptr<MobilityModel> b) const override;

  /**
   * If this  model uses objects of type RandomVariableStream,
   * set the stream numbers to the integers starting with the offset
   * 'stream'. Return the number of streams (possibly zero) that
   * have been assigned.
   *
   * \param stream
   * \return the number of stream indices assigned by this model
   */
  virtual int64_t DoAssignStreams (int64_t stream) override;

  /**
   * \brief Computes the pathloss between a and b considering that the line of
   * sight is not obstructed
   * \param a tx mobility model
   * \param b rx mobility model
   * \return pathloss value
   */
  double GetLossLos (Ptr<MobilityModel> a, Ptr<MobilityModel> b) const;

  /**
   * \brief Computes the pathloss between a and b considering that the line of
   * sight is obstructed
   * \param a tx mobility model
   * \param b rx mobility model
   * \return pathloss value
   */
  double GetLossNlos (Ptr<MobilityModel> a, Ptr<MobilityModel> b) const;

  /**
   * \brief Sets the BS height. If the nodes' heights are not within the
   * validity range, the default values are used
   * \param za height of the first node in meters
   * \param zb height of the second node in meters
   * \return the BS height
   */
  double GetBsHeight (double za, double zb) const;

  /**
   * \brief Sets the UT height. If the nodes' heights are not within the
   * validity range, the default values are used
   * \param za height of the first node in meters
   * \param zb height of the second node in meters
   * \return the UT height
   */
  double GetUtHeight (double za, double zb) const;

  /**
   * \brief Computes the PL1 formula for the RMa scenario
   * \param frequency the operating frequency in Hz
   * \param distance3D the 3D distance between the tx and the rx nodes in meters
   * \param h the average building height in meters
   * \param h the average street width in meters
   * \return result of the PL1 formula
   */
  static double Pl1 (double frequency, double distance3D, double h, double w);

  Ptr<ChannelConditionModel> m_channelConditionModel; //!< pointer to the channel condition model
  double m_frequency; //!< operating frequency in Hz
  double m_h; //!< average building height in meters
  double m_w; //!< average street width in meters
  bool m_shadowingEnabled; //!< enable/disable shadowing
  Ptr<NormalRandomVariable> m_normRandomVariable; //!< normal random variable
};

/**
 * \ingroup propagation
 *
 * \brief Implements the pathloss model defined in 3GPP TR 38.901, Table 7.4.1-1
 * for the UMa scenario.
 */
class ThreeGppUmaPropagationLossModel : public PropagationLossModel
{
public:
  /**
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);

  /**
   * Constructor
   */
  ThreeGppUmaPropagationLossModel ();

  /**
   * Destructor
   */
  virtual ~ThreeGppUmaPropagationLossModel () override;

  /**
   * \brief Set the channel condition model used to determine the channel
   * state (e.g., the LOS/NLOS condition)
   * \param model pointer to the channel condition model
   */
  void SetChannelConditionModel (Ptr<ChannelConditionModel> model);

  /**
   * \brief Returns the associated channel condition model
   * \return the channel condition model
   */
  Ptr<ChannelConditionModel> GetChannelConditionModel (void) const;

  /**
   * \brief Copy constructor
   *
   * Defined and unimplemented to avoid misuse
   */
  ThreeGppUmaPropagationLossModel (const ThreeGppUmaPropagationLossModel &) = delete;

  /**
   * \brief Copy constructor
   *
   * Defined and unimplemented to avoid misuse
   */
  ThreeGppUmaPropagationLossModel & operator = (const ThreeGppUmaPropagationLossModel &) = delete;

private:
  /**
   * Computes the received power by applying the pathloss model described in
   * 3GPP TR 38.901 for the UMa scenario
   *
   * \param txPowerDbm tx power in dBm
   * \param a tx mobility model
   * \param b rx mobility model
   * \return the rx power in dBm
   */
  virtual double DoCalcRxPower (double txPowerDbm,
                                Ptr<MobilityModel> a,
                                Ptr<MobilityModel> b) const override;

  /**
   * If this  model uses objects of type RandomVariableStream,
   * set the stream numbers to the integers starting with the offset
   * 'stream'. Return the number of streams (possibly zero) that
   * have been assigned.
   *
   * \param stream
   * \return the number of stream indices assigned by this model
   */
  virtual int64_t DoAssignStreams (int64_t stream) override;

  /**
   * \brief Computes the pathloss between a and b considering that the line of
   * sight is not obstructed
   * \param a tx mobility model
   * \param b rx mobility model
   * \return pathloss value
   */
  double GetLossLos (Ptr<MobilityModel> a, Ptr<MobilityModel> b) const;

  /**
   * \brief Computes the pathloss between a and b considering that the line of
   * sight is obstructed. The Optional NLOS PL formula is used.
   * \param a tx mobility model
   * \param b rx mobility model
   * \return pathloss value
   */
  double GetLossNlos (Ptr<MobilityModel> a, Ptr<MobilityModel> b) const;

  /**
   * \brief Computes the breakpoint distance
   * \param hA height of the tx node in meters
   * \param hB height of the rx node in meters
   * \param distance2D distance between the two nodes in meters
   * \return the breakpoint distance in meters
   */
  double GetBpDistance (double hA, double hB, double distance2D) const;

  Ptr<ChannelConditionModel> m_channelConditionModel; //!< pointer to the channel condition model
  double m_frequency; //!< operating frequency in Hz
  bool m_shadowingEnabled; //!< enable/disable shadowing
  Ptr<NormalRandomVariable> m_normRandomVariable; //!< normal random variable
};

/**
 * \ingroup propagation
 *
 * \brief Implements the pathloss model defined in 3GPP TR 38.901, Table 7.4.1-1
 * for the UMi-Street Canyon scenario.
 */
class ThreeGppUmiStreetCanyonPropagationLossModel : public PropagationLossModel
{
public:
  /**
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);

  /**
   * Constructor
   */
  ThreeGppUmiStreetCanyonPropagationLossModel ();

  /**
   * Destructor
   */
  virtual ~ThreeGppUmiStreetCanyonPropagationLossModel () override;

  /**
   * \brief Set the channel condition model used to determine the channel
   * state (e.g., the LOS/NLOS condition)
   * \param model pointer to the channel condition model
   */
  void SetChannelConditionModel (Ptr<ChannelConditionModel> model);

  /**
   * \brief Returns the associated channel condition model
   * \return the channel condition model
   */
  Ptr<ChannelConditionModel> GetChannelConditionModel (void) const;

  /**
   * \brief Copy constructor
   *
   * Defined and unimplemented to avoid misuse
   */
  ThreeGppUmiStreetCanyonPropagationLossModel (const ThreeGppUmiStreetCanyonPropagationLossModel &) = delete;

  /**
   * \brief Copy constructor
   *
   * Defined and unimplemented to avoid misuse
   */
  ThreeGppUmiStreetCanyonPropagationLossModel & operator = (const ThreeGppUmiStreetCanyonPropagationLossModel &) = delete;

private:
  /**
   * Computes the received power by applying the pathloss model described in
   * 3GPP TR 38.901 for the UMi-Street Canyon scenario
   *
   * \param txPowerDbm tx power in dBm
   * \param a tx mobility model
   * \param b rx mobility model
   * \return the rx power in dBm
   */
  virtual double DoCalcRxPower (double txPowerDbm,
                                Ptr<MobilityModel> a,
                                Ptr<MobilityModel> b) const override;

  /**
   * If this  model uses objects of type RandomVariableStream,
   * set the stream numbers to the integers starting with the offset
   * 'stream'. Return the number of streams (possibly zero) that
   * have been assigned.
   *
   * \param stream
   * \return the number of stream indices assigned by this model
   */
  virtual int64_t DoAssignStreams (int64_t stream) override;

  /**
   * \brief Computes the pathloss between a and b considering that the line of
   * sight is not obstructed
   * \param a tx mobility model
   * \param b rx mobility model
   * \return pathloss value
   */
  double GetLossLos (Ptr<MobilityModel> a, Ptr<MobilityModel> b) const;

  /**
   * \brief Computes the pathloss between a and b considering that the line of
   * sight is obstructed. The Optional NLOS PL formula is used.
   * \param a tx mobility model
   * \param b rx mobility model
   * \return pathloss value
   */
  double GetLossNlos (Ptr<MobilityModel> a, Ptr<MobilityModel> b) const;

  /**
   * \brief Computes the breakpoint distance
   * \param hA height of the tx node in meters
   * \param hB height of the rx node in meters
   * \param distance2D distance between the two nodes in meters
   * \return the breakpoint distance in meters
   */
  double GetBpDistance (double hA, double hB, double distance2D) const;

  Ptr<ChannelConditionModel> m_channelConditionModel; //!< pointer to the channel condition model
  double m_frequency; //!< operating frequency in Hz
  bool m_shadowingEnabled; //!< enable/disable shadowing
  Ptr<NormalRandomVariable> m_normRandomVariable; //!< normal random variable
};

/**
 * \ingroup propagation
 *
 * \brief Implements the pathloss model defined in 3GPP TR 38.901, Table 7.4.1-1
 * for the Indoor Office scenario.
 */
class ThreeGppIndoorOfficePropagationLossModel : public PropagationLossModel
{
public:
  /**
   * \brief Get the type ID.
   * \return the object TypeId
   */
  static TypeId GetTypeId (void);

  /**
   * Constructor
   */
  ThreeGppIndoorOfficePropagationLossModel ();

  /**
   * Destructor
   */
  virtual ~ThreeGppIndoorOfficePropagationLossModel () override;

  /**
   * \brief Set the channel condition model used to determine the channel
   * state (e.g., the LOS/NLOS condition)
   * \param model pointer to the channel condition model
   */
  void SetChannelConditionModel (Ptr<ChannelConditionModel> model);

  /**
   * \brief Returns the associated channel condition model
   * \return the channel condition model
   */
  Ptr<ChannelConditionModel> GetChannelConditionModel (void) const;

  /**
   * \brief Copy constructor
   *
   * Defined and unimplemented to avoid misuse
   */
  ThreeGppIndoorOfficePropagationLossModel (const ThreeGppIndoorOfficePropagationLossModel &) = delete;

  /**
   * \brief Copy constructor
   *
   * Defined and unimplemented to avoid misuse
   */
  ThreeGppIndoorOfficePropagationLossModel & operator = (const ThreeGppIndoorOfficePropagationLossModel &) = delete;

private:
  /**
   * Computes the received power by applying the pathloss model described in
   * 3GPP TR 38.901 for the Indoor Office scenario
   *
   * \param txPowerDbm tx power in dBm
   * \param a tx mobility model
   * \param b rx mobility model
   * \return the rx power in dBm
   */
  virtual double DoCalcRxPower (double txPowerDbm,
                                Ptr<MobilityModel> a,
                                Ptr<MobilityModel> b) const override;

  /**
   * If this  model uses objects of type RandomVariableStream,
   * set the stream numbers to the integers starting with the offset
   * 'stream'. Return the number of streams (possibly zero) that
   * have been assigned.
   *
   * \param stream
   * \return the number of stream indices assigned by this model
   */
  virtual int64_t DoAssignStreams (int64_t stream) override;

  /**
   * \brief Computes the pathloss between a and b considering that the line of
   * sight is not obstructed
   * \param a tx mobility model
   * \param b rx mobility model
   * \return pathloss value
   */
  double GetLossLos (Ptr<MobilityModel> a, Ptr<MobilityModel> b) const;

  /**
   * \brief Computes the pathloss between a and b considering that the line of
   * sight is obstructed
   * \param a tx mobility model
   * \param b rx mobility model
   * \return pathloss value
   */
  double GetLossNlos (Ptr<MobilityModel> a, Ptr<MobilityModel> b) const;

  Ptr<ChannelConditionModel> m_channelConditionModel; //!< pointer to the channel condition model
  double m_frequency; //!< operating frequency in Hz
  bool m_shadowingEnabled; //!< enable/disable shadowing
  Ptr<NormalRandomVariable> m_normRandomVariable; //!< normal random variable
};

} // namespace ns3

#endif /* THREE_GPP_PROPAGATION_LOSS_MODEL_H */
