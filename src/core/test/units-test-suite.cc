/*
 * Copyright (c) 2025 Tom Henderson
 *
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ns3/config.h"
#include "ns3/decibel.h"
#include "ns3/decibel-mw.h"
#include "ns3/decibel-w.h"
#include "ns3/object.h"
#include "ns3/test.h"
#include "ns3/units.h"

#include <type_traits>

using namespace units;
using namespace units::dimensionless;
using namespace units::frequency;
using namespace units::literals;
using namespace units::power;

// Note: The units library nholthaus/units maintains its own unit test suite,
// based on Google C++ Test framework.  Below tests are for ns-3-specific usage.

/**
 * @defgroup units-tests Tests for units
 * @ingroup units
 * @ingroup tests
 */

namespace ns3
{   

namespace tests
{

/**
 * @ingroup units-tests
 * Class used to check attributes
 */
class UnitsObjectTest : public Object
{
  public:
    /**
     * @brief Get the type ID.
     * @return The object TypeId.
     */
    static TypeId GetTypeId()
    {
        static TypeId tid =
            TypeId("ns3::tests::UnitsObjectTest")
                .AddConstructor<UnitsObjectTest>()
                .SetParent<Object>()
                .HideFromDocumentation()
                .AddAttribute("TestDecibel",
                              "help text",
                              DecibelValue(dB_t(0)),
                              MakeDecibelAccessor(&UnitsObjectTest::m_decibelTest),
                              MakeDecibelChecker())
                .AddAttribute("TestDecibelMw",
                              "help text",
                              DecibelMwValue(dBm_t(30)),
                              MakeDecibelMwAccessor(&UnitsObjectTest::m_decibelMwTest),
                              MakeDecibelMwChecker())
                .AddAttribute("TestDecibelW",
                              "help text",
                              DecibelWValue(dBW_t(10)),
                              MakeDecibelWAccessor(&UnitsObjectTest::m_decibelWTest),
                              MakeDecibelWChecker())
        ;
        return tid;
    }

    UnitsObjectTest()
    {
    }

    ~UnitsObjectTest() override
    {
    }

  private:
    dB_t m_decibelTest;
    dBm_t m_decibelMwTest;
    dBW_t m_decibelWTest;
};

NS_OBJECT_ENSURE_REGISTERED(UnitsObjectTest);


/**
 * @ingroup units-tests
 * Test case for frequency units
 */
class UnitsFrequencyTestCase : public TestCase
{
  public:
    UnitsFrequencyTestCase();

  private:
    void DoRun() override;
};

UnitsFrequencyTestCase::UnitsFrequencyTestCase()
    : TestCase("Test units for frequency")
{
}

void
UnitsFrequencyTestCase::DoRun()
{
    hertz_t fiveHz{5};
    auto fiveHzTwo{5_Hz};
    NS_TEST_ASSERT_MSG_EQ(fiveHz, fiveHzTwo, "Check literal initialization");
    NS_TEST_ASSERT_MSG_EQ(fiveHz.to<double>(), 5, "Check double conversion");

    megahertz_t fiveMHz{5};
    auto fiveMHzTwo{5_MHz};
    NS_TEST_ASSERT_MSG_EQ(fiveMHz, fiveMHzTwo, "Check literal initialization");
    NS_TEST_ASSERT_MSG_EQ(fiveMHz.to<double>(), 5, "Check double conversion");

    auto tenMHz = 2 * fiveMHz;
    megahertz_t tenMHzTwo{10};
    NS_TEST_ASSERT_MSG_EQ(tenMHz, tenMHzTwo, "Check multiplication by scalar");
    auto fiveMHzThree = tenMHz / 2;
    NS_TEST_ASSERT_MSG_EQ(fiveMHz, fiveMHzThree, "Check division by scalar");

    hertz_t sum = fiveMHz + fiveHz;
    NS_TEST_ASSERT_MSG_EQ(sum.to<double>(), 5000005, "Check addition of compatible units");
    NS_TEST_ASSERT_MSG_EQ(sum, hertz_t(5000005), "Check addition of compatible units");
    NS_TEST_ASSERT_MSG_EQ(sum, megahertz_t(5.000005), "Check addition of compatible units");

    hertz_t difference = fiveMHz - fiveHz;
    NS_TEST_ASSERT_MSG_EQ(difference.to<double>(),
                          4999995,
                          "Check subtraction of compatible units");
    hertz_t negativeDifference = fiveHz - fiveMHz;
    NS_TEST_ASSERT_MSG_EQ(negativeDifference.to<double>(),
                          -4999995,
                          "Frequency is allowed to be negative");

    hertz_t halfHz{0.5};
    NS_TEST_ASSERT_MSG_EQ(halfHz.to<double>(), 0.5, "Check fractional frequency");
}

/**
 * @ingroup units-tests
 * Test case for power units
 */
class UnitsPowerTestCase : public TestCase
{
  public:
    UnitsPowerTestCase();

