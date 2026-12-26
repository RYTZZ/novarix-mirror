using System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;
using NOVARIX.Mirror.ViewModels;

namespace NOVARIX.Mirror.Views;

public sealed partial class DashboardPage : Page
{
    private readonly DispatcherTimer timer = new() { Interval = TimeSpan.FromSeconds(1) };

    public DashboardPage()
    {
        InitializeComponent();
        timer.Tick += (_, _) => ViewModel?.Refresh();
        Unloaded += (_, _) => timer.Stop();
    }

    public DashboardViewModel ViewModel { get; private set; } = null!;

    protected override void OnNavigatedTo(NavigationEventArgs e)
    {
        base.OnNavigatedTo(e);
        if (e.Parameter is MainViewModel main)
        {
            ViewModel = main.Dashboard;
            ViewModel.Refresh();
            Bindings.Update();
            timer.Start();
        }
    }

    protected override void OnNavigatedFrom(NavigationEventArgs e)
    {
        timer.Stop();
        base.OnNavigatedFrom(e);
    }
}
