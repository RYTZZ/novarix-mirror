namespace NOVARIX.Mirror.Models;

public sealed record NetworkInterfaceOption(uint Index, string DisplayName)
{
    public override string ToString() => DisplayName;
}
