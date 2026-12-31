using System;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;

namespace LibEwf
{
  /// <summary>
  /// An EWF image (E01 and others). To write an image, call <see cref="OpenForWrite"/>, then set the parameters, then
  /// write the data: libewf does not let the parameters change after the first write.
  /// </summary>
  public sealed class EwfHandle : IDisposable
  {
    // LIBEWF_ACCESS_FLAGS in libewf/definitions.h
    private const int ReadAccessFlag = 0x01;
    private const int WriteAccessFlag = 0x02;

    private const int ErrorTextCapacity = 4096;

    private static readonly bool IsWindows = RuntimeInformation.IsOSPlatform(OSPlatform.Windows);

    private readonly SafeEwfHandle _handle;

    public EwfHandle()
    {
      IntPtr nativeHandle = IntPtr.Zero;
      IntPtr error = IntPtr.Zero;
      int result = NativeMethods.InitializeHandle(ref nativeHandle, ref error);
      EnsureSuccess(result == 1, error, "Unable to create an EWF handle");

      _handle = new SafeEwfHandle(nativeHandle);
    }

    /// <summary>
    /// Version of the native library, for example "20260924"
    /// </summary>
    public static string GetLibraryVersion()
    {
      return Marshal.PtrToStringAnsi(NativeMethods.GetVersion());
    }

    public static bool CheckFileSignature(string filePath)
    {
      string nativePath = ToNativePath(filePath);

      IntPtr error = IntPtr.Zero;
      int result = IsWindows
        ? NativeMethods.CheckFileSignatureWide(nativePath, ref error)
        : NativeMethods.CheckFileSignature(nativePath, ref error);
      EnsureSuccess(result != -1, error, "Unable to check the EWF file signature");

      return result != 0;
    }

    /// <param name="filePaths">All segments of the image (.E01, .E02, ...)</param>
    public void OpenForRead(string[] filePaths)
    {
      Open(filePaths, ReadAccessFlag);
    }

    /// <param name="filePathWithoutExtension">libewf adds the extension of each segment (.E01, .E02, ...) itself</param>
    public void OpenForWrite(string filePathWithoutExtension)
    {
      Open(new[] { filePathWithoutExtension }, WriteAccessFlag);
    }

    /// <summary>
    /// Writes the end of the image and closes its files. Unlike <see cref="Dispose"/>, throws if it fails.
    /// </summary>
    public void Close()
    {
      IntPtr error = IntPtr.Zero;
      int result = NativeMethods.CloseHandle(_handle, ref error);
      EnsureSuccess(result == 0, error, "Unable to close the EWF image");
    }

    public void Dispose()
    {
      _handle.Dispose();
    }

    /// <summary>
    /// Reads the data of the image, not of its files
    /// </summary>
    /// <returns>Number of bytes read, less than <paramref name="size"/> at the end of the image</returns>
    public int ReadBuffer(long offset, byte[] buffer, int size)
    {
      CheckBufferSize(buffer, size);
      if (size == 0)
      {
        return 0;
      }

      IntPtr error = IntPtr.Zero;
      int readBytes = NativeMethods.ReadBufferAtOffset(_handle, buffer, new UIntPtr((uint)size), offset, ref error).ToInt32();
      EnsureSuccess(readBytes >= 0, error, "Unable to read the EWF image");

      return readBytes;
    }

    /// <returns>Number of bytes written</returns>
    public int WriteBuffer(byte[] buffer, int size)
    {
      CheckBufferSize(buffer, size);
      if (size == 0)
      {
        return 0;
      }

      IntPtr error = IntPtr.Zero;
      int writtenBytes = NativeMethods.WriteBuffer(_handle, buffer, new UIntPtr((uint)size), ref error).ToInt32();
      EnsureSuccess(writtenBytes >= 0, error, "Unable to write to the EWF image");

      return writtenBytes;
    }

    public ulong GetMediaSize()
    {
      IntPtr error = IntPtr.Zero;
      ulong mediaSize;
      int result = NativeMethods.GetMediaSize(_handle, out mediaSize, ref error);
      EnsureSuccess(result == 1, error, "Unable to get the media size of the EWF image");

      return mediaSize;
    }

    public void SetMediaSize(ulong mediaSize)
    {
      IntPtr error = IntPtr.Zero;
      int result = NativeMethods.SetMediaSize(_handle, mediaSize, ref error);
      EnsureSuccess(result == 1, error, "Unable to set the media size of the EWF image");
    }

    /// <param name="maximumSegmentSize">Size in bytes, 0 for the default of libewf</param>
    public void SetMaximumSegmentSize(ulong maximumSegmentSize)
    {
      IntPtr error = IntPtr.Zero;
      int result = NativeMethods.SetMaximumSegmentSize(_handle, maximumSegmentSize, ref error);
      EnsureSuccess(result == 1, error, "Unable to set the maximum segment size of the EWF image");
    }

    public void SetCompression(EwfCompressionLevel compressionLevel, EwfCompressionFlags compressionFlags)
    {
      IntPtr error = IntPtr.Zero;
      int result = NativeMethods.SetCompressionValues(_handle, (sbyte)compressionLevel, (byte)compressionFlags, ref error);
      EnsureSuccess(result == 1, error, "Unable to set the compression of the EWF image");
    }

