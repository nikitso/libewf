# LibEWF.Net

NuGet packages with [libewf](https://github.com/libyal/libewf), a library that reads and writes Expert Witness Compression Format (EWF) images: `.E01`, `.Ex01`, `.L01`, `.Lx01`, `.s01`.

| Package | Contents |
| --- | --- |
| `LibEWF.Native` | `libewf.dll` for Windows x64 and x86, header files and import libraries for C++ projects |
| `LibEWF.Net` | P/Invoke wrapper, `netstandard2.0`: works with .NET Framework 4.7.2 and .NET 8 |

## Usage

```xml
<PackageReference Include="LibEWF.Native" Version="2.0.0" />
<PackageReference Include="LibEWF.Net" Version="2.0.0" />
```

The packages don't depend on each other: the wrapper loads any `libewf` that is next to the application. Use the same version of both.

```csharp
using LibEwf;

using (EwfHandle handle = new EwfHandle())
{
  handle.OpenForWrite(@"D:\images\disk"); // libewf adds .E01, .E02, ...
  handle.SetFormat(EwfFormat.Encase6);
  handle.SetMediaSize(mediaSize);
  handle.SetCompression(EwfCompressionLevel.Best, EwfCompressionFlags.None);
  handle.SetHeaderValue("case_number", "42");
  handle.WriteBuffer(buffer, size);
  handle.Close(); // writes the end of the image and throws if it fails
}
```

- `OpenForRead` needs the paths of all segments. The files and folders inside logical images are not available in the wrapper yet.
- Errors are thrown as `EwfException`, which is an `IOException`.

### LibEWF.Native

- **.NET projects:** the build copies `libewf.dll` into the output folder, the x86 one when `Platform` or `PlatformTarget` is `x86`, the x64 one otherwise.
- **C++ projects:** the package adds the header files and `libewf.lib`, and copies the DLL. Include `<windows.h>` before `<libewf.h>`, otherwise the functions for wide-character paths (`_wide`) are not declared. The package has only the release build, also for debug configurations: do not free memory of libewf with another runtime.
- zlib and bzip2 are linked into `libewf.dll`. It needs the Visual C++ runtime.

## Other systems

The wrapper has the code for Linux and macOS (UTF-8 paths), but it has not been tested there and the package has no libraries for them.

## Differences from upstream

The fork is based on the release 20260924. Changes:

- **IO callbacks:** `libewf_set_io_backend` makes libewf access files through functions of the application (`libbfio/libbfio_io_backend.c`). Without this call libewf uses the operating system, as upstream does. The callbacks are shared by the whole process.
- **Logical images with missing categories** can be opened, only the `entry` category is required (`libewf_single_files_read_data_stream`). Cellebrite makes such images. Entries may also refer to a source that is not in the image.
- **Ex01 images with bzip2 compression** can be read (`libewf_decompress_bzip2_blocks`). EnCase stores the bzip2 blocks without the stream header and the end of stream marker, which the bzip2 library needs.
- **`LIBEWF_FORMAT_LOGICAL_TABLEAU_TX1`:** `libewf_handle_get_format` returns it for `.L01` images of Tableau TX1.
- **Repository:** the libraries that upstream downloads with `synclibs.ps1` (`libbfio`, `libcfile`, ...) and the generated header files are in the repository, and there are Visual Studio projects (`*.vcxproj`).

## Build

`build.ps1` builds `libewf.dll` for both platforms, runs the tests and creates the packages in `dotnet\bin\nuget`:

```powershell
.\dotnet\build.ps1 -Version 2.0.0
```

## Updating libewf

1. Merge the tag of the upstream release.
2. Replace the folders of the bundled libraries with those of the release archive `libewf-experimental-<version>.tar.gz`, without `Makefile.in`. Keep `libbfio_io_backend.*`, and in `libbfio_file_io_handle.*` replace `libcfile_file_` with `libbfio_io_backend_file_` and `libbfio_libcfile.h` with `libbfio_io_backend.h` again.
3. Generate `common/types.h`, `include/libewf.h`, `include/libewf/*.h`, `libewf/libewf_definitions.h` and `libewf/libewf.rc` from their `.in` files: `@VERSION@` is the version, `@PACKAGE@` is `libewf`, everything else is `0`.
4. Add new source files to the `*.vcxproj` files: the lists are in the `*.vcproj` files of upstream.
5. Run `build.ps1`, then open real images of different tools (EnCase, FTK, Tableau, Cellebrite) with the old and the new library and compare the results.
