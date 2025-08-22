/*
 * Copyright 2025 Tom Henderson
 *
 * SPDX-License-Identifier: GPL-2.0-only
 */
#ifndef NS_DB_H
#define NS_DB_H

#include "attribute-helper.h"
#include "attribute.h"
#include "double.h"
#include "units.h"

/**
 * @file
 * @ingroup attribute_dB_t
 * attribute value declaration
 *
 * wraps units::dimensionless::dB_t
 */

namespace ns3
{

ATTRIBUTE_VALUE_DEFINE_WITH_NAME(units::dimensionless::dB_t, Db);
ATTRIBUTE_ACCESSOR_DEFINE(Db);
ATTRIBUTE_CHECKER_DEFINE_WITH_CONVERTER(units::dimensionless::dB_t, Db, Double);

} // namespace ns3

#endif /* NS_DB_H */
