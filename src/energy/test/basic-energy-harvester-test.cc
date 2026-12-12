/*
 * Copyright (c) 2014 Wireless Communications and Networking Group (WCNG),
 * University of Rochester, Rochester, NY, USA.
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Author: Cristiano Tapparello <cristiano.tapparello@rochester.edu>
 */

#include "ns3/basic-energy-harvester.h"
#include "ns3/basic-energy-source.h"
#include "ns3/config.h"
#include "ns3/double.h"
#include "ns3/log.h"
#include "ns3/node.h"
#include "ns3/simulator.h"
#include "ns3/string.h"
#include "ns3/test.h"

using namespace ns3;
using namespace ns3::energy;

NS_LOG_COMPONENT_DEFINE("BasicEnergyHarvesterTestSuite");

/**
 * @ingroup energy-tests
 *
 * @brief Energy Harvester Test
 */
class BasicEnergyHarvesterTestCase : public TestCase
{
  public:
    BasicEnergyHarvesterTestCase();
    ~BasicEnergyHarvesterTestCase() override;

    void DoRun() override;

    double m_timeS;     //!< Time, in seconds
    double m_tolerance; //!< Tolerance for energy estimation

    ObjectFactory m_energySource;    //!< Energy source factory
    ObjectFactory m_energyHarvester; //!< Energy harvester factory
};

BasicEnergyHarvesterTestCase::BasicEnergyHarvesterTestCase()
    : TestCase("Basic Energy Harvester test case")
{
    m_timeS = 15;          // harvest energy for 15 seconds
    m_tolerance = 1.0e-13; //
}

BasicEnergyHarvesterTestCase::~BasicEnergyHarvesterTestCase()
{
}

void
BasicEnergyHarvesterTestCase::DoRun()
{
    // set types
    m_energySource.SetTypeId("ns3::energy::BasicEnergySource");
    m_energyHarvester.SetTypeId("ns3::energy::BasicEnergyHarvester");
    // create node
    Ptr<Node> node = CreateObject<Node>();

    // create Energy Source
    Ptr<BasicEnergySource> source = m_energySource.Create<BasicEnergySource>();
    // aggregate Energy Source to the node
    node->AggregateObject(source);

    // create energy harvester
    Ptr<BasicEnergyHarvester> harvester = m_energyHarvester.Create<BasicEnergyHarvester>();
    // Set the Energy Harvesting update interval to a value grater than the
    // simulation duration, so that the power provided by the harvester is constant
    harvester->SetHarvestedPowerUpdateInterval(Seconds(m_timeS + 1.0));
    // Connect the Basic Energy Harvester to the Energy Source
    source->ConnectEnergyHarvester(harvester);
    harvester->SetNode(node);
    harvester->SetEnergySource(source);
    // The harvester is not aggregated to the node, hence it is not initialized with it
    harvester->Initialize();

    /*
     * The energy harvester will recharge the energy source for m_timeS seconds.
     */

    // Calculate remaining energy at simulation stop time
    Simulator::Schedule(Seconds(m_timeS), &BasicEnergySource::UpdateEnergySource, source);

    double timeDelta = 0.000000001; // 1 nanosecond
    // run simulation; stop just after last scheduled event
    Simulator::Stop(Seconds(m_timeS + timeDelta));
    Simulator::Run();

    // calculate energy harvested
    double estRemainingEnergy = source->GetInitialEnergy();
    // energy = power * time, where the energy source is updated until the stop time
    estRemainingEnergy += harvester->GetPower() * Simulator::Now().GetSeconds();

    // obtain remaining energy from source
    double remainingEnergy = source->GetRemainingEnergy();
    NS_LOG_DEBUG("Remaining energy is " << remainingEnergy);
    NS_LOG_DEBUG("Estimated remaining energy is " << estRemainingEnergy);
    NS_LOG_DEBUG("Difference is " << estRemainingEnergy - remainingEnergy);

    Simulator::Destroy();

    // check remaining energy
    NS_TEST_ASSERT_MSG_EQ_TOL(remainingEnergy,
                              estRemainingEnergy,
                              m_tolerance,
                              "Incorrect Remaining energy!");
}

/**
 * @ingroup energy-tests
 *
 * @brief Check the energy accounted when the harvested power changes over time
 */
class BasicEnergyHarvesterVaryingPowerTestCase : public TestCase
{
  public:
    BasicEnergyHarvesterVaryingPowerTestCase();

    void DoRun() override;

  private:
    /**
     * Accumulate the energy provided at the power harvested until now.
     *
     * @param oldPower Power harvested until now, in Watts.
     * @param newPower Power harvested from now on, in Watts.
     */
    void HarvestedPowerChanged(double oldPower, double newPower);

    /**
     * Record the total energy reported by the harvester.
     *
     * @param oldEnergy Previous total energy harvested, in Joules.
     * @param newEnergy New total energy harvested, in Joules.
     */
    void TotalEnergyHarvestedChanged(double oldEnergy, double newEnergy);

