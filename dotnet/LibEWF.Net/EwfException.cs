using System.IO;

namespace LibEwf
{
  /// <summary>
  /// An error of libewf. The message contains the text that libewf returned.
  /// </summary>
  public sealed class EwfException : IOException
  {
    public EwfException(string message)
      : base(message)
    {
    }
  }
}
