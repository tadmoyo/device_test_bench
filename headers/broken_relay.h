#pragma once

#include "relay.h"

// A relay with a deliberate bug, used to prove that the test bench can fail.

// The bug: it ignores normal readings, so the timing is never cleared when the
// current drops. Two short, harmless spikes add up and cause a false trip.
class BrokenRelay : public Relay
{
    public:
        using Relay::Relay; // same constructor as Relay

        void update(double amps, int elapsedMs) override
        {
            const bool isNormal = amps >= 0 && amps <= pickupAmps();
            if (!isNormal)
                Relay::update(amps, elapsedMs);
        }
};
