// Runs test cases against a relay and compares each reply with the expected one.

namespace TestBench.Core;

public static class TestRunner
{
    /// <summary>
    /// Runs every case in order and reports each result as soon as it is known.
    /// A wrong reply fails that case. A lost connection throws, because the
    /// remaining cases could not be judged fairly.
    /// </summary>
    public static async Task<TestRun> RunAsync(
        IRelayClient client,
        IEnumerable<TestCase> cases,
        Action<TestResult>? onResult = null)
    {
        var results = new List<TestResult>();
        foreach (var testCase in cases)
        {
            var result = await RunCaseAsync(client, testCase);
            results.Add(result);
            onResult?.Invoke(result);
        }
        return new TestRun(results, DateTimeOffset.Now);
    }

    private static async Task<TestResult> RunCaseAsync(IRelayClient client, TestCase testCase)
    {
        for (int i = 0; i < testCase.Steps.Count; i++)
        {
            var step = testCase.Steps[i];
            string actual = await client.SendAsync(step.Command);
            if (actual != step.Expected)
            {
                return new TestResult(testCase, false,
                    $"Step {i + 1}, {step.Command}: expected {step.Expected}, got {actual}");
            }
        }
        return new TestResult(testCase, true, "");
    }
}
