// Tests of the bench itself: a test tool that wrongly says PASS is worse than none.

using TestBench.Core;

namespace TestBench.Tests;

/// <summary>Checks the bench itself, using a pretend relay with scripted replies.</summary>
public class BenchTests
{
    private sealed class FakeRelay(params string[] replies) : IRelayClient
    {
        private readonly Queue<string> _replies = new(replies);
        public List<string> Sent { get; } = [];

        public Task<string> SendAsync(string command)
        {
            Sent.Add(command);
            return _replies.TryDequeue(out var reply)
                ? Task.FromResult(reply)
                : throw new IOException("closed");
        }
    }

    private static readonly TestCase TwoSteps =
        new("Two steps", "", [new TestStep("RESET", "OK"), new TestStep("STATUS", "NORMAL")]);

    [Fact]
    public async Task PassesWhenEveryReplyMatches()
    {
        var run = await TestRunner.RunAsync(new FakeRelay("OK", "NORMAL"), [TwoSteps]);
        Assert.True(Assert.Single(run.Results).Passed);
    }

    [Fact]
    public async Task FailsAndExplainsAWrongReply()
    {
        var run = await TestRunner.RunAsync(new FakeRelay("OK", "TRIPPED"), [TwoSteps]);
        var result = Assert.Single(run.Results);
        Assert.False(result.Passed);
        Assert.Equal("Step 2, STATUS: expected NORMAL, got TRIPPED", result.Detail);
    }

    [Fact]
    public async Task ContinuesWithTheNextCaseAfterAFailure()
    {
        var relay = new FakeRelay("ERROR", "OK", "NORMAL"); // the first case stops at step 1
        var run = await TestRunner.RunAsync(relay, [TwoSteps, TwoSteps]);
        Assert.Equal([false, true], run.Results.Select(r => r.Passed));
        Assert.Equal(["RESET", "RESET", "STATUS"], relay.Sent);
    }

    [Fact]
    public async Task ALostConnectionIsNotReportedAsATestResult()
    {
        await Assert.ThrowsAsync<IOException>(() => TestRunner.RunAsync(new FakeRelay("OK"), [TwoSteps]));
    }

    [Fact]
    public void ReportShowsFailuresAndEscapesText()
    {
        string html = HtmlReport.Create(new TestRun(
            [new TestResult(TwoSteps, true, ""), new TestResult(TwoSteps, false, "got <b>")],
            DateTimeOffset.UnixEpoch));
        Assert.Contains("1 of 2 tests passed", html);
        Assert.Contains("Overall: <span class=\"FAIL\">FAIL</span>", html);
        Assert.Contains("got &lt;b&gt;", html);
    }

    [Fact]
    public void AnEmptyRunIsNotAPass()
    {
        Assert.False(new TestRun([], DateTimeOffset.UnixEpoch).Passed);
    }
}
