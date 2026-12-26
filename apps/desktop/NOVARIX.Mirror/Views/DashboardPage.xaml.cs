using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;
using NOVARIX.Mirror.Models;

namespace NOVARIX.Mirror.Views;

public sealed partial class DashboardPage : Page
{
    public DashboardPage()
    {
        InitializeComponent();
    }

    protected override void OnNavigatedTo(NavigationEventArgs e)
    {
        base.OnNavigatedTo(e);
        if (e.Parameter is EngineStatusModel status)
        {
            EngineStatus.Severity = status.IsLoaded ? InfoBarSeverity.Success : InfoBarSeverity.Error;
            EngineStatus.Message = status.StatusMessage;
        }
    }
}
