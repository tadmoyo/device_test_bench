// End-to-end tests: the C# bench and the C++ relay together, over a real connection.

using System.Net.Sockets;
using System.Text;
using TestBench.Core;

namespace TestBench.Tests;

/// <summary>Runs the bench against the real C++ relay over TCP.</summary>
public class RealRelayTests
{
    [Fact]
    public async Task AGoodRelayPassesEveryTest()
    {
        using var device = await RelayDevice.StartAsync();
        using var client = await device.ConnectAsync();
        var run = await TestRunner.RunAsync(client, RelayTests.All);
        SaveReport("good-relay.html", run);
        Assert.Empty(run.Results.Where(r => !r.Passed).Select(r => $"{r.Case.Name}: {r.Detail}"));
    }

    [Fact]
    public async Task TheBrokenRelayIsCaughtByTheSpikeTests()
    {
        using var device = await RelayDevice.StartAsync(broken: true);
        using var client = await device.ConnectAsync();
        var run = await TestRunner.RunAsync(client, RelayTests.All);
        SaveReport("broken-relay.html", run);
        Assert.Equal(
            ["Two short spikes", "Inverse: two short spikes"],
            run.Results.Where(r => !r.Passed).Select(r => r.Case.Name));
    }

    [Fact]
    public async Task ASecondRunOnTheSameRelayGivesTheSameResult()
    {
        using var device = await RelayDevice.StartAsync();
        for (int i = 0; i < 2; i++)
        {
            using var client = await device.ConnectAsync();
            var run = await TestRunner.RunAsync(client, RelayTests.All.Reverse());
            Assert.All(run.Results, r => Assert.True(r.Passed, r.Detail));
        }
    }

    [Fact]
    public async Task CommandsMayArriveInPiecesOrTogether()
    {
        using var device = await RelayDevice.StartAsync();
        using var tcp = new TcpClient { NoDelay = true };
        await tcp.ConnectAsync("127.0.0.1", device.Port);
        var stream = tcp.GetStream();
        using var reader = new StreamReader(stream);

        await stream.WriteAsync(Encoding.ASCII.GetBytes("INJECT 10 5"));
        await Task.Delay(50);
        await stream.WriteAsync(Encoding.ASCII.GetBytes("00\nSTATUS\nRESET\nSTAT"));
        await Task.Delay(50);
        await stream.WriteAsync(Encoding.ASCII.GetBytes("US\n"));

        foreach (string expected in new[] { "OK", "TRIPPED", "OK", "NORMAL" })
            Assert.Equal(expected, await reader.ReadLineAsync().WaitAsync(TimeSpan.FromSeconds(3)));
    }

    [Fact]
    public async Task AnEndlessLineIsRefusedAndTheRelayKeepsWorking()
    {
        using var device = await RelayDevice.StartAsync();
        using (var tcp = new TcpClient())
        {
            await tcp.ConnectAsync("127.0.0.1", device.Port);
            await tcp.GetStream().WriteAsync(Encoding.ASCII.GetBytes(new string('A', 300)));
            using var reader = new StreamReader(tcp.GetStream());
            Assert.Equal("ERROR line too long", await reader.ReadLineAsync().WaitAsync(TimeSpan.FromSeconds(3)));
        }

        using var next = await device.ConnectAsync();
        Assert.Equal("NORMAL", await next.SendAsync("STATUS"));
    }

    [Fact]
    public async Task ConnectingWithNoRelayFails()
    {
        int port;
        using (var device = await RelayDevice.StartAsync())
            port = device.Port;
        await Assert.ThrowsAnyAsync<Exception>(() => RelayClient.ConnectAsync(port));
    }

    // CI sets REPORT_DIR to keep the reports from each run.
    private static void SaveReport(string name, TestRun run)
    {
        if (Environment.GetEnvironmentVariable("REPORT_DIR") is { Length: > 0 } folder)
        {
            Directory.CreateDirectory(folder);
            File.WriteAllText(Path.Combine(folder, name), HtmlReport.Create(run));
        }
    }
}
