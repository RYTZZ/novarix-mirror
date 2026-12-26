using NOVARIX.Mirror.Models;
using NOVARIX.Mirror.Services;

namespace NOVARIX.Mirror.ViewModels;

public sealed class MainViewModel
{
    public EngineService EngineService { get; } = new();
    public EngineStatusModel Status { get; private set; } = new();

    public void Initialize()
    {
        Status = EngineService.Start();
    }

    public void Shutdown()
    {
        EngineService.Dispose();
    }
}
