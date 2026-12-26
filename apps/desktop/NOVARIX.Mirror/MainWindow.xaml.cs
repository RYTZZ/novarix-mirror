using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using NOVARIX.Mirror.ViewModels;
using NOVARIX.Mirror.Views;

namespace NOVARIX.Mirror;

public sealed partial class MainWindow : Window
{
    private readonly MainViewModel viewModel = new();

    public MainWindow()
    {
        InitializeComponent();
        Title = "NOVARIX Mirror";
        viewModel.Initialize();
        NavView.SelectedItem = NavView.MenuItems[0];
        Closed += (_, _) => viewModel.Shutdown();
    }

    private void NavView_SelectionChanged(NavigationView sender, NavigationViewSelectionChangedEventArgs args)
    {
        if (args.SelectedItem is not NavigationViewItem item) return;
        var tag = item.Tag?.ToString();
        var pageType = tag switch
        {
            "diagnostics" => typeof(DiagnosticsPage),
            "settings" => typeof(SettingsPage),
            "about" => typeof(AboutPage),
            _ => typeof(DashboardPage)
        };
        ContentFrame.Navigate(pageType, viewModel.Status);
    }
}
