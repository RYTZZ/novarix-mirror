using System;
using System.Runtime.InteropServices;

namespace NOVARIX.Mirror;

internal static class NativeEngine
{
    public const uint ExpectedAbi = 1;
    private const string Library = "novarix_engine";

    [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
    public delegate void LogCallback(int level, IntPtr message, IntPtr userData);

    [DllImport(Library, EntryPoint = "nm_abi_version", CallingConvention = CallingConvention.Cdecl)]
    public static extern uint AbiVersion();

    [DllImport(Library, EntryPoint = "nm_engine_version", CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr EngineVersion();

    [DllImport(Library, EntryPoint = "nm_engine_create", CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Unicode)]
    public static extern int Create(string logPath, out IntPtr engine);

    [DllImport(Library, EntryPoint = "nm_engine_destroy", CallingConvention = CallingConvention.Cdecl)]
    public static extern void Destroy(IntPtr engine);

    [DllImport(Library, EntryPoint = "nm_engine_set_log_callback", CallingConvention = CallingConvention.Cdecl)]
    public static extern void SetLogCallback(IntPtr engine, LogCallback? callback, IntPtr userData);

    [DllImport(Library, EntryPoint = "nm_engine_last_error", CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr LastError(IntPtr engine);
}