    public void SetFormat(EwfFormat format)
    {
      IntPtr error = IntPtr.Zero;
      int result = NativeMethods.SetFormat(_handle, (byte)format, ref error);
      EnsureSuccess(result == 1, error, "Unable to set the format of the EWF image");
    }

    public void SetMediaType(EwfMediaType mediaType)
    {
      IntPtr error = IntPtr.Zero;
      int result = NativeMethods.SetMediaType(_handle, (byte)mediaType, ref error);
      EnsureSuccess(result == 1, error, "Unable to set the media type of the EWF image");
    }

    public void SetMediaFlags(EwfMediaFlags mediaFlags)
    {
      IntPtr error = IntPtr.Zero;
      int result = NativeMethods.SetMediaFlags(_handle, (byte)mediaFlags, ref error);
      EnsureSuccess(result == 1, error, "Unable to set the media flags of the EWF image");
    }

    /// <param name="identifier">Name of the header value defined by libewf, for example "case_number", ASCII only</param>
    /// <returns>null if the image does not have the value</returns>
    public string GetHeaderValue(string identifier)
    {
      byte[] identifierBytes = Encoding.ASCII.GetBytes(identifier);
      UIntPtr identifierLength = new UIntPtr((uint)identifierBytes.Length);

      IntPtr error = IntPtr.Zero;
      UIntPtr valueSize;
      int result = NativeMethods.GetHeaderValueSize(_handle, identifierBytes, identifierLength, out valueSize, ref error);
      EnsureSuccess(result != -1, error, $"Unable to get the size of the header value '{identifier}' of the EWF image");
      if (result == 0 || valueSize == UIntPtr.Zero)
      {
        return null;
      }

      byte[] value = new byte[checked((int)valueSize.ToUInt32())];
      error = IntPtr.Zero;
      result = NativeMethods.GetHeaderValue(_handle, identifierBytes, identifierLength, value, valueSize, ref error);
      EnsureSuccess(result != -1, error, $"Unable to get the header value '{identifier}' of the EWF image");

      return result == 0 ? null : GetTextBeforeZero(value);
    }

    /// <param name="identifier">Name of the header value defined by libewf, for example "case_number", ASCII only</param>
    /// <param name="value">Text to store in the image</param>
    public void SetHeaderValue(string identifier, string value)
    {
      byte[] identifierBytes = Encoding.ASCII.GetBytes(identifier);
      byte[] valueBytes = Encoding.UTF8.GetBytes(value);

      IntPtr error = IntPtr.Zero;
      int result = NativeMethods.SetHeaderValue(
        _handle, identifierBytes, new UIntPtr((uint)identifierBytes.Length), valueBytes, new UIntPtr((uint)valueBytes.Length), ref error);
      EnsureSuccess(result == 1, error, $"Unable to set the header value '{identifier}' of the EWF image");
    }

    private void Open(string[] filePaths, int accessFlags)
    {
      string[] nativePaths = filePaths.Select(ToNativePath).ToArray();

      IntPtr error = IntPtr.Zero;
      int result = IsWindows
        ? NativeMethods.OpenHandleWide(_handle, nativePaths, nativePaths.Length, accessFlags, ref error)
        : NativeMethods.OpenHandle(_handle, nativePaths, nativePaths.Length, accessFlags, ref error);
      EnsureSuccess(result == 1, error, "Unable to open the EWF image");
    }

    // libewf does not accept "/" on Windows
    private static string ToNativePath(string filePath)
    {
      return IsWindows ? filePath.Replace('/', '\\') : filePath;
    }

    // The native code trusts the size, so a wrong one would access memory outside the array
    private static void CheckBufferSize(byte[] buffer, int size)
    {
      if (size < 0 || size > buffer.Length)
      {
        throw new ArgumentOutOfRangeException(nameof(size));
      }
    }

    private static void EnsureSuccess(bool isSuccessful, IntPtr error, string message)
    {
      string errorText = isSuccessful ? string.Empty : GetErrorText(error);

      // libewf can also return an error object from a successful call, when it skips a part of the image that it cannot parse
      if (error != IntPtr.Zero)
      {
        NativeMethods.FreeError(ref error);
      }

      if (!isSuccessful)
      {
        throw new EwfException($"{message}. {errorText}");
      }
    }

    private static string GetErrorText(IntPtr error)
    {
      if (error == IntPtr.Zero)
      {
        return string.Empty;
      }

      byte[] errorText = new byte[ErrorTextCapacity];
      int length = NativeMethods.SprintErrorBacktrace(error, errorText, new UIntPtr(ErrorTextCapacity));
      return length > 0 ? GetTextBeforeZero(errorText) : string.Empty;
    }

    private static string GetTextBeforeZero(byte[] text)
    {
      int length = Array.IndexOf(text, (byte)0);
      return Encoding.UTF8.GetString(text, 0, length < 0 ? text.Length : length);
    }
  }
}
