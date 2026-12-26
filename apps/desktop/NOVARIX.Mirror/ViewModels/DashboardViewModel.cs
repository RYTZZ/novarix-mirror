using System.Collections.ObjectModel;
using System.Linq;
using System.Threading.Tasks;
using Microsoft.UI.Xaml.Controls;
using NOVARIX.Mirror.Models;
using NOVARIX.Mirror.Services;

namespace NOVARIX.Mirror.ViewModels;

public sealed class DashboardViewModel : ObservableObject
{
    private const ushort DefaultPort = 7000;
    private readonly EngineService engine;
    private string receiverName = "NOVARIX Mirror";
    private object? selectedInterface;
    private bool busy;
    private NativeEngine.ReceiverState state = NativeEngine.ReceiverState.Stopped;
    private string receiverStatus = "Receiver stopped.";
    private string connectionInfo = string.Empty;
    private string errorMessage = string.Empty;

    public DashboardViewModel(EngineService engine, EngineStatusModel status)
    {
        this.engine = engine;
        EngineSeverity = status.IsLoaded ? InfoBarSeverity.Success : InfoBarSeverity.Error;
        EngineMessage = status.StatusMessage;
        RefreshInterfaces();
    }

    public InfoBarSeverity EngineSeverity { get; }
    public string EngineMessage { get; }
    public ObservableCollection<NetworkInterfaceOption> Interfaces { get; } = new();

    public string ReceiverName
    {
        get => receiverName;
        set => Set(ref receiverName, value);
    }

    public object? SelectedInterface
    {
        get => selectedInterface;
        set => Set(ref selectedInterface, value);
    }

    public string ReceiverStatus
    {
        get => receiverStatus;
        private set => Set(ref receiverStatus, value);
    }

    public string ConnectionInfo
    {
        get => connectionInfo;
        private set => Set(ref connectionInfo, value);
    }

    public string ErrorMessage
    {
        get => errorMessage;
        private set
        {
            if (Set(ref errorMessage, value)) OnPropertyChanged(nameof(HasError));
        }
    }

    public bool HasError => !string.IsNullOrEmpty(errorMessage);

    public bool IsRunning => state is NativeEngine.ReceiverState.Starting or NativeEngine.ReceiverState.Advertising;
    public bool CanStart => engine.IsLoaded && !busy && !IsRunning;
    public bool CanStop => engine.IsLoaded && !busy && IsRunning;
    public bool CanEditSettings => CanStart;

    public void RefreshInterfaces()
    {
        var previous = (SelectedInterface as NetworkInterfaceOption)?.Index ?? 0;
        Interfaces.Clear();
        foreach (var option in NetworkInterfaceService.GetOptions()) Interfaces.Add(option);
        SelectedInterface = Interfaces.FirstOrDefault(i => i.Index == previous) ?? Interfaces.FirstOrDefault();
    }

    public async void Start()
    {
        if (!CanStart) return;
        SetBusy(true);
        ErrorMessage = string.Empty;
        var name = ReceiverName.Trim();
        var index = (SelectedInterface as NetworkInterfaceOption)?.Index ?? 0;
        var (success, message) = await Task.Run(() => engine.StartReceiver(name, index, DefaultPort));
        if (!success) ErrorMessage = message;
        SetBusy(false);
        Refresh();
    }

    public async void Stop()
    {
        if (!CanStop) return;
        SetBusy(true);
        await Task.Run(engine.StopReceiver);
        SetBusy(false);
        Refresh();
    }

    public void OpenMirrorWindow()
    {
        var window = new Views.MirrorWindow();
        window.Activate();
    }

    public void Refresh()
    {
        state = engine.ReceiverState;
        ReceiverStatus = state switch
        {
            NativeEngine.ReceiverState.Starting => "Registering on the local network...",
            NativeEngine.ReceiverState.Advertising => $"Advertising as \"{ReceiverName.Trim()}\" on TCP port {engine.ReceiverPort}.",
            NativeEngine.ReceiverState.Failed => "Receiver failed. See the error below or the Diagnostics page.",
            _ => "Receiver stopped."
        };
        var attempts = engine.ConnectionAttempts;
        ConnectionInfo = IsRunning || attempts > 0
            ? $"Incoming connection attempts: {attempts}. Sessions are not implemented yet, so each one is closed."
            : string.Empty;
        if (state == NativeEngine.ReceiverState.Failed && !HasError) ErrorMessage = engine.LastError;
        NotifyCommandState();
    }

    private void SetBusy(bool value)
    {
        busy = value;
        NotifyCommandState();
    }

    private void NotifyCommandState()
    {
        OnPropertyChanged(nameof(IsRunning));
        OnPropertyChanged(nameof(CanStart));
        OnPropertyChanged(nameof(CanStop));
        OnPropertyChanged(nameof(CanEditSettings));
    }
}
