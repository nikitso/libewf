using System;
using System.IO;
using System.Linq;
using LibEwf;
using NUnit.Framework;

namespace LibEwf.Tests
{
  [TestFixture]
  internal sealed class EwfHandleTests
  {
    private const int DataSize = 4 * 1024 * 1024;

    private string _folder;

    [SetUp]
    public void SetUp()
    {
      _folder = Path.Combine(Path.GetTempPath(), $"libewf Prüfung {Guid.NewGuid():N}");
      Directory.CreateDirectory(_folder);
    }

    [TearDown]
    public void TearDown()
    {
      Directory.Delete(_folder, true);
    }

    [Test]
    public void GetLibraryVersion_ReturnsReleaseDate()
    {
      Assert.That(EwfHandle.GetLibraryVersion(), Does.Match("^20[0-9]{6}$"));
    }

    [TestCase(EwfCompressionLevel.None)]
    [TestCase(EwfCompressionLevel.Best)]
    public void WriteBuffer_ThenRead_ReturnsSameData(EwfCompressionLevel compressionLevel)
    {
      byte[] data = CreateData();
      WriteImage(data, 0, compressionLevel);

      Assert.That(ReadImage(), Is.EqualTo(data));
    }

    [Test]
    public void WriteBuffer_WithMaximumSegmentSize_WritesSeveralSegments()
    {
      byte[] data = CreateData();
      WriteImage(data, 2 * 1024 * 1024, EwfCompressionLevel.None);

      Assert.That(GetSegments(), Has.Length.EqualTo(3));
      Assert.That(ReadImage(), Is.EqualTo(data));
    }

    [Test]
    public void SetHeaderValue_NotAsciiText_IsStoredInImage()
    {
      const string description = "Prüfung Проверка 検査";
      using (EwfHandle handle = new EwfHandle())
      {
        handle.OpenForWrite(Path.Combine(_folder, "image"));
        SetParameters(handle, DataSize, 0, EwfCompressionLevel.Best);
        handle.SetHeaderValue("description", description);
        handle.WriteBuffer(CreateData(), DataSize);
        handle.Close();
      }

      using (EwfHandle handle = new EwfHandle())
      {
        handle.OpenForRead(GetSegments());

        Assert.That(handle.GetHeaderValue("description"), Is.EqualTo(description));
        Assert.That(handle.GetHeaderValue("case_number"), Is.Null.Or.Empty);
      }
    }

    [Test]
    public void SetHeaderValue_AfterFirstWrite_ThrowsWithNativeErrorText()
    {
      using (EwfHandle handle = new EwfHandle())
      {
        handle.OpenForWrite(Path.Combine(_folder, "image"));
        SetParameters(handle, DataSize, 0, EwfCompressionLevel.Best);
        handle.WriteBuffer(CreateData(), DataSize);

        EwfException exception = Assert.Throws<EwfException>(() => handle.SetHeaderValue("description", "text"));
        Assert.That(exception.Message, Does.Contain("libewf_handle_set_utf8_header_value"));
      }
    }

    [Test]
    public void ReadBuffer_AtEndOfImage_ReturnsRemainingBytes()
    {
      byte[] data = CreateData();
      WriteImage(data, 0, EwfCompressionLevel.Best);

      using (EwfHandle handle = new EwfHandle())
      {
        handle.OpenForRead(GetSegments());
        byte[] buffer = new byte[1000];

        Assert.That(handle.GetMediaSize(), Is.EqualTo((ulong)DataSize));
        Assert.That(handle.ReadBuffer(DataSize - 100, buffer, buffer.Length), Is.EqualTo(100));
        Assert.That(buffer.Take(100), Is.EqualTo(data.Skip(DataSize - 100)));
      }
    }

    [TestCase(-1)]
    [TestCase(11)]
    public void WriteBuffer_SizeOutsideBuffer_Throws(int size)
    {
      using (EwfHandle handle = new EwfHandle())
      {
        Assert.Throws<ArgumentOutOfRangeException>(() => handle.WriteBuffer(new byte[10], size));
        Assert.Throws<ArgumentOutOfRangeException>(() => handle.ReadBuffer(0, new byte[10], size));
      }
    }

    [Test]
    public void OpenForRead_FileDoesNotExist_Throws()
    {
      using (EwfHandle handle = new EwfHandle())
      {
        Assert.Throws<EwfException>(() => handle.OpenForRead(new[] { Path.Combine(_folder, "missing.E01") }));
      }
    }

    [Test]
    public void OpenForRead_PathWithForwardSlashes_OpensImage()
    {
      WriteImage(CreateData(), 0, EwfCompressionLevel.Best);

      using (EwfHandle handle = new EwfHandle())
      {
        handle.OpenForRead(GetSegments().Select(path => path.Replace('\\', '/')).ToArray());

        Assert.That(handle.GetMediaSize(), Is.EqualTo((ulong)DataSize));
      }
    }

    [Test]
    public void CheckFileSignature_ReturnsTrueOnlyForImage()
    {
      WriteImage(CreateData(), 0, EwfCompressionLevel.Best);
      string otherFile = Path.Combine(_folder, "other.bin");
      File.WriteAllBytes(otherFile, new byte[4096]);

      Assert.That(EwfHandle.CheckFileSignature(GetSegments()[0]), Is.True);
      Assert.That(EwfHandle.CheckFileSignature(otherFile), Is.False);
    }

    [Test]
    public void Dispose_CalledTwice_DoesNotThrow()
    {
      EwfHandle handle = new EwfHandle();
      handle.Dispose();

      Assert.DoesNotThrow(() => handle.Dispose());
      Assert.Throws<ObjectDisposedException>(() => handle.GetMediaSize());
    }

    private static byte[] CreateData()
    {
      byte[] data = new byte[DataSize];
      new Random(1).NextBytes(data);
      return data;
    }

    private static void SetParameters(EwfHandle handle, int mediaSize, ulong maximumSegmentSize, EwfCompressionLevel compressionLevel)
    {
      handle.SetFormat(EwfFormat.Encase6);
      handle.SetMediaSize((ulong)mediaSize);
      handle.SetMediaType(EwfMediaType.FixedDisk);
      handle.SetMediaFlags(EwfMediaFlags.Image | EwfMediaFlags.Physical);
      handle.SetCompression(compressionLevel, EwfCompressionFlags.None);
      handle.SetMaximumSegmentSize(maximumSegmentSize);
    }

    private void WriteImage(byte[] data, ulong maximumSegmentSize, EwfCompressionLevel compressionLevel)
    {
      using (EwfHandle handle = new EwfHandle())
      {
        handle.OpenForWrite(Path.Combine(_folder, "image"));
        SetParameters(handle, data.Length, maximumSegmentSize, compressionLevel);
        Assert.That(handle.WriteBuffer(data, data.Length), Is.EqualTo(data.Length));
        handle.Close();
      }
    }

    private byte[] ReadImage()
    {
      using (EwfHandle handle = new EwfHandle())
      {
        handle.OpenForRead(GetSegments());
        byte[] data = new byte[handle.GetMediaSize()];
        Assert.That(handle.ReadBuffer(0, data, data.Length), Is.EqualTo(data.Length));
        return data;
      }
    }

    private string[] GetSegments()
    {
      return Directory.GetFiles(_folder, "image.E*").OrderBy(path => path, StringComparer.Ordinal).ToArray();
    }
  }
}
