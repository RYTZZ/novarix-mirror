using System.Collections.Generic;
using System.Linq;
using System.Net.NetworkInformation;
using NOVARIX.Mirror.Models;

namespace NOVARIX.Mirror.Services;

public static class NetworkInterfaceService
{
    public static IReadOnlyList<NetworkInterfaceOption> GetOptions()
    {
        var options = new List<NetworkInterfaceOption> { new(0, "Automatic") };
        foreach (var nic in NetworkInterface.GetAllNetworkInterfaces())
        {
            if (nic.OperationalStatus != OperationalStatus.Up) continue;
            if (nic.NetworkInterfaceType is NetworkInterfaceType.Loopback or NetworkInterfaceType.Tunnel) continue;
            if (!nic.Supports(NetworkInterfaceComponent.IPv4)) continue;
            var properties = nic.GetIPProperties();
            var ipv4 = properties.GetIPv4Properties();
            if (ipv4 is null) continue;
            var address = properties.UnicastAddresses
                .FirstOrDefault(a => a.Address.AddressFamily == System.Net.Sockets.AddressFamily.InterNetwork);
            if (address is null) continue;
            options.Add(new NetworkInterfaceOption((uint)ipv4.Index, $"{nic.Name} ({address.Address})"));
        }
        return options;
    }
}
