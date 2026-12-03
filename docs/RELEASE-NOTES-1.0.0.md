# FLAC Studio v1.0.0

[繁體中文](#繁體中文) · [English](#english)

## 繁體中文

- 新增 RF64／BW64 整數 PCM 容器讀寫。WAV 自動模式在輸出超出 RIFF 上限時改用 RF64。BW64 支援 PCM 容器及既有 WAV 標籤，BWF／ADM 廣播區塊超出支援範圍。
- 已完成 8 GiB WAV 的轉檔與逐樣本完整往返驗證。8 GiB 是實測上限，實際容量取決於容器、檔案系統、位移與取樣框數。
- GUI 與 CLI 新增 FLAC 標籤、JPEG／PNG 封面及批次標籤編輯。副本通過壓縮影格及 PCM 驗證後才提交。
- 新增 FLAC、WAV、RF64、BW64 串流播放，提供定位、音量、靜音、裝置選擇與封面預覽。使用 Qt Multimedia 的 WASAPI 共享模式，Windows 可能進行混音及重取樣。
- 改善各分頁拖放、檔案對話方塊目錄記憶、標籤排列、欄寬與選取保留。
- CLI 的文字錯誤、警告、路徑及設定檔名稱改以 `\uXXXX` 顯示控制字元，防止外部檔案內容操控終端機畫面。`--json` 輸出維持原值。
- FLAC 標籤編輯會重新驗證實際解析的中繼資料區塊，遠端共用資料夾的來源在讀取期間被改變時會安全回報錯誤。
- MSI 安裝資料夾改用受保護的權限，一般使用者只能讀取及執行，資料夾擁有者也不保留修改權限的能力。安裝在 Program Files 以外的位置時，不會繼承上層資料夾的寫入權限；請選擇上層資料夾只有系統管理員可寫入的位置。Qt 外掛資料夾 `imageformats`、`platforms`、`styles`，以及執行檔、DLL 與 `qt.conf` 也套用相同的權限。
- 舊版安裝在 Program Files 以外時，安裝程式會拒絕直接升級。請先解除安裝舊版，確認原資料夾已刪除或沒有不是您安裝的檔案，再全新安裝。

Windows 11 x64 的 Portable ZIP 與英文 MSI 都包含 GUI 與 CLI，需安裝 Microsoft Visual C++ v14 x64 可轉散發套件。使用 `SHA256SUMS.txt` 核對附件。 [使用說明](../README.md) [第三方授權](../THIRD_PARTY_NOTICES.md)

## English

- Added integer PCM read/write support for RF64 and BW64. WAV Auto switches to RF64 when the output would exceed RIFF size limits. BW64 coverage is limited to its PCM container and supported WAV tags. BWF and ADM broadcast chunks are outside the supported workflow.
- Verified a complete 8 GiB WAV round trip with sample-by-sample checks. 8 GiB is the largest tested case. Capacity depends on container, filesystem, offset, and frame-count limits.
- Added FLAC tag and JPEG/PNG cover editing in the GUI and CLI, including batch tag edits. Edited copies are committed after compressed-frame and PCM verification.
- Added streaming playback for FLAC, WAV, RF64, and BW64, with seeking, volume, mute, output selection, and cover preview. Qt Multimedia uses WASAPI shared mode, where Windows may mix and resample audio.
- Improved page-specific drag and drop, remembered file dialog folders, and tag ordering, selection, and column sizing.
- CLI text errors, warnings, paths, and profile names now show control characters as `\uXXXX`, so external file content cannot manipulate the terminal display. `--json` output keeps the original values.
- FLAC tag editing now re-validates the metadata blocks it actually parses, so a source on a network share that changes between reads produces an error instead of an out-of-bounds read.
- The MSI now locks the installation folder: SYSTEM and Administrators have full control, Users can only read and execute, and the folder owner cannot change these permissions, even outside Program Files. For a custom location, choose a path whose parent folders are writable only by administrators. The Qt plugin folders `imageformats`, `platforms` and `styles`, the executables, the DLLs and `qt.conf` get the same permissions.
- If an earlier version is installed outside Program Files, the installer refuses to upgrade it. Uninstall it, make sure its folder is removed or contains nothing you did not install, then install this version.

Both the Windows 11 x64 Portable ZIP and the English MSI include the GUI and CLI. Install the Microsoft Visual C++ v14 x64 Redistributable and use `SHA256SUMS.txt` to verify downloads. [User guide](../README.en.md) [Third-party notices](../THIRD_PARTY_NOTICES.md)
