using NOVARIX.Mirror.Models;
using NOVARIX.Mirror.Services;

namespace NOVARIX.Mirror.ViewModels;

public sealed class MainViewModel
{
    public EngineService EngineService { get; } = new();
    public EngineStatusModel Status { get; private set; } = new();
    public DashboardViewModel Dashboard { get; private set; } = null!;

    public void Initialize()
    {
        Status = EngineService.Start();
        Dashboard = new DashboardViewModel(EngineService, Status);
    }

    public void Shutdown()
    {
        EngineService.Dispose();
    }
}
