// The main window: runs the tests, shows each result as it arrives, saves the report.

using System.Collections.ObjectModel;
using System.IO;
using System.Net.Sockets;
using System.Windows;
using Microsoft.Win32;
using TestBench.Core;

namespace TestBench.App;

public partial class MainWindow : Window
{
    // The grid watches this list and adds a row whenever a result arrives.
    private readonly ObservableCollection<TestResult> _results = [];
    private TestRun? _run; // the last complete run, or null

    public MainWindow()
    {
        InitializeComponent();
        ResultsGrid.ItemsSource = _results;
    }

    private async void RunButton_Click(object sender, RoutedEventArgs e)
    {
        if (!int.TryParse(PortBox.Text, out int port) || port is < 1 or > 65535)
        {
            Summary.Text = "The port must be a number from 1 to 65535.";
            return;
        }

        RunButton.IsEnabled = false;
        SaveButton.IsEnabled = false; // a report is only offered for a complete run
        _results.Clear();
        Summary.Text = "Running...";

        try
        {
            using var client = await RelayClient.ConnectAsync(port);
            _run = await TestRunner.RunAsync(client, RelayTests.All, _results.Add);

            Summary.Text = $"{(_run.Passed ? "PASS" : "FAIL")}: {_run.PassedCount} of {_run.Results.Count} tests passed.";
            // Name the failures up here, because their rows may be scrolled out of view.
            if (!_run.Passed)
                Summary.Text += " Failed: " + string.Join(", ", _run.Results.Where(r => !r.Passed).Select(r => r.Case.Name));
            SaveButton.IsEnabled = true;
        }
        catch (Exception error) when (error is SocketException or IOException or TimeoutException)
        {
            Summary.Text = $"The run did not finish. Is the relay running on port {port}? ({error.Message})";
        }
        finally
        {
            RunButton.IsEnabled = true;
        }
    }

    private void SaveButton_Click(object sender, RoutedEventArgs e)
    {
        if (_run is null)
            return;

        var dialog = new SaveFileDialog
        {
            FileName = $"relay-report-{_run.FinishedAt:yyyy-MM-dd-HHmmss}.html",
            Filter = "Web page (*.html)|*.html"
        };
        if (dialog.ShowDialog(this) != true)
            return;

        try
        {
            File.WriteAllText(dialog.FileName, HtmlReport.Create(_run));
        }
        catch (Exception error) when (error is IOException or UnauthorizedAccessException)
        {
            MessageBox.Show(this, error.Message, "The report was not saved");
        }
    }
}
