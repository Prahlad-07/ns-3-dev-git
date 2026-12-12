/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "ns3/basic-energy-source.h"
#include "ns3/node.h"
#include "ns3/nstime.h"
#include "ns3/simple-device-energy-model.h"
#include "ns3/simulator.h"
#include "ns3/test.h"

using namespace ns3;
using namespace ns3::energy;

/**
 * @ingroup energy-tests
 *
 * @brief Check that the energy drawn between two updates of the energy source
 * is accounted even when it is a very small amount.
 */
class BasicEnergySourceSmallEnergyTestCase : public TestCase
{
  public:
    BasicEnergySourceSmallEnergyTestCase();

    void DoRun() override;
};

BasicEnergySourceSmallEnergyTestCase::BasicEnergySourceSmallEnergyTestCase()
    : TestCase("Small amounts of energy drawn between frequent updates")
{
}

void
BasicEnergySourceSmallEnergyTestCase::DoRun()
{
    const double initialEnergyJ = 1.0;
    const double supplyVoltageV = 3.0;
    const double currentA = 100.0e-9;
    const Time simulationTime = Seconds(1);
    const double tolerance = 1.0e-12;

    Ptr<Node> node = CreateObject<Node>();

    Ptr<BasicEnergySource> source = CreateObject<BasicEnergySource>();
    source->SetInitialEnergy(initialEnergyJ);
    source->SetSupplyVoltage(supplyVoltageV);
    // 0.3 nJ are drawn between two consecutive updates
    source->SetEnergyUpdateInterval(MilliSeconds(1));
    source->SetNode(node);

    Ptr<SimpleDeviceEnergyModel> model = CreateObject<SimpleDeviceEnergyModel>();
    model->SetEnergySource(source);
    model->SetNode(node);
    source->AppendDeviceEnergyModel(model);

    model->SetCurrentA(currentA);

    Simulator::Stop(simulationTime);
    Simulator::Run();

    const double expectedConsumptionJ = currentA * supplyVoltageV * simulationTime.GetSeconds();
    const double remainingEnergyJ = source->GetRemainingEnergy();

    source->Dispose();
    model->Dispose();
    Simulator::Destroy();

    NS_TEST_ASSERT_MSG_EQ_TOL(remainingEnergyJ,
                              initialEnergyJ - expectedConsumptionJ,
                              tolerance,
                              "Incorrect remaining energy in the energy source");
}

/**
 * @ingroup energy-tests
 *
 * @brief Check that the energy source is left empty when a device draws more
 * energy than the energy source holds.
 */
class BasicEnergySourceExhaustedTestCase : public TestCase
{
  public:
    BasicEnergySourceExhaustedTestCase();

    void DoRun() override;
};

BasicEnergySourceExhaustedTestCase::BasicEnergySourceExhaustedTestCase()
    : TestCase("Device drawing more energy than the energy source holds")
{
}

void
BasicEnergySourceExhaustedTestCase::DoRun()
{
    const double initialEnergyJ = 1.0;
    const double supplyVoltageV = 3.0;
    const double currentA = 1.0;

    Ptr<Node> node = CreateObject<Node>();

    Ptr<BasicEnergySource> source = CreateObject<BasicEnergySource>();
    source->SetInitialEnergy(initialEnergyJ);
    source->SetSupplyVoltage(supplyVoltageV);
    // 3 J are drawn between two consecutive updates
    source->SetEnergyUpdateInterval(Seconds(1));
    source->SetNode(node);

    // This device model keeps drawing current when the energy source is depleted
    Ptr<SimpleDeviceEnergyModel> model = CreateObject<SimpleDeviceEnergyModel>();
    model->SetEnergySource(source);
    model->SetNode(node);
    source->AppendDeviceEnergyModel(model);

    model->SetCurrentA(currentA);

    Simulator::Stop(Seconds(5));
    Simulator::Run();

    const double remainingEnergyJ = source->GetRemainingEnergy();
    const double energyFraction = source->GetEnergyFraction();

    source->Dispose();
    model->Dispose();
    Simulator::Destroy();

    NS_TEST_ASSERT_MSG_EQ(remainingEnergyJ, 0, "The energy source must be empty");
    NS_TEST_ASSERT_MSG_EQ(energyFraction, 0, "The energy fraction must be zero");
}

/**
 * @ingroup energy-tests
 *
 * @brief Basic energy source TestSuite
 */
class BasicEnergySourceTestSuite : public TestSuite
{
  public:
    BasicEnergySourceTestSuite();
};

BasicEnergySourceTestSuite::BasicEnergySourceTestSuite()
    : TestSuite("basic-energy-source", Type::UNIT)
{
    AddTestCase(new BasicEnergySourceSmallEnergyTestCase, TestCase::Duration::QUICK);
    AddTestCase(new BasicEnergySourceExhaustedTestCase, TestCase::Duration::QUICK);
}

/// create an instance of the test suite
static BasicEnergySourceTestSuite g_basicEnergySourceTestSuite;
