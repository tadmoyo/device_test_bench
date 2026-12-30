// The simulated overcurrent relay: its settings, its state and its trip rules.
// Knows nothing about text commands or the network, so tests can use it directly.

#pragma once

// How the relay decides how long to wait before it trips.
enum class Curve
{
    Definite, // always wait the same time (delayMs)
    Inverse   // the higher the current, the shorter the wait
};

// A simulated overcurrent relay.

// It trips when the current stays above "pickup" for too long, and stays
// tripped until reset() is called.

// The relay never reads a clock. The caller says how much time went by, so a
// test can simulate ten seconds instantly and get the same answer every run.
class Relay
{
    private:
        double pickupAmps_;
        int delayMs_;
        // scales the inverse curve: 2.0 waits twice as long
        double timeDial_ = 1.0; 
        Curve curve_ = Curve::Definite;

        // Definite curve. Wider than int, so adding a long reading cannot overflow.
        long long timeAboveMs_ = 0;
        // Inverse curve. 0 = just started, 1 = trip.
        double inverseProgress_ = 0;
        bool tripped_ = false;

        void clearTiming();

    public:
        Relay(double pickupAmps, int delayMs);
        virtual ~Relay() = default;

        // One reading: this current flowed for this long.
        // Virtual so that BrokenRelay can get it wrong on purpose.
        virtual void update(double amps, int elapsedMs);

        // Clears a trip and restarts the timing from zero. If the current is
        // still too high, the relay will time it again and trip again.
        void reset();

        // Changing a setting restarts the timing, but never clears a trip.
        // Bad values throw std::invalid_argument and change nothing.
        void setPickup(double amps);
        void setDelay(int ms);
        void setTimeDial(double dial);
        void setCurve(Curve curve);

        bool isTripped() const;
        // above pickup, but not tripped yet
        bool isTiming() const;
        double pickupAmps() const;

        // Milliseconds the inverse curve takes to trip at this current.
        // Only meaningful above pickup.
        double inverseTripMs(double amps) const;
};
