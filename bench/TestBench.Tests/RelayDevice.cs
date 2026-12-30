// Test helper that runs the C++ program built in bin/.

using System.Diagnostics;
using System.Net;
using System.Net.Sockets;
using TestBench.Core;

namespace TestBench.Tests;

/// <summary>Starts the real C++ relay program for a test, and stops it afterwards.</summary>
internal sealed class RelayDevice : IDisposable
{
    private readonly Process _process;
    public int Port { get; }

    private RelayDevice(Process process, int port)
    {
        _process = process;
        Port = port;
    }

    public static async Task<RelayDevice> StartAsync(bool broken = false)
    {
        int port = FindFreePort();
        string arguments = $"--port {port}" + (broken ? " --broken" : "");
        var process = Process.Start(new ProcessStartInfo(FindProgram(), arguments)
        {
            RedirectStandardOutput = true,
            UseShellExecute = false
        })!;

        // The program prints this line once it is ready for a client.
        while (await process.StandardOutput.ReadLineAsync() is { } line)
        {
            if (line.StartsWith("Relay listening"))
                return new RelayDevice(process, port);
        }
        throw new InvalidOperationException("The relay program stopped before it was ready.");
    }

    public Task<RelayClient> ConnectAsync() => RelayClient.ConnectAsync(Port);

    public void Dispose()
    {
        _process.Kill();
        _process.WaitForExit();
        _process.Dispose();
    }

    // Walks up from the test's own folder to the repo root, then into bin.
    private static string FindProgram()
    {
        string name = OperatingSystem.IsWindows() ? "main.exe" : "main";
        for (var folder = new DirectoryInfo(AppContext.BaseDirectory); folder != null; folder = folder.Parent)
        {
            string candidate = Path.Combine(folder.FullName, "bin", name);
            if (File.Exists(Path.Combine(folder.FullName, "CMakeLists.txt")) && File.Exists(candidate))
                return candidate;
        }
        throw new FileNotFoundException("Build the C++ relay first (see README).");
    }

    private static int FindFreePort()
    {
        var listener = new TcpListener(IPAddress.Loopback, 0); // 0 = any free port
        listener.Start();
        int port = ((IPEndPoint)listener.LocalEndpoint).Port;
        listener.Stop();
        return port;
    }
}
