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
 * @brief Check that the time elapsed before a change of current is charged
 * to the energy source at the current that was drawn during that time.
 */
class SimpleDeviceEnergyModelCurrentChangeTestCase : public TestCase
{
  public:
    SimpleDeviceEnergyModelCurrentChangeTestCase();

    void DoRun() override;
};

SimpleDeviceEnergyModelCurrentChangeTestCase::SimpleDeviceEnergyModelCurrentChangeTestCase()
    : TestCase("Energy consumed before and after a change of current")
{
}

void
SimpleDeviceEnergyModelCurrentChangeTestCase::DoRun()
{
    const double initialEnergyJ = 100.0;
    const double supplyVoltageV = 3.0;
    const double currentA = 0.5;
    const Time idleTime = Seconds(10);
    const Time drainTime = Seconds(5);
    const double tolerance = 1.0e-9;

    Ptr<Node> node = CreateObject<Node>();

    Ptr<BasicEnergySource> source = CreateObject<BasicEnergySource>();
    source->SetInitialEnergy(initialEnergyJ);
    source->SetSupplyVoltage(supplyVoltageV);
    // No periodic update may hide how the change of current is accounted
    source->SetEnergyUpdateInterval(idleTime + drainTime + Seconds(1));
    source->SetNode(node);

    Ptr<SimpleDeviceEnergyModel> model = CreateObject<SimpleDeviceEnergyModel>();
    model->SetEnergySource(source);
    model->SetNode(node);
    source->AppendDeviceEnergyModel(model);

    // The device draws no current during idleTime and currentA during drainTime
    Simulator::Schedule(idleTime, &SimpleDeviceEnergyModel::SetCurrentA, model, currentA);

    Simulator::Stop(idleTime + drainTime);
    Simulator::Run();

    const double expectedConsumptionJ = currentA * supplyVoltageV * drainTime.GetSeconds();
    const double consumptionJ = model->GetTotalEnergyConsumption();
    const double remainingEnergyJ = source->GetRemainingEnergy();

    source->Dispose();
    model->Dispose();
    Simulator::Destroy();

    NS_TEST_ASSERT_MSG_EQ_TOL(consumptionJ,
                              expectedConsumptionJ,
                              tolerance,
                              "Incorrect energy consumption of the device");
    NS_TEST_ASSERT_MSG_EQ_TOL(remainingEnergyJ,
                              initialEnergyJ - expectedConsumptionJ,
                              tolerance,
                              "Incorrect remaining energy in the energy source");
}

/**
 * @ingroup energy-tests
 *
 * @brief Simple device energy model TestSuite
 */
class SimpleDeviceEnergyModelTestSuite : public TestSuite
{
  public:
    SimpleDeviceEnergyModelTestSuite();
};

SimpleDeviceEnergyModelTestSuite::SimpleDeviceEnergyModelTestSuite()
    : TestSuite("simple-device-energy-model", Type::UNIT)
{
    AddTestCase(new SimpleDeviceEnergyModelCurrentChangeTestCase, TestCase::Duration::QUICK);
}

/// create an instance of the test suite
static SimpleDeviceEnergyModelTestSuite g_simpleDeviceEnergyModelTestSuite;
