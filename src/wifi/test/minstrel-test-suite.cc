/*
 * Copyright (c) 2016 University of Washington
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Authors: Tom Henderson <tomhend@u.washington.edu>
 *          Matías Richart <mrichart@fing.edu.uy>
 *          Sébastien Deronne <sebastien.deronne@gmail.com>
 *          Juan Leon <juanleon@uw.edu>
 */

#include "ns3/test.h"

using namespace ns3;

/**
 * @defgroup minstrel-tests Tests for minstrel
 * @ingroup minstrel
 * @ingroup tests
 */

/**
 * @ingroup minstrel-tests
 * Test case for feature 1
 */
class MinstrelTestCase1 : public TestCase
{
  public:
    MinstrelTestCase1();

  private:
    void DoRun() override;
};

MinstrelTestCase1::MinstrelTestCase1()
    : TestCase("Minstrel test case")
{
}

//
// This method is the pure virtual method from class TestCase that every
// TestCase must implement
//
void
MinstrelTestCase1::DoRun()
{
}

/**
 * @ingroup minstrel-tests
 * TestSuite for MinstrelWifiManager and MinstrelHtWifiManager
 */
class MinstrelTestSuite : public TestSuite
{
  public:
    MinstrelTestSuite();
};

MinstrelTestSuite::MinstrelTestSuite()
    : TestSuite("minstrel", Type::UNIT)
{
    AddTestCase(new MinstrelTestCase1, TestCase::Duration::QUICK);
}

/**
 * @ingroup minstrel-tests
 * Static variable for test initialization
 */
static MinstrelTestSuite s_minstrelTestSuite;
