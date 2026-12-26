using System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;
using NOVARIX.Mirror.ViewModels;

namespace NOVARIX.Mirror.Views;

public sealed partial class DiagnosticsPage : Page
{
    private readonly DispatcherTimer timer = new() { Interval = TimeSpan.FromSeconds(1) };
    private MainViewModel? main;
    private int shownLines = -1;

    public DiagnosticsPage()
    {
        InitializeComponent();
        timer.Tick += (_, _) => Refresh();
        Unloaded += (_, _) => timer.Stop();
    }

    protected override void OnNavigatedTo(NavigationEventArgs e)
    {
        base.OnNavigatedTo(e);
        main = e.Parameter as MainViewModel;
        Refresh();
        timer.Start();
    }

    protected override void OnNavigatedFrom(NavigationEventArgs e)
    {
        timer.Stop();
        base.OnNavigatedFrom(e);
    }

    private void Refresh()
    {
        if (main is null) return;
        var status = main.Status;
        EngineVersionText.Text = string.IsNullOrEmpty(status.EngineVersion)
            ? "Engine version: unavailable"
            : $"Engine version: {status.EngineVersion}";
        var service = main.EngineService;
        ReceiverText.Text = $"Receiver: {service.ReceiverState}, port {service.ReceiverPort}, connection attempts {service.ConnectionAttempts}";
        var lines = service.SnapshotLogs();
        if (lines.Count == shownLines) return;
        shownLines = lines.Count;
        LogList.ItemsSource = lines;
        if (lines.Count > 0) LogList.ScrollIntoView(lines[^1]);
    }
}
