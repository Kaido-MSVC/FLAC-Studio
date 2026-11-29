# FLAC Studio

[English](README.md) | [繁體中文](README.zh-TW.md)

FLAC Studio is a lossless audio converter for Windows 11 x64. Built with C++23, Qt Widgets 6.12.1, and libFLAC 1.5.0, its desktop app and command-line tool share the same conversion and verification core. The interface is available in Traditional Chinese, Japanese, and English.

## Download v0.1.2

- [Windows x64 Portable ZIP](https://github.com/Kaido-MSVC/FLAC-Studio/releases/download/v0.1.2/FLAC-Studio-0.1.2-Windows-x64-Portable.zip)
- [Windows x64 MSI](https://github.com/Kaido-MSVC/FLAC-Studio/releases/download/v0.1.2/FLAC-Studio-0.1.2-Windows-x64.msi)
- [Source ZIP](https://github.com/Kaido-MSVC/FLAC-Studio/releases/download/v0.1.2/FLAC-Studio-0.1.2-Source.zip)
- [SHA-256 checksums](https://github.com/Kaido-MSVC/FLAC-Studio/releases/download/v0.1.2/SHA256SUMS.txt)

The MSI and both executables are unsigned. The release notes and corresponding third-party source archives are on the [v0.1.2 release page](https://github.com/Kaido-MSVC/FLAC-Studio/releases/tag/v0.1.2).

After downloading, run the following in PowerShell and compare the result with the entry for the same filename in `SHA256SUMS.txt`.

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath ./FLAC-Studio-0.1.2-Windows-x64-Portable.zip
```

## Usage

1. Extract the Portable ZIP and run `FLACStudio.exe` from the extracted folder, or run the MSI to install to the default location, `%ProgramFiles%\FLAC Studio`. Both packages require the Microsoft Visual C++ v14 x64 Redistributable, available separately from Microsoft. [Microsoft download documentation](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist)
2. In **Batch conversion**, add audio files or folders. You can also drag them from File Explorer. Set the output location, choose FLAC, WAV, or AIFF, and choose how to handle filename collisions and whether to preserve the folder structure.
3. In **Encoder settings**, choose an official FLAC compression level from 0 through 8, maximum compression, or compatibility mode, or override individual settings. Save settings as a versioned JSON profile for use in both the GUI and the CLI.
4. During conversion, the app decodes the output again and compares the audio properties, individual PCM samples, and PCM hashes. It commits the output file only after verification passes. On a filename collision, it can report an error or automatically add a suffix. You can export the conversion log as JSON.
5. In **Audio verification**, inspect audio properties and metadata, verify one file, or compare two files. Use **Benchmark** to run the selected configurations and apply the best one by output size.

Click a column header to sort the list, drag a column divider to resize it, and use the **Columns** menu to choose what to display. Hover over a filename to see its full source path. The batch page shows the encoder settings for the next or currently running batch and the size ratio calculated from verified files. The ratio is output file size divided by source file size, including the container and metadata. Overall progress includes writing, verifying, and committing each output file. The processing speed counts the PCM duration handled during writing and comparison. The app shows estimated time remaining once enough completed work is available to make an estimate.

The language in **Preferences** follows the Windows display language by default and falls back to English for unsupported languages. Changing it manually updates the interface and Qt file dialogs immediately and preserves the current work and results. The appearance can follow Windows or use a light or dark theme. The **Help** menu provides version details and complete offline license information. Use **Copy version information** to get the build commit.

### Windows MSI installation

The wizard shows the welcome page, MIT license acceptance, installation location, installation options, confirmation, progress, and completion. On the location page, enter or browse to the destination folder. The default is `%ProgramFiles%\FLAC Studio`, and installation is per-machine for all users. When upgrading, the wizard prefers the existing location registered with Windows Installer.

**Create a desktop shortcut** is selected by default on a first installation and can be cleared on the options page. The shortcut appears on the shared desktop for all users. Repairs and subsequent upgrades reuse the previous choice. For silent installation, specify `STUDIO_DESKTOP_SHORTCUT=0` to skip the shortcut. After a successful installation, select **Launch FLAC Studio** to open the GUI through the Windows desktop shell when you click Finish. This option is cleared by default.

The same MSI provides three wizard languages. Opening the MSI directly uses English. Use the embedded Windows Installer language transforms for Traditional Chinese and Japanese. The standard Windows Installer MSI interface has no setting to apply an embedded transform automatically based on the Windows display language.

```powershell
msiexec.exe /i ".\FLAC-Studio-0.1.2-Windows-x64.msi"
msiexec.exe /i ".\FLAC-Studio-0.1.2-Windows-x64.msi" TRANSFORMS=:1028
msiexec.exe /i ".\FLAC-Studio-0.1.2-Windows-x64.msi" TRANSFORMS=:1041
```

To upgrade from an older version such as v0.1.1, open this MSI. It removes the old version in the same installation transaction. If a different package with the same version number is already installed, uninstall that package from **Installed apps** in Windows before opening this MSI. The wizard's acceptance option applies to FLAC Studio's MIT license. Third-party components retain the rights granted by their respective licenses. The installation includes the full license texts. [Windows Installer transforms](https://learn.microsoft.com/windows/win32/msi/transforms)

## CLI

```powershell
.\flac-studio-cli.exe --help
.\flac-studio-cli.exe convert "input.wav" "output.flac" --level 8 --threads 2
.\flac-studio-cli.exe convert "input.flac" "output.wav"
.\flac-studio-cli.exe convert "input.aifc" "output.flac"
.\flac-studio-cli.exe convert "input.wav" "output.aiff"
.\flac-studio-cli.exe convert "input.flac" "recompressed.flac" --profile "settings.json"
.\flac-studio-cli.exe info "input.flac" --json
.\flac-studio-cli.exe verify "input.wav" "output.flac" --json
.\flac-studio-cli.exe batch "audio folder" --output-dir "output folder" --recursive --preserve-folders --suffix
.\flac-studio-cli.exe batch "input.flac" --output-dir "output folder" --format aiff
.\flac-studio-cli.exe profile-save "settings.json" --level 8 --block-size 4096 --exhaustive true
.\flac-studio-cli.exe benchmark "input.wav" --levels 0,5,8 --trials 3 --seconds 30 --json
.\flac-studio-cli.exe benchmark "input.wav" --search --trials 12 --seconds 60 --report "comparison.json"
```

Repeat `--candidate settings.json` to compare custom configurations in the benchmark. Each run uses the same PCM. The size ratio is output bytes divided by source bytes. Results are ranked by output file size, with encoding time as the tiebreaker. Encoding time runs from reading the source through writing the output, and the reported speed excludes the separate decode and verification pass. The trial count and elapsed time are upper limits, with time checked between processing blocks.

`--lang auto|zh-TW|ja-JP|en-US` controls human-readable CLI messages and defaults to `auto`. The language option leaves the JSON format, fields, and exit codes unchanged.

| Exit code | Meaning |
| --- | --- |
| 0 | Operation succeeded |
| 2 | Invalid command or option usage |
| 3 | Conversion, verification, I/O, or batch item failed |
| 4 | Unexpected runtime error |
| 124 | Compression benchmark reached its time limit |
| 130 | Operation canceled |

## Audio and metadata

- Converts between RIFF WAV, AIFF, and FLAC, and recompresses FLAC. It reads AIFF-C with `NONE` (big-endian) or `sowt` (little-endian) encoding and writes standard AIFF. It recognizes `.aif`, `.aiff`, and `.aifc` and chooses how to parse the file based on its header.
- WAV and FLAC support 1–8 channels. WAV supports standard integer PCM and WAVE_FORMAT_EXTENSIBLE. AIFF supports 4–32-bit integer PCM with mono, stereo, or left/right/center three-channel audio. The AIFF specification lists several four-channel layouts, and its six-channel order differs from the common FLAC 5.1 order. AIFF files with an ambiguous channel mapping or a `CHAN` layout return an error. The valid bit depth is independent of the container bit depth, so 20-bit PCM in a 24-bit container, for example, can be preserved.
- WAV can preserve representable channel masks. Custom FLAC channel masks require disabling the Streamable Subset. Floating-point PCM and unsupported channel layouts or formats result in an error.
- FLAC recompression preserves Vorbis tags, ReplayGain, cover art, CUE Sheet, Padding, and APPLICATION blocks. It regenerates STREAMINFO, MD5, and seek offsets. APPLICATION blocks with custom offset semantics are kept as-is, with a notice. Unknown FLAC blocks and extra information that cannot be mapped to the output trigger warnings.
- Cross-container conversion preserves title, artist, album, album artist, date, year, genre, composer, comments, track and disc numbers, and their totals. It supports MusicBrainz, ISRC, ASIN, BARCODE, CATALOGNUMBER, PUBLISHER, ReplayGain, and custom text where a mapping exists. Unicode, multiple values, and duplicate values are preserved.
- Supported metadata includes RIFF INFO/CSET in WAV, ID3v2.2–2.4 in WAV and AIFF/AIFF-C, native AIFF text and COMT text, and FLAC Vorbis Comment and PICTURE. WAV and AIFF outputs use ID3v2.4 and write compatible short ASCII fields to native chunks. If the text in the two locations differs, ID3 supplies the standard field and the native value is stored in a separate tag prefixed with `RIFF INFO:` or `AIFF TEXT:`. If the native value is just an ASCII fallback of the corresponding ID3 value (accents removed and unmappable characters replaced with `?`), the app skips it as a duplicate and shows a warning. When only native text is available, it maps directly to the standard fields.
- Cover art and other attached pictures retain their original bytes, type, MIME type, and description. The app can read basic dimensions from common JPEG and PNG headers and reads only the headers during conversion. See the security review for warnings, field mappings, and data that cannot be preserved across containers. [Metadata preservation limits](SECURITY_REVIEW.md#中繼資料保留範圍與限制)
- The JSON fields `vorbis_comments` and `text_tags` provide text previews, with up to 128 entries per input and up to 1,024 UTF-16 code units or UTF-8 bytes per entry, depending on the source format. Conversion has separate preservation limits.
- Sample-by-sample comparison uses interleaved channel order within each sample frame. PCM MD5 follows FLAC's signed, little-endian PCM definition. The FLAC Studio PCM SHA-256 input starts with `FLACStudio-PCM-v1` and one NUL byte, followed by the sample rate, bit depth, channel count, and channel mask (each a 32-bit little-endian value), and then the same PCM bytes. Use `Get-FileHash` for the hash of the entire file.
- Batch concurrency depends on CPU threads, file count, and estimated working buffer sizes. The memory budget is a scheduling estimate for the batch. A single file can use up to 16 encoding threads.
- Select actual file and folder paths directly for input and output. Conversion, settings, and reports reject paths that traverse Windows reparse points. The file system must support maintaining temporary-file automatic cleanup and committing output through file handles.
- WAV and AIFF are subject to their containers' 32-bit chunk size limits. Ogg FLAC, RF64, and BW64 are unsupported.

### Metadata limits

Lossless PCM verification covers audio properties and decoded samples. Cross-container metadata conversion depends on the available fields.

- ID3 can retain picture data, type, MIME type, and description. FLAC PICTURE dimensions, color depth, and palette size have no direct equivalents in ID3.
- Native FLAC CUESHEET and APPLICATION blocks are preserved when recompressing FLAC and trigger a warning when converting to WAV or AIFF. Some RIFF- or AIFF-specific chunks and unknown FLAC blocks also trigger warnings.
- Convertible ID3 frames include common text frames, TXXX, COMM text, MusicBrainz UFID, and pictures. Lyrics, ratings, chapters, private data, and frames using features such as encryption or compression are unsupported. Unmappable, damaged, or oversized data triggers a warning. Unsafe structures cause conversion to fail. [Metadata preservation scope and limits](SECURITY_REVIEW.md#中繼資料保留範圍與限制)

## Build and package locally

Building requires C++23-capable MSVC x64, CMake 3.28 or later, Ninja, Git, PowerShell 7, and Qt 6.12.1 for MSVC x64, including LinguistTools and the Qt Base Traditional Chinese and Japanese translations. The default tests also require Python 3. To use a local copy of the official FLAC source, pass `-FlacSource`. With that option omitted, as in the command below, CMake can retrieve the pinned version. Before editing translations, run `cmake --build build/release --target update_translations` to refresh the source files in `translations/`.

```powershell
pwsh -NoProfile -File ./scripts/build.ps1 -QtRoot C:/Qt/6.12.1/msvc2022_64 -BuildDir build/release
```

Use `-Analyze` for MSVC static analysis or `-Asan` for AddressSanitizer in separate build directories. If Ninja has trouble tracking header dependencies in an existing build directory, configure again with a new `-BuildDir`.

Packaging uses tested Release executables built from a clean commit. The packaging script verifies the Git commit, both executable hashes, and the corresponding Qt source. A working WiX Toolset build environment is needed to produce the MSI. Use `-PortableOnly` to produce just the Portable ZIP.

```powershell
pwsh -NoProfile -File ./scripts/package.ps1 -QtRoot C:/Qt/6.12.1/msvc2022_64 -BuildDir build/release -MetadataArchives ./out/third-party-source -QtSourceArchive ./out/third-party-source/qtbase-everywhere-src-6.12.1.tar.xz -QtTranslationsSourceArchive ./out/third-party-source/qttranslations-everywhere-src-6.12.1.tar.xz
```

Rebuilding the MSI requires WiX 7.0.0, the matching `WixToolset.UI.wixext` and `WixToolset.Util.wixext` extensions, and the source ZIP. To register the local extension, run `wix extension add WixToolset.Util.wixext/7.0.0` from the packaging working directory. The WiX source archive defaults to `out/third-party-source/wix-7.0.0-source.zip` and can also be specified with `-WixSourceArchive`. [WiX source](https://codeload.github.com/wixtoolset/wix/zip/b8977d6f88e7b68e000bac226a2814f236770570) · [WiX extension license](packaging/MS-RL.txt)

When the only changes are to the installer and developer documentation, you can verify and reuse the tested Portable ZIP.

```powershell
pwsh -NoProfile -File ./scripts/package-msi-refresh.ps1 -FromCandidate out/FLAC-Studio-0.1.1 -OutputDir out/FLAC-Studio-0.1.1-msi
```

TagLib 2.3.2 and utfcpp 4.2.0 use pinned sources and SHA-256 checksums. The build can fetch them automatically, or you can use `-MetadataArchives` to specify a folder containing downloaded archives.

The verification record documents tests and limitations. FLAC Studio's own code is licensed under the MIT License. [Verification record](VERIFICATION.md) · [MIT License](LICENSE) · [Third-party components and licenses](THIRD_PARTY_NOTICES.md)
