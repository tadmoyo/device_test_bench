// The trip logic declared in relay.h.

#include "relay.h"

#include <cmath>
#include <stdexcept>

namespace
{
    // IEEE C37.112 "very inverse" curve, in seconds:
    //     time = dial * (A / (M^2 - 1) + B),  where M = current / pickup
    const double CURVE_A = 19.61;
    const double CURVE_B = 0.491;

    // Also rejects NaN and infinity.
    void requirePositive(double value, const char* message)
    {
        if (!std::isfinite(value) || value <= 0)
            throw std::invalid_argument(message);
    }
}

Relay::Relay(double pickupAmps, int delayMs)
{
    setPickup(pickupAmps);
    setDelay(delayMs);
}

void Relay::update(double amps, int elapsedMs)
{
    if (!std::isfinite(amps) || amps < 0)
        throw std::invalid_argument("current must be zero or more");
    if (elapsedMs <= 0)
        throw std::invalid_argument("time must be more than zero");

    // stays tripped until reset()
    if (tripped_) return; 

    if (amps <= pickupAmps_)
    {
        // the current went back to normal
        clearTiming(); 
        return;
    }

    if (curve_ == Curve::Definite)
    {
        // Whole milliseconds, not fractions, so the trip point is exact.
        timeAboveMs_ += elapsedMs;
        if (timeAboveMs_ >= delayMs_)
            tripped_ = true;
    }
    else
    {
        // Each reading uses up a share of the total wait. Adding shares is what
        // lets the current change part way through a fault.
        inverseProgress_ += elapsedMs / inverseTripMs(amps);
        if (inverseProgress_ >= 1.0)
            tripped_ = true;
    }
}

void Relay::reset()
{
    tripped_ = false;
    clearTiming();
}

void Relay::clearTiming()
{
    timeAboveMs_ = 0;
    inverseProgress_ = 0;
}

void Relay::setPickup(double amps)
{
    requirePositive(amps, "pickup must be more than zero");
    pickupAmps_ = amps;
    clearTiming();
}

void Relay::setDelay(int ms)
{
    if (ms <= 0)
        throw std::invalid_argument("delay must be more than zero");
    delayMs_ = ms;
    clearTiming();
}

void Relay::setTimeDial(double dial)
{
    requirePositive(dial, "time dial must be more than zero");
    timeDial_ = dial;
    clearTiming();
}

void Relay::setCurve(Curve curve)
{
    curve_ = curve;
    clearTiming();
}

bool Relay::isTripped() const { return tripped_; }

bool Relay::isTiming() const
{
    return !tripped_ && (timeAboveMs_ > 0 || inverseProgress_ > 0);
}

double Relay::pickupAmps() const { return pickupAmps_; }

double Relay::inverseTripMs(double amps) const
{
    double multiple = amps / pickupAmps_;
    double seconds = timeDial_ * (CURVE_A / (multiple * multiple - 1) + CURVE_B);
    return seconds * 1000;
}
