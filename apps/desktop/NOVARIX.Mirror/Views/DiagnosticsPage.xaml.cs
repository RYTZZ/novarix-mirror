using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;
using NOVARIX.Mirror.Models;

namespace NOVARIX.Mirror.Views;

public sealed partial class DiagnosticsPage : Page
{
    public DiagnosticsPage()
    {
        InitializeComponent();
    }

    protected override void OnNavigatedTo(NavigationEventArgs e)
    {
        base.OnNavigatedTo(e);
        if (e.Parameter is EngineStatusModel status)
        {
            EngineVersionText.Text = string.IsNullOrEmpty(status.EngineVersion)
                ? "Engine version: unavailable"
                : $"Engine version: {status.EngineVersion}";
        }
    }
}
