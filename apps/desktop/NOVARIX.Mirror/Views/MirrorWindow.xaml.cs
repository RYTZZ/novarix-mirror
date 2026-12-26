using Microsoft.UI.Windowing;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Input;

namespace NOVARIX.Mirror.Views;

public sealed partial class MirrorWindow : Window
{
    public MirrorWindow()
    {
        InitializeComponent();
        Title = "NOVARIX Mirror - iPhone";
    }

    private void Root_DoubleTapped(object sender, DoubleTappedRoutedEventArgs e)
    {
        var presenter = AppWindow.Presenter;
        var next = presenter.Kind == AppWindowPresenterKind.FullScreen
            ? AppWindowPresenterKind.Overlapped
            : AppWindowPresenterKind.FullScreen;
        AppWindow.SetPresenter(next);
    }
}
