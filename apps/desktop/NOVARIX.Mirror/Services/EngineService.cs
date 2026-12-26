using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using NOVARIX.Mirror.Models;

namespace NOVARIX.Mirror.Services;

public sealed class EngineService : IDisposable
{
    private IntPtr engine;
    private NativeEngine.LogCallback? logCallback;
    private readonly List<string> logs = new();

    public IReadOnlyList<string> Logs => logs;

    public EngineStatusModel Start()
    {
        try
        {
            if (NativeEngine.AbiVersion() != NativeEngine.ExpectedAbi)
            {
                return new EngineStatusModel
                {
                    IsLoaded = false,
                    StatusMessage = "Engine version does not match the application. Reinstall NOVARIX Mirror."
                };
            }

            var folder = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "NOVARIX", "Mirror");
            Directory.CreateDirectory(folder);
            var result = NativeEngine.Create(Path.Combine(folder, "engine.log"), out engine);
            if (result != 0)
            {
                return new EngineStatusModel
                {
                    IsLoaded = false,
                    StatusMessage = $"Engine failed to start (code {result})."
                };
            }

            logCallback = (level, msgPtr, _) =>
            {
                var msg = Marshal.PtrToStringUTF8(msgPtr) ?? string.Empty;
                lock (logs)
                {
                    logs.Add($"[{level}] {msg}");
                }
            };
            NativeEngine.SetLogCallback(engine, logCallback, IntPtr.Zero);

            var version = Marshal.PtrToStringUTF8(NativeEngine.EngineVersion()) ?? "unknown";
            return new EngineStatusModel
            {
                IsLoaded = true,
                StatusMessage = "Engine loaded",
                EngineVersion = version
            };
        }
        catch (Exception error) when (error is DllNotFoundException or EntryPointNotFoundException or BadImageFormatException or InvalidOperationException or IOException or UnauthorizedAccessException)
        {
            return new EngineStatusModel
            {
                IsLoaded = false,
                StatusMessage = error.Message
            };
        }
    }

    public void Dispose()
    {
        if (engine != IntPtr.Zero)
        {
            NativeEngine.SetLogCallback(engine, null, IntPtr.Zero);
            NativeEngine.Destroy(engine);
            engine = IntPtr.Zero;
        }
        logCallback = null;
    }
}