  private:
    void DoRun() override;
};

UnitsPowerTestCase::UnitsPowerTestCase()
    : TestCase("Test units for power")
{
}

void
UnitsPowerTestCase::DoRun()
{
    milliwatt_t hundredmw{100};
    milliwatt_t hundredmwTwo{100_mW};
    NS_TEST_ASSERT_MSG_EQ(hundredmw, hundredmwTwo, "Check literal initialization");
    NS_TEST_ASSERT_MSG_EQ(hundredmw.to<double>(), 100, "Check double conversion");
    watt_t hundredmwThree(hundredmw);
    watt_t hundredmwFour(0.1);
    NS_TEST_ASSERT_MSG_EQ(hundredmwThree, hundredmwFour, "Check unit conversion");
    NS_TEST_ASSERT_MSG_EQ(hundredmwThree.to<double>(), 0.1, "Check double conversion");
    watt_t oneWatt{1};
    watt_t sum = oneWatt + hundredmw;
    NS_TEST_ASSERT_MSG_EQ(sum.to<double>(), 1.1, "Check sum of compatible units");
    watt_t difference = oneWatt - hundredmw;
    NS_TEST_ASSERT_MSG_EQ(difference.to<double>(), 0.9, "Check difference of compatible units");

    dBm_t hundredmwDbm(hundredmw);
    NS_TEST_ASSERT_MSG_EQ(hundredmwDbm.to<double>(), 20, "Check mW to dBm conversion");
    NS_TEST_ASSERT_MSG_EQ(milliwatt_t(hundredmwDbm),
                          hundredmw,
                          "Check conversion from dBm back to mW");

    dB_t tenDb(10);
    dBm_t oneWattTwo = tenDb + hundredmwDbm;
    NS_TEST_ASSERT_MSG_EQ(oneWatt, oneWattTwo, "Check addition of dB to dBm");

    dBm_t tenmwDbm(10);
    auto differenceDbm = hundredmwDbm - tenmwDbm;
    NS_TEST_ASSERT_MSG_EQ(tenDb, differenceDbm, "Check subtraction of dBm values");
    NS_TEST_ASSERT_MSG_EQ((std::is_same_v<decltype(differenceDbm), dB_t>),
                          true,
                          "Check that (dBm - dBm) produces a variable of type dB");

    // Below tests are for attribute values Decibel, DecibelMw, DecibelW

    // Check Config::SetDefault on attributes
    Config::SetDefault("ns3::tests::UnitsObjectTest::TestDecibel", DecibelValue(dB_t(3)));
    Config::SetDefault("ns3::tests::UnitsObjectTest::TestDecibelMw", DecibelMwValue(dBm_t(3)));
    Config::SetDefault("ns3::tests::UnitsObjectTest::TestDecibelW", DecibelWValue(dBW_t(3)));

    // Check conversion of DoubleValue to DecibelValue (provided for backward compatibility)
    Config::SetDefault("ns3::tests::UnitsObjectTest::TestDecibel", DoubleValue(3));
    Config::SetDefault("ns3::tests::UnitsObjectTest::TestDecibelMw", DoubleValue(3));
    Config::SetDefault("ns3::tests::UnitsObjectTest::TestDecibelW", DoubleValue(3));

    auto unitsObject = CreateObject<UnitsObjectTest>();
    dB_t threeDb(3);
    DecibelValue v;
    unitsObject->GetAttribute("TestDecibel", v);
    NS_TEST_ASSERT_MSG_EQ(threeDb, v.Get(), "Check default value override");
    // Check SetAttribute works with DoubleValue
    unitsObject->SetAttribute("TestDecibel", DoubleValue(0));
    dBm_t threeDbm(3);
    DecibelMwValue v2;
    unitsObject->GetAttribute("TestDecibelMw", v2);
    NS_TEST_ASSERT_MSG_EQ(threeDbm, v2.Get(), "Check default value override");
    // Check SetAttribute works with DoubleValue
    unitsObject->SetAttribute("TestDecibelMw", DoubleValue(0));
    dBW_t threeDbW(3);
    DecibelWValue v3;
    unitsObject->GetAttribute("TestDecibelW", v3);
    NS_TEST_ASSERT_MSG_EQ(threeDbW, v3.Get(), "Check default value override");
    // Check SetAttribute works with DoubleValue
    unitsObject->SetAttribute("TestDecibelW", DoubleValue(0));
    
}

/**
 * @ingroup units-tests
 * TestSuite for units
 */
class UnitsTestSuite : public TestSuite
{
  public:
    UnitsTestSuite();
};

UnitsTestSuite::UnitsTestSuite()
    : TestSuite("units", Type::UNIT)
{
    AddTestCase(new UnitsFrequencyTestCase, TestCase::Duration::QUICK);
    AddTestCase(new UnitsPowerTestCase, TestCase::Duration::QUICK);
}

/**
 * @ingroup units-tests
 * Static variable for test initialization
 */
static UnitsTestSuite unitsTestSuite_g;

} // namespace tests 
    
} // namespace ns3
