// Turns a finished run into a report that opens in any browser.

using System.Net;
using System.Text;

namespace TestBench.Core;

public static class HtmlReport
{
    /// <summary>Builds a self-contained web page that lists every test and its result.</summary>
    public static string Create(TestRun run)
    {
        var rows = new StringBuilder();
        foreach (var result in run.Results)
        {
            rows.AppendLine(
                $"<tr><td>{Encode(result.Case.Name)}</td><td>{Encode(result.Case.Purpose)}</td>" +
                $"<td class=\"{Word(result.Passed)}\">{Word(result.Passed)}</td><td>{Encode(result.Detail)}</td></tr>");
        }

        return $$"""
            <!DOCTYPE html>
            <html lang="en">
            <head>
            <meta charset="utf-8">
            <title>Relay test report</title>
            <style>
            body { font-family: "Segoe UI", sans-serif; margin: 2rem; color: #1b1b1b; background: #fff; }
            table { border-collapse: collapse; }
            th, td { border: 1px solid #ccc; padding: .4rem .7rem; text-align: left; }
            .PASS { color: #0a6b2d; font-weight: bold; }
            .FAIL { color: #b00020; font-weight: bold; }
            </style>
            </head>
            <body>
            <h1>Relay test report</h1>
            <p>Overall: <span class="{{Word(run.Passed)}}">{{Word(run.Passed)}}</span>, {{run.PassedCount}} of {{run.Results.Count}} tests passed.</p>
            <p>Finished {{run.FinishedAt:yyyy-MM-dd HH:mm:ss zzz}}</p>
            <table>
            <tr><th>Test</th><th>Purpose</th><th>Result</th><th>What went wrong</th></tr>
            {{rows}}</table>
            </body>
            </html>
            """;
    }

    private static string Word(bool passed) => passed ? "PASS" : "FAIL";
    // Replies come from outside the bench, so they must not be able to add HTML.
    private static string Encode(string text) => WebUtility.HtmlEncode(text);
}
