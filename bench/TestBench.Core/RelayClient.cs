// The network side of the bench: one TCP connection to the C++ relay.

using System.Net.Sockets;

namespace TestBench.Core;

/// <summary>
/// Sends text commands to a device and returns its replies. An interface, so the
/// bench's own tests can swap in a pretend relay.
/// </summary>
public interface IRelayClient
{
    Task<string> SendAsync(string command);
}

/// <summary>
/// Talks to the real relay. After a timeout the connection must not be reused,
/// because a late reply would be taken as the answer to the next command.
/// </summary>
public sealed class RelayClient : IRelayClient, IDisposable
{
    private static readonly TimeSpan Timeout = TimeSpan.FromSeconds(3);

    private readonly TcpClient _tcp;
    private readonly StreamReader _reader;
    private readonly StreamWriter _writer;

    private RelayClient(TcpClient tcp)
    {
        _tcp = tcp;
        _reader = new StreamReader(tcp.GetStream());
        _writer = new StreamWriter(tcp.GetStream()) { NewLine = "\n", AutoFlush = true };
    }

    public static async Task<RelayClient> ConnectAsync(int port)
    {
        // NoDelay sends each short command at once instead of waiting for more.
        var tcp = new TcpClient { NoDelay = true };
        try
        {
            await tcp.ConnectAsync("127.0.0.1", port).WaitAsync(Timeout);
            return new RelayClient(tcp);
        }
        catch
        {
            tcp.Dispose();
            throw;
        }
    }

    /// <summary>Sends one command and waits for its one-line reply.</summary>
    public async Task<string> SendAsync(string command)
    {
        await _writer.WriteLineAsync(command).WaitAsync(Timeout);
        return await _reader.ReadLineAsync().WaitAsync(Timeout)
            ?? throw new IOException("The relay closed the connection.");
    }

    public void Dispose() => _tcp.Dispose();
}
