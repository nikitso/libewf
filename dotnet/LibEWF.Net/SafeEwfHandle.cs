using System;
using Microsoft.Win32.SafeHandles;

namespace LibEwf
{
  internal sealed class SafeEwfHandle : SafeHandleZeroOrMinusOneIsInvalid
  {
    public SafeEwfHandle(IntPtr nativeHandle)
      : base(ownsHandle: true)
    {
      SetHandle(nativeHandle);
    }

    protected override bool ReleaseHandle()
    {
      IntPtr error = IntPtr.Zero;
      bool isReleased = NativeMethods.FreeHandle(ref handle, ref error) == 1;
      if (error != IntPtr.Zero)
      {
        NativeMethods.FreeError(ref error);
      }

      return isReleased;
    }
  }
}
