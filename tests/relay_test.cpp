// Unit tests for the trip logic in relay.cpp.

#include <gtest/gtest.h>

#include <climits>
#include <cmath>
#include <stdexcept>

#include "broken_relay.h"
#include "relay.h"

// Every test starts with a new relay: 5 A pickup, 500 ms delay.
class RelayTest : public ::testing::Test
{
    protected:
        Relay relay{5.0, 500};
};

// ---- Definite time ----

TEST_F(RelayTest, StartsNormal)
{
    EXPECT_FALSE(relay.isTripped());
    EXPECT_FALSE(relay.isTiming());
}

TEST_F(RelayTest, DoesNotTripBeforeTheDelay)
{
    relay.update(10, 499);
    EXPECT_FALSE(relay.isTripped());
    EXPECT_TRUE(relay.isTiming());
}

TEST_F(RelayTest, TripsExactlyAtTheDelay)
{
    relay.update(10, 400);
    relay.update(10, 100);
    EXPECT_TRUE(relay.isTripped());
}

TEST_F(RelayTest, CurrentEqualToPickupIsNotAFault)
{
    relay.update(5.0, 10000);
    EXPECT_FALSE(relay.isTripped());
    EXPECT_FALSE(relay.isTiming());
}

TEST_F(RelayTest, DropInCurrentRestartsTheTiming)
{
    relay.update(10, 400);
    relay.update(1, 100);
    relay.update(10, 400);
    EXPECT_FALSE(relay.isTripped());
}

TEST_F(RelayTest, StaysTrippedAfterCurrentReturnsToNormal)
{
    relay.update(10, 500);
    relay.update(0, 10000);
    EXPECT_TRUE(relay.isTripped());
}

TEST_F(RelayTest, VeryLongReadingsDoNotOverflow)
{
    relay.setDelay(INT_MAX);
    relay.update(10, INT_MAX - 1);
    EXPECT_FALSE(relay.isTripped());
    relay.update(10, INT_MAX);
    EXPECT_TRUE(relay.isTripped());
}

// ---- Reset ----

TEST_F(RelayTest, ResetClearsATrip)
{
    relay.update(10, 500);
    relay.reset();
    EXPECT_FALSE(relay.isTripped());
}

TEST_F(RelayTest, ResetDuringAFaultStartsTheTimingAgain)
{
    relay.update(10, 500);
    relay.reset();
    relay.update(10, 499);
    EXPECT_FALSE(relay.isTripped());
    relay.update(10, 1);
    EXPECT_TRUE(relay.isTripped());
}

// ---- Inverse time ----

TEST_F(RelayTest, InverseTimesMatchTheIeeeFormula)
{
    // Worked by hand from 19.61 / (M^2 - 1) + 0.491
    EXPECT_NEAR(relay.inverseTripMs(10), 7027.7, 0.1); // M = 2
    EXPECT_NEAR(relay.inverseTripMs(25), 1308.1, 0.1); // M = 5
    EXPECT_NEAR(relay.inverseTripMs(50), 689.1, 0.1);  // M = 10
}

TEST_F(RelayTest, InverseTripsAtTheCalculatedTime)
{
    relay.setCurve(Curve::Inverse);
    relay.update(10, 7027);
    EXPECT_FALSE(relay.isTripped());
    relay.update(10, 1);
    EXPECT_TRUE(relay.isTripped());
}

TEST_F(RelayTest, InverseAddsUpAChangingCurrent)
{
    relay.setCurve(Curve::Inverse);
    relay.update(10, 3514); // half of the wait at 10 A
    relay.update(25, 640);  // just under half of the wait at 25 A
    EXPECT_FALSE(relay.isTripped());
    relay.update(25, 20);
    EXPECT_TRUE(relay.isTripped());
}

TEST_F(RelayTest, TimeDialScalesTheInverseTime)
{
    const double normal = relay.inverseTripMs(10);
    relay.setTimeDial(2.0);
    EXPECT_NEAR(relay.inverseTripMs(10), 2 * normal, 0.001);
}

TEST_F(RelayTest, InverseRestartsWhenCurrentDrops)
{
    relay.setCurve(Curve::Inverse);
    relay.update(10, 6000);
    relay.update(1, 1);
    relay.update(10, 6000);
    EXPECT_FALSE(relay.isTripped());
}

// ---- Settings ----

TEST_F(RelayTest, ChangingASettingRestartsTimingButKeepsATrip)
{
    relay.update(10, 400);
    relay.setPickup(6);
    EXPECT_FALSE(relay.isTiming());

    relay.update(10, 500);
    relay.setDelay(1000);
    EXPECT_TRUE(relay.isTripped());
}

TEST_F(RelayTest, RejectsBadValues)
{
    EXPECT_THROW(Relay(0, 500), std::invalid_argument);
    EXPECT_THROW(relay.setPickup(-1), std::invalid_argument);
    EXPECT_THROW(relay.setPickup(NAN), std::invalid_argument);
    EXPECT_THROW(relay.setDelay(0), std::invalid_argument);
    EXPECT_THROW(relay.setTimeDial(INFINITY), std::invalid_argument);
    EXPECT_THROW(relay.update(-1, 100), std::invalid_argument);
    EXPECT_THROW(relay.update(NAN, 100), std::invalid_argument);
    EXPECT_THROW(relay.update(10, 0), std::invalid_argument);
}

// ---- The deliberate bug ----

TEST(BrokenRelayTest, TripsOnTwoShortSpikes)
{
    BrokenRelay relay(5.0, 500);
    relay.update(10, 400);
    relay.update(1, 100);
    relay.update(10, 400);
    EXPECT_TRUE(relay.isTripped()); // a good relay would not trip here
}
