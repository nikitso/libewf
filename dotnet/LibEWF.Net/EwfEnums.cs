using System;

namespace LibEwf
{
  // The values are the same as in include/libewf/definitions.h.in

  public enum EwfFormat : byte
  {
    Unknown = 0x00,
    Encase1 = 0x01,
    Encase2 = 0x02,
    Encase3 = 0x03,
    Encase4 = 0x04,
    Encase5 = 0x05,
    Encase6 = 0x06,
    Encase7 = 0x07,
    Smart = 0x0e,
    FtkImager = 0x0f,
    LogicalEncase5 = 0x10,
    LogicalEncase6 = 0x11,
    LogicalEncase7 = 0x12,
    LogicalTableauTx1 = 0x13,
    Linen5 = 0x25,
    Linen6 = 0x26,
    Linen7 = 0x27,
    V2Encase7 = 0x37,
    V2LogicalEncase7 = 0x47,
    Ewf = 0x70,
    Ewfx = 0x71
  }

  public enum EwfMediaType : byte
  {
    RemovableDisk = 0x00,
    FixedDisk = 0x01,
    OpticalDisk = 0x03,
    SingleFiles = 0x0e,
    Memory = 0x10
  }

  [Flags]
  public enum EwfMediaFlags : byte
  {
    None = 0x00,
    Image = 0x01,
    Physical = 0x02,
    FastblocWriteBlocker = 0x04,
    TableauWriteBlocker = 0x08
  }

  public enum EwfCompressionLevel : sbyte
  {
    Default = -1,
    None = 0,
    Fast = 1,
    Best = 2
  }

  [Flags]
  public enum EwfCompressionFlags : byte
  {
    None = 0x00,
    UseEmptyBlockCompression = 0x01,
    UsePatternFillCompression = 0x10
  }
}
