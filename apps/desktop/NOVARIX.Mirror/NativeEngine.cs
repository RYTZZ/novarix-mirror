using System;
using System.Runtime.InteropServices;

namespace NOVARIX.Mirror;

public static class NativeEngine
{
    public const uint ExpectedAbi = 2;
    private const string Library = "novarix_engine";

    public enum ReceiverState
    {
        Stopped = 0,
        Starting = 1,
        Advertising = 2,
        Failed = 3
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    public struct ReceiverConfig
    {
        public uint StructSize;
        [MarshalAs(UnmanagedType.LPWStr)] public string Name;
        public uint InterfaceIndex;
        public ushort Port;
    }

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

    [DllImport(Library, EntryPoint = "nm_engine_start_receiver", CallingConvention = CallingConvention.Cdecl)]
    public static extern int StartReceiver(IntPtr engine, ref ReceiverConfig config);

    [DllImport(Library, EntryPoint = "nm_engine_stop_receiver", CallingConvention = CallingConvention.Cdecl)]
    public static extern int StopReceiver(IntPtr engine);

    [DllImport(Library, EntryPoint = "nm_engine_receiver_state", CallingConvention = CallingConvention.Cdecl)]
    public static extern ReceiverState GetReceiverState(IntPtr engine);

    [DllImport(Library, EntryPoint = "nm_engine_receiver_port", CallingConvention = CallingConvention.Cdecl)]
    public static extern ushort ReceiverPort(IntPtr engine);

    [DllImport(Library, EntryPoint = "nm_engine_connection_attempts", CallingConvention = CallingConvention.Cdecl)]
    public static extern uint ConnectionAttempts(IntPtr engine);
}
