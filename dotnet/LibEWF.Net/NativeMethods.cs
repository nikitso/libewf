using System;
using System.Runtime.InteropServices;

namespace LibEwf
{
  /// <summary>
  /// Functions of libewf, see include/libewf.h.in.
  /// Set the variable passed as "error" to <see cref="IntPtr.Zero"/> before the call: libewf appends to an existing error.
  /// The functions with "_wide" exist only on Windows, their pairs without it take UTF-8 strings on other systems.
  /// </summary>
  internal static class NativeMethods
  {
    // Without the extension: the runtime adds .dll, .so or .dylib
    private const string LibraryName = "libewf";

    [DllImport(LibraryName, EntryPoint = "libewf_get_version", CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr GetVersion();

    [DllImport(LibraryName, EntryPoint = "libewf_check_file_signature_wide", CallingConvention = CallingConvention.Cdecl)]
    public static extern int CheckFileSignatureWide([MarshalAs(UnmanagedType.LPWStr)] string filename, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_check_file_signature", CallingConvention = CallingConvention.Cdecl)]
    public static extern int CheckFileSignature([MarshalAs(UnmanagedType.LPStr)] string filename, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_error_backtrace_sprint", CallingConvention = CallingConvention.Cdecl)]
    public static extern int SprintErrorBacktrace(IntPtr error, [Out] byte[] text, UIntPtr size);

    [DllImport(LibraryName, EntryPoint = "libewf_error_free", CallingConvention = CallingConvention.Cdecl)]
    public static extern void FreeError(ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_initialize", CallingConvention = CallingConvention.Cdecl)]
    public static extern int InitializeHandle(ref IntPtr handle, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_free", CallingConvention = CallingConvention.Cdecl)]
    public static extern int FreeHandle(ref IntPtr handle, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_open_wide", CallingConvention = CallingConvention.Cdecl)]
    public static extern int OpenHandleWide(
      SafeEwfHandle handle,
      [In, MarshalAs(UnmanagedType.LPArray, ArraySubType = UnmanagedType.LPWStr)] string[] filenames,
      int numberOfFilenames,
      int accessFlags,
      ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_open", CallingConvention = CallingConvention.Cdecl)]
    public static extern int OpenHandle(
      SafeEwfHandle handle,
      [In, MarshalAs(UnmanagedType.LPArray, ArraySubType = UnmanagedType.LPStr)] string[] filenames,
      int numberOfFilenames,
      int accessFlags,
      ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_close", CallingConvention = CallingConvention.Cdecl)]
    public static extern int CloseHandle(SafeEwfHandle handle, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_read_buffer_at_offset", CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr ReadBufferAtOffset(SafeEwfHandle handle, [Out] byte[] buffer, UIntPtr bufferSize, long offset, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_write_buffer", CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr WriteBuffer(SafeEwfHandle handle, byte[] buffer, UIntPtr bufferSize, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_get_media_size", CallingConvention = CallingConvention.Cdecl)]
    public static extern int GetMediaSize(SafeEwfHandle handle, out ulong mediaSize, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_set_media_size", CallingConvention = CallingConvention.Cdecl)]
    public static extern int SetMediaSize(SafeEwfHandle handle, ulong mediaSize, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_set_maximum_segment_size", CallingConvention = CallingConvention.Cdecl)]
    public static extern int SetMaximumSegmentSize(SafeEwfHandle handle, ulong maximumSegmentSize, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_set_compression_values", CallingConvention = CallingConvention.Cdecl)]
    public static extern int SetCompressionValues(SafeEwfHandle handle, sbyte compressionLevel, byte compressionFlags, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_set_format", CallingConvention = CallingConvention.Cdecl)]
    public static extern int SetFormat(SafeEwfHandle handle, byte format, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_set_media_type", CallingConvention = CallingConvention.Cdecl)]
    public static extern int SetMediaType(SafeEwfHandle handle, byte mediaType, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_set_media_flags", CallingConvention = CallingConvention.Cdecl)]
    public static extern int SetMediaFlags(SafeEwfHandle handle, byte mediaFlags, ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_set_utf8_header_value", CallingConvention = CallingConvention.Cdecl)]
    public static extern int SetHeaderValue(
      SafeEwfHandle handle,
      byte[] identifier,
      UIntPtr identifierLength,
      byte[] value,
      UIntPtr valueLength,
      ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_get_utf8_header_value_size", CallingConvention = CallingConvention.Cdecl)]
    public static extern int GetHeaderValueSize(
      SafeEwfHandle handle,
      byte[] identifier,
      UIntPtr identifierLength,
      out UIntPtr valueSize,
      ref IntPtr error);

    [DllImport(LibraryName, EntryPoint = "libewf_handle_get_utf8_header_value", CallingConvention = CallingConvention.Cdecl)]
    public static extern int GetHeaderValue(
      SafeEwfHandle handle,
      byte[] identifier,
      UIntPtr identifierLength,
      [Out] byte[] value,
      UIntPtr valueSize,
      ref IntPtr error);
  }
}
