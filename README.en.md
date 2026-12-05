# FLAC Studio

[繁體中文](README.md) · [Release notes](docs/RELEASE-NOTES-1.1.0.md#english)

FLAC Studio v1.1.0 is a Windows 11 x64 desktop application for lossless audio conversion, FLAC and TAK tag editing, and local audio playback. The Qt interface is available in Traditional Chinese, Japanese, and English. The bundled command-line tool shares the conversion and metadata core.

## TAK support

The Windows x64 packages include the original TAK 2.3.3 decoder under its non-commercial license. The GUI and CLI verify individual TAK streams, report the stored source MD5 status, and compare PCM sample by sample with TAK, FLAC, WAV, RF64 and BW64. Use TAK as input for conversion to FLAC or the WAV family and for FLAC compression comparisons. The GUI streams and seeks TAK audio. Audio tags supports APEv2 text, multiple values and JPEG/PNG covers, and saves edits to verified copies.

- A missing source MD5 is reported explicitly. PCM comparison remains available. Decoding depends on the formats supported by the vendor SDK. This release provides TAK decoding.
- Malformed or unsupported APEv2 layouts are read-only. Some TAK files with both APEv2 and ID3v1 cannot expose or edit tags.
- Use the default Program Files location or a clean custom location whose parent directories are administered. [Known limits and validation scope](docs/RELEASE-NOTES-1.1.0.md#english)

## Getting started

1. Extract `FLAC-Studio-1.1.0-x64-Portable.zip` and launch `FLACStudio.exe`, or run `FLAC-Studio-1.1.0-x64.msi`. Both include `flac-studio-cli.exe` and require the Microsoft Visual C++ v14 x64 Redistributable. The MSI uses an English wizard and defaults to `%ProgramFiles%\FLAC Studio`. It makes the installation folder and the Qt plugin folders that load DLLs (`imageformats`, `platforms`, `styles`) writable only by SYSTEM and Administrators, and the folder owner cannot change these permissions. Executables, DLLs and `qt.conf` get the same permissions individually. It does not remove or fix other files already in the folder. This protects the folder itself, not its parents. For a custom location, choose a path whose parent folders are writable only by administrators, and do not install into an existing folder created by a standard user. The MSI can upgrade v1.0.0 in its existing secured location. For versions before v1.0.0, the MSI allows upgrading only when it is installed under `%ProgramFiles%`. An earlier version installed elsewhere, such as a custom directory, set no folder permissions, so the installer refuses to upgrade it: uninstall it, make sure its folder is removed or contains nothing you did not install, then install this version. [Microsoft download](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist)
2. Add files or folders to **Batch conversion**. Choose an output folder, format, and collision policy. Each conversion is decoded and compared sample by sample before the result is committed.
3. Save reusable JSON encoder profiles under **Encoder settings**. Use **Audio verification** to inspect or compare audio, and **Benchmark** to compare compression settings on the same PCM.
4. Open one or more files under **Audio tags** to edit text metadata. Single-file editing can also add, replace, remove, and export embedded JPEG or PNG covers. Changes are saved to verified copies in the original format.
5. Open or drop a FLAC, TAK, WAV, RF64, or BW64 file under **Audio playback**. The player streams PCM and provides seek, volume, mute, endpoint selection, basic tags, and cover preview. Qt Multimedia outputs through Windows WASAPI shared mode. Device-dependent mixing, conversion, and resampling can occur.

## Audio formats

The converter supports native FLAC and integer PCM in RIFF/WAVE, RF64, BW64, and AIFF. It can also read integer PCM AIFF-C with `NONE` or `sowt` compression identifiers. WAV Auto chooses RF64 when the complete RIFF output would exceed the RIFF size field. BW64 support covers the PCM container and supported WAV tags. Broadcast chunks such as `bext` and ADM chunks such as `axml` and `chna` are skipped with a warning.

The largest end-to-end WAV file tested was **8 GiB**. The application's capacity is governed by the container, file system, offsets, and frame counts. The verification record lists the tested boundaries.

## Command line

```powershell
.\flac-studio-cli.exe --help
.\flac-studio-cli.exe convert input.wav output.flac --level 8
.\flac-studio-cli.exe convert input.flac output.wav --format auto
.\flac-studio-cli.exe convert input.flac output.bw64
.\flac-studio-cli.exe verify input.wav output.flac --json
.\flac-studio-cli.exe tag-edit input.flac edited.flac --set-tag "TITLE=Example"
.\flac-studio-cli.exe cover-add input.flac with-cover.flac cover.jpg
```

See the [Traditional Chinese guide](README.md) for additional CLI examples, metadata limits, build and packaging instructions. The project uses the [MIT license](LICENSE). Bundled components and their corresponding source archives are listed in [Third-party notices](THIRD_PARTY_NOTICES.md). [Verification record](VERIFICATION.md)

## Building with the external TAK SDK

Extract the complete official TAK 2.3.3 archive outside this tree. Pass `-TakSdk <external-sdk-path>` to `scripts/build.ps1`, or set `-DSTUDIO_TAK=ON -DSTUDIO_TAK_SDK=<external-sdk-path>` in CMake. For local runs, place the official `Deco_Lib/x64/tak_deco_lib.dll` next to the GUI and CLI executables. Packaging checks the exact decoder used by the TAK-enabled build and includes the original filename and license. To disable TAK, omit `-TakSdk` or set `-DSTUDIO_TAK=OFF`. [TAK project](https://www.thbeck.de/Tak/Tak.html) [Third-party notices](THIRD_PARTY_NOTICES.md)
