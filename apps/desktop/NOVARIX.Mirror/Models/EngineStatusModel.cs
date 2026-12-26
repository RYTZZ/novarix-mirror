namespace NOVARIX.Mirror.Models;

public sealed class EngineStatusModel
{
    public bool IsLoaded { get; init; }
    public string StatusMessage { get; init; } = string.Empty;
    public string EngineVersion { get; init; } = string.Empty;
}
