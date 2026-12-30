// The 14 test cases the bench runs. Add a case here and it appears in the app,
// the report and CI.

namespace TestBench.Core;

/// <summary>
/// The test plan for the relay. Expected results come from the design rules and
/// the published formula, not from watching what the relay does.
/// </summary>
/// <remarks>
/// Boundary value testing: most cases sit right at a limit (499 ms, 500 ms,
/// exactly 5 A), because that is where mistakes such as &gt; for &gt;= show up.
/// </remarks>
public static class RelayTests
{
    public static IReadOnlyList<TestCase> All { get; } =
    [
        // 5 A pickup, trips after 500 ms.
        Definite("Normal current", "Does not trip below pickup",
            Inject("4.9", 10000), Status("NORMAL")),

        Definite("Current at pickup", "Exactly 5 A is not a fault",
            Inject("5.0", 10000), Status("NORMAL")),

        Definite("Just before the delay", "Waits the full delay",
            Inject("10.0", 499), Status("TIMING")),

        Definite("Exactly at the delay", "Trips as soon as the delay is reached",
            Inject("10.0", 400), Inject("10.0", 100), Status("TRIPPED")),

        Definite("Two short spikes", "Timing restarts when the current drops",
            Inject("10.0", 400), Inject("1.0", 100), Inject("10.0", 400), Status("TIMING")),

        Definite("Trip is held", "Stays tripped after the current returns to normal",
            Inject("10.0", 500), Inject("0", 10000), Status("TRIPPED")),

        Definite("Reset", "Reset clears a trip",
            Inject("10.0", 500), Status("TRIPPED"), Ok("RESET"), Status("NORMAL")),

        Definite("Reset during a fault", "Timing starts again from zero",
            Inject("10.0", 500), Ok("RESET"),
            Inject("10.0", 499), Status("TIMING"),
            Inject("10.0", 1), Status("TRIPPED")),

        Definite("New settings", "Pickup and delay can be changed",
            Ok("SET PICKUP 20"), Ok("SET DELAY 100"),
            Inject("15.0", 5000), Status("NORMAL"),
            Inject("25.0", 100), Status("TRIPPED")),

        Definite("Bad commands", "Rejects bad input without changing state",
            Inject("10.0", 499),
            new TestStep("INJECT ten 100", "ERROR bad number: ten"),
            new TestStep("INJECT -1 100", "ERROR current must be zero or more"),
            new TestStep("SET DELAY 0", "ERROR delay must be more than zero"),
            new TestStep("OPEN BREAKER", "ERROR unknown command"),
            Status("TIMING"),
            Inject("10.0", 1), Status("TRIPPED")),

        // 5 A pickup, IEEE very inverse curve.
        InverseTime(amps: 10, tripMs: 7028),
        InverseTime(amps: 25, tripMs: 1308),
        InverseTime(amps: 50, tripMs: 689),

        Inverse("Inverse: two short spikes", "Timing restarts when the current drops",
            Inject("10.0", 6000), Inject("1.0", 100), Inject("10.0", 6000), Status("TIMING")),
    ];

    // Each case sets everything it relies on, so the order does not matter and
    // nothing is left over from an earlier case.
    private static TestCase Definite(string name, string purpose, params TestStep[] steps) =>
        new(name, purpose,
            [Ok("SET CURVE DEFINITE"), Ok("SET PICKUP 5.0"), Ok("SET DELAY 500"), Ok("RESET"), .. steps]);

    private static TestCase Inverse(string name, string purpose, params TestStep[] steps) =>
        new(name, purpose,
            [Ok("SET CURVE INVERSE"), Ok("SET PICKUP 5.0"), Ok("SET DIAL 1.0"), Ok("RESET"), .. steps]);

    // Checks the trip time to within 1%: not tripped just before, tripped just after.
    private static TestCase InverseTime(int amps, int tripMs)
    {
        int margin = tripMs / 100;
        return Inverse($"Inverse: {amps} A", $"Trips at {tripMs} ms, within 1%",
            Inject(amps.ToString(), tripMs - margin), Status("TIMING"),
            Inject(amps.ToString(), 2 * margin), Status("TRIPPED"));
    }

    private static TestStep Ok(string command) => new(command, "OK");
    private static TestStep Inject(string amps, int ms) => Ok($"INJECT {amps} {ms}");
    private static TestStep Status(string expected) => new("STATUS", expected);
}
