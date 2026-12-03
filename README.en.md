# FLAC Studio

[繁體中文](README.md) · [Release notes](docs/RELEASE-NOTES-1.0.0.md#english)

FLAC Studio v1.0.0 is a Windows 11 x64 desktop application for lossless audio conversion, FLAC tag editing, and local audio playback. The Qt interface is available in Traditional Chinese, Japanese, and English. The bundled command-line tool shares the conversion and metadata core.

## Getting started

1. Extract `FLAC-Studio-1.0.0-x64-Portable.zip` and launch `FLACStudio.exe`, or run `FLAC-Studio-1.0.0-x64.msi`. Both include `flac-studio-cli.exe` and require the Microsoft Visual C++ v14 x64 Redistributable. The MSI uses an English wizard and defaults to `%ProgramFiles%\FLAC Studio`. It makes the installation folder and the Qt plugin folders that load DLLs (`imageformats`, `platforms`, `styles`) writable only by SYSTEM and Administrators, and the folder owner cannot change these permissions. Executables, DLLs and `qt.conf` get the same permissions individually. It does not remove or fix other files already in the folder. This protects the folder itself, not its parents. For a custom location, choose a path whose parent folders are writable only by administrators, and do not install into an existing folder created by a standard user. The MSI upgrades v0.1.2 or earlier only when it is installed under `%ProgramFiles%`. An earlier version installed elsewhere, such as `E:\Program Files\FLAC Studio`, set no folder permissions, so the installer refuses to upgrade it: uninstall it, make sure its folder is removed or contains nothing you did not install, then install this version. [Microsoft download](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist)
2. Add files or folders to **Batch conversion**. Choose an output folder, format, and collision policy. Each conversion is decoded and compared sample by sample before the result is committed.
3. Save reusable JSON encoder profiles under **Encoder settings**. Use **Audio verification** to inspect or compare audio, and **Benchmark** to compare compression settings on the same PCM.
4. Open one or more files under **FLAC tags** to edit text metadata. Single-file editing can also add, replace, remove, and export embedded JPEG or PNG covers. Changes are saved to verified FLAC copies.
5. Open or drop a FLAC, WAV, RF64, or BW64 file under **Audio playback**. The player streams PCM and provides seek, volume, mute, endpoint selection, basic tags, and cover preview. Qt Multimedia outputs through Windows WASAPI shared mode. Device-dependent mixing, conversion, and resampling can occur.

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