    Time m_lastPowerChange;         //!< Time of the last change of harvested power
    double m_expectedEnergyJ;       //!< Energy provided at the traced power, in Joules
    double m_totalEnergyHarvestedJ; //!< Total energy reported by the harvester, in Joules
};

BasicEnergyHarvesterVaryingPowerTestCase::BasicEnergyHarvesterVaryingPowerTestCase()
    : TestCase("Basic Energy Harvester with varying harvested power"),
      m_expectedEnergyJ(0),
      m_totalEnergyHarvestedJ(0)
{
}

void
BasicEnergyHarvesterVaryingPowerTestCase::HarvestedPowerChanged(double oldPower, double newPower)
{
    m_expectedEnergyJ += oldPower * (Simulator::Now() - m_lastPowerChange).GetSeconds();
    m_lastPowerChange = Simulator::Now();
}

void
BasicEnergyHarvesterVaryingPowerTestCase::TotalEnergyHarvestedChanged(double oldEnergy,
                                                                      double newEnergy)
{
    m_totalEnergyHarvestedJ = newEnergy;
}

void
BasicEnergyHarvesterVaryingPowerTestCase::DoRun()
{
    const Time harvesterUpdateInterval = Seconds(1);
    const Time simulationTime = Seconds(10.5);
    const double tolerance = 1.0e-9;

    Ptr<Node> node = CreateObject<Node>();

    Ptr<BasicEnergySource> source = CreateObject<BasicEnergySource>();
    // The energy source is updated both between and together with the harvester updates
    source->SetEnergyUpdateInterval(MilliSeconds(400));
    source->SetNode(node);

    Ptr<BasicEnergyHarvester> harvester = CreateObject<BasicEnergyHarvester>();
    harvester->SetHarvestedPowerUpdateInterval(harvesterUpdateInterval);
    harvester->AssignStreams(1);
    source->ConnectEnergyHarvester(harvester);
    harvester->SetNode(node);
    harvester->SetEnergySource(source);

    harvester->TraceConnectWithoutContext(
        "HarvestedPower",
        MakeCallback(&BasicEnergyHarvesterVaryingPowerTestCase::HarvestedPowerChanged, this));
    harvester->TraceConnectWithoutContext(
        "TotalEnergyHarvested",
        MakeCallback(&BasicEnergyHarvesterVaryingPowerTestCase::TotalEnergyHarvestedChanged, this));

    source->Initialize();
    harvester->Initialize();

    Simulator::Stop(simulationTime);
    Simulator::Run();

    // The harvester reports the energy harvested until its last update
    const double expectedTotalEnergyHarvestedJ = m_expectedEnergyJ;

    // The energy source also receives the energy harvested since then
    const double expectedEnergyHarvestedUntilNowJ =
        m_expectedEnergyJ +
        harvester->GetPower() * (Simulator::Now() - m_lastPowerChange).GetSeconds();
    const double expectedRemainingEnergyJ =
        source->GetInitialEnergy() + expectedEnergyHarvestedUntilNowJ;
    const double remainingEnergyJ = source->GetRemainingEnergy();
    const double totalEnergyHarvestedJ = harvester->GetTotalEnergyHarvested();

    source->Dispose();
    harvester->Dispose();
    Simulator::Destroy();

    NS_TEST_ASSERT_MSG_GT(expectedTotalEnergyHarvestedJ, 0, "No energy was harvested");
    NS_TEST_ASSERT_MSG_EQ_TOL(m_totalEnergyHarvestedJ,
                              expectedTotalEnergyHarvestedJ,
                              tolerance,
                              "Incorrect total energy harvested");
    NS_TEST_ASSERT_MSG_EQ_TOL(totalEnergyHarvestedJ,
                              expectedEnergyHarvestedUntilNowJ,
                              tolerance,
                              "Incorrect total energy harvested until now");
    NS_TEST_ASSERT_MSG_EQ_TOL(remainingEnergyJ,
                              expectedRemainingEnergyJ,
                              tolerance,
                              "Incorrect remaining energy in the energy source");
}

/**
 * @ingroup energy-tests
 *
 * @brief Energy harvester TestSuite
 */
class BasicEnergyHarvesterTestSuite : public TestSuite
{
  public:
    BasicEnergyHarvesterTestSuite();
};

BasicEnergyHarvesterTestSuite::BasicEnergyHarvesterTestSuite()
    : TestSuite("basic-energy-harvester", Type::UNIT)
{
    AddTestCase(new BasicEnergyHarvesterTestCase, TestCase::Duration::QUICK);
    AddTestCase(new BasicEnergyHarvesterVaryingPowerTestCase, TestCase::Duration::QUICK);
}

/// create an instance of the test suite
static BasicEnergyHarvesterTestSuite g_basicEnergyHarvesterTestSuite;
