/*
 * Copyright (c) 2024
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Authors: Jiwoong Lee <porce@berkeley.edu>
 *          Sébastien Deronne <sebastien.deronne@gmail.com>
 */

#ifndef WIFI_UNITS_H
#define WIFI_UNITS_H

#include "ns3/units.h"

#include <cstdint>

/**
 * @file
 * @ingroup wifi
 * Declaration of aliases for the SI units.  Strong types use the `_t` suffix.
 * Weak types use the `_u` suffix.
 */

namespace ns3
{

using mWatt_t = units::power::milliwatt_t;   //!< mWatt strong type
using Watt_t = units::power::watt_t;         //!< Watt strong type
using dBW_t = units::power::dBW_t;           //!< dBW strong type
using dBm_t = units::power::dBm_t;           //!< dBm strong type
using dB_t = units::dimensionless::dB_t;     //!< dB strong type
using dBr_t = dB_t;                          //!< dBr strong type
using Hz_t = units::frequency::hertz_t;      //!< Hz strong type
using MHz_t = units::frequency::megahertz_t; //!< MHz strong type
using meter_t = units::length::meter_t;      //!< meter strong type
using ampere_t = units::current::ampere_t;   //!< ampere strong type
using volt_t = units::voltage::volt_t;       //!< volt strong type
using degree_t = units::angle::degree_t;     //!< degree strong type (angle)
using joule_t = units::energy::joule_t;      //!< joule strong type
#ifdef NOTYET
// Probably can be constructed as a nholthaus compound_unit
using dBm_per_Hz_t = double;  //!< dBm/Hz strong type
using dBm_per_MHz_t = double; //!< dBm/MHz strong type
#endif

using mWatt_u = double;       //!< mWatt weak type
using Watt_u = double;        //!< Watt weak type
using dBW_u = double;         //!< dBW weak type
using dBm_u = double;         //!< dBm weak type
using dB_u = double;          //!< dB weak type
using dBr_u = dB_u;           //!< dBr weak type
using Hz_u = double;          //!< Hz weak type
using MHz_u = double;         //!< MHz weak type
using meter_u = double;       //!< meter weak type
using ampere_u = double;      //!< ampere weak type
using volt_u = double;        //!< volt weak type
using degree_u = double;      //!< degree weak type (angle)
using joule_u = double;       //!< joule weak type
using dBm_per_Hz_u = double;  //!< dBm/Hz weak type
using dBm_per_MHz_u = double; //!< dBm/MHz weak type

} // namespace ns3

#endif // WIFI_UNITS_H
