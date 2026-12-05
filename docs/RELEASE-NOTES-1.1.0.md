# FLAC Studio 1.1.0

[English](#english) · [第三方授權](../THIRD_PARTY_NOTICES.md)

- TAK 可作為 FLAC、WAV、RF64、BW64 轉檔及 FLAC 壓縮比較的來源。
- 音訊驗證支援 TAK 單檔及跨格式逐樣本 PCM 比對，並顯示各 TAK 來源的 MD5 狀態。
- 音訊標籤可編輯 FLAC Vorbis Comment 或 TAK APEv2，經完整驗證後另存副本。
- 音訊播放支援 TAK 串流與定位。偏好設定移至「設定」選單的獨立對話方塊。
- TAK 解碼 DLL 適用 Thomas Becker 的非商業條款，保留原始檔名和位元組。 [第三方授權](../THIRD_PARTY_NOTICES.md)

### 已知限制與驗收

來源未儲存 TAK MD5 時會明確顯示。可使用逐樣本比對檢查音訊內容。TAK 提供解碼，支援範圍取決於原廠 SDK。損毀或無法確認的標籤結構採唯讀，部分 APEv2 與 ID3v1 共存的檔案無法讀取或編輯標籤。

MSI 自動驗收為 338 PASS、0 FAIL、5 RISK、12 INFO，Windows 11 本機人工驗收 9/9 PASS。五項 RISK 為以下已知安裝條件。驗收結果不代表完整安全稽核通過，原廠閉源 DLL 內部也未納入來源審查。

1. 在自訂安裝情境中，一般使用者可能有權改名安裝目錄的上層資料夾。
2. 可寫入的上層資料夾可被重新建立，使同一安裝路徑指向不同內容。
3. 即使安裝資料夾有 OWNER RIGHTS 保護，使用者先建立的上層資料夾仍可能允許改名。
4. 若安裝目錄早已有較高版本的同名 DLL，Windows Installer 可能保留它。FLAC Studio 會拒絕 SHA-256 不符的 TAK DLL，該情況下 TAK 功能不可用。
5. 從 v1.0.0 升級並保留 Program Files 以外的位置時，上層資料夾仍可能由一般使用者改名。

請優先使用預設 Program Files。採用自訂位置時，請確認上層資料夾均由管理員控制，並使用乾淨的安裝目錄。

## English

- Use TAK as input for FLAC, WAV, RF64 and BW64 conversion and FLAC compression benchmarks.
- Verify a TAK stream or compare its PCM sample by sample with supported formats. Each TAK source reports its stored MD5 status.
- Edit FLAC Vorbis Comment or TAK APEv2 metadata and save a verified copy.
- Stream and seek TAK audio during playback. Open the Preferences dialog from the Settings menu.
- The TAK decoder retains its original filename and bytes and is subject to Thomas Becker's non-commercial license. [Third-party notices](../THIRD_PARTY_NOTICES.md)

### Known limits and validation

A missing stored TAK MD5 is reported. Sample-by-sample comparison remains available. TAK decoding depends on the vendor SDK. Malformed or unsupported tag layouts are read-only, and some files with both APEv2 and ID3v1 cannot expose or edit tags.

MSI automation recorded 338 PASS, 0 FAIL, 5 RISK and 12 INFO. Windows 11 manual acceptance recorded 9/9 PASS. These results cover the tested workflows. A complete security audit has not been established, and the closed-source vendor DLL internals were outside source review.

1. In a custom installation, a standard user may have permission to rename a parent directory.
2. A writable parent can be recreated, causing the original installation path to resolve to different content.
3. OWNER RIGHTS on the installation directory does not change permissions on a parent created by a standard user.
4. Windows Installer may retain a pre-existing DLL with a higher version. FLAC Studio rejects a TAK DLL whose SHA-256 differs from the official binary, leaving TAK support unavailable.
5. A v1.0.0 upgrade that retains a location outside Program Files may also retain a parent directory that standard users can rename.

Prefer the default Program Files location. For custom locations, choose a clean installation directory under administrator-controlled parents.
