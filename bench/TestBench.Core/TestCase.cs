// The data the bench works with: steps, cases, results and a finished run.

namespace TestBench.Core;

/// <summary>One command to send, and the exact reply a correct relay gives.</summary>
public record TestStep(string Command, string Expected);

/// <summary>A named list of steps. It passes only if every reply matches.</summary>
public record TestCase(string Name, string Purpose, IReadOnlyList<TestStep> Steps);

/// <summary>The outcome of one test case. Detail explains a failure.</summary>
public record TestResult(TestCase Case, bool Passed, string Detail)
{
    // Screen readers read this text for each row in the app.
    public override string ToString() => $"{(Passed ? "PASS" : "FAIL")}: {Case.Name}";
}

/// <summary>A finished run. The one place that decides whether a run passed.</summary>
public record TestRun(IReadOnlyList<TestResult> Results, DateTimeOffset FinishedAt)
{
    public int PassedCount => Results.Count(r => r.Passed);

    // An empty run proves nothing, so it does not count as a pass.
    public bool Passed => Results.Count > 0 && PassedCount == Results.Count;
}
