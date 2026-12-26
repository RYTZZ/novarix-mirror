using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using NOVARIX.Mirror.Models;

namespace NOVARIX.Mirror.Services;

public sealed class EngineService : IDisposable
{
    private const int MaxLogLines = 500;
    private readonly object sync = new();
    private readonly List<string> logs = new();
    private IntPtr engine;
    private NativeEngine.LogCallback? logCallback;

    public bool IsLoaded => engine != IntPtr.Zero;

    public IReadOnlyList<string> SnapshotLogs()
    {
        lock (logs) return logs.ToArray();
    }

    public EngineStatusModel Start()
    {
        try
        {
            if (NativeEngine.AbiVersion() != NativeEngine.ExpectedAbi)
                return Failed("Engine version does not match the application. Reinstall NOVARIX Mirror.");

            var folder = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "NOVARIX", "Mirror");
            Directory.CreateDirectory(folder);
            var result = NativeEngine.Create(Path.Combine(folder, "engine.log"), out engine);
            if (result != 0)
                return Failed($"Engine failed to start (code {result}).");

            logCallback = OnLog;
            NativeEngine.SetLogCallback(engine, logCallback, IntPtr.Zero);

            return new EngineStatusModel
            {
                IsLoaded = true,
                StatusMessage = "Engine loaded",
                EngineVersion = Marshal.PtrToStringUTF8(NativeEngine.EngineVersion()) ?? "unknown"
            };
        }
        catch (Exception error) when (error is DllNotFoundException or EntryPointNotFoundException or BadImageFormatException or IOException or UnauthorizedAccessException)
        {
            return Failed(error.Message);
        }
    }

    public (bool Success, string Message) StartReceiver(string name, uint interfaceIndex, ushort port)
    {
        lock (sync)
        {
            if (!IsLoaded) return (false, "Engine is not loaded.");
            var config = new NativeEngine.ReceiverConfig
            {
                StructSize = (uint)Marshal.SizeOf<NativeEngine.ReceiverConfig>(),
                Name = name,
                InterfaceIndex = interfaceIndex,
                Port = port
            };
            var result = NativeEngine.StartReceiver(engine, ref config);
            if (result == 0) return (true, string.Empty);
            var error = Marshal.PtrToStringUTF8(NativeEngine.LastError(engine));
            return (false, string.IsNullOrWhiteSpace(error) ? $"Receiver failed to start (code {result})." : error);
        }
    }

    public void StopReceiver()
    {
        lock (sync)
        {
            if (IsLoaded) NativeEngine.StopReceiver(engine);
        }
    }

    public NativeEngine.ReceiverState ReceiverState
    {
        get { lock (sync) return IsLoaded ? NativeEngine.GetReceiverState(engine) : NativeEngine.ReceiverState.Stopped; }
    }

    public ushort ReceiverPort
    {
        get { lock (sync) return IsLoaded ? NativeEngine.ReceiverPort(engine) : (ushort)0; }
    }

    public uint ConnectionAttempts
    {
        get { lock (sync) return IsLoaded ? NativeEngine.ConnectionAttempts(engine) : 0; }
    }

    public string LastError
    {
        get { lock (sync) return IsLoaded ? Marshal.PtrToStringUTF8(NativeEngine.LastError(engine)) ?? string.Empty : string.Empty; }
    }

    private void OnLog(int level, IntPtr message, IntPtr userData)
    {
        var text = Marshal.PtrToStringUTF8(message) ?? string.Empty;
        var label = level switch { 2 => "ERROR", 1 => "WARN", _ => "INFO" };
        lock (logs)
        {
            logs.Add($"{DateTime.Now:HH:mm:ss} {label} {text}");
            if (logs.Count > MaxLogLines) logs.RemoveRange(0, logs.Count - MaxLogLines);
        }
    }

    private static EngineStatusModel Failed(string message) => new() { IsLoaded = false, StatusMessage = message };

    public void Dispose()
    {
        lock (sync)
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
}
