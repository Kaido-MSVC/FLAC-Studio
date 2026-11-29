# FLAC Studio

[English](README.md) | [繁體中文](README.zh-TW.md)

FLAC Studio 是 Windows 11 x64 的無損音訊轉檔工具。以 C++23、Qt Widgets 6.12.1 與 libFLAC 1.5.0 建置，桌面介面與命令列工具共用轉檔及驗證核心。支援繁體中文、日文及英文。

## 下載 v0.1.2

- [Windows x64 Portable ZIP](https://github.com/Kaido-MSVC/FLAC-Studio/releases/download/v0.1.2/FLAC-Studio-0.1.2-Windows-x64-Portable.zip)
- [Windows x64 MSI](https://github.com/Kaido-MSVC/FLAC-Studio/releases/download/v0.1.2/FLAC-Studio-0.1.2-Windows-x64.msi)
- [原始碼 ZIP](https://github.com/Kaido-MSVC/FLAC-Studio/releases/download/v0.1.2/FLAC-Studio-0.1.2-Source.zip)
- [SHA-256 清單](https://github.com/Kaido-MSVC/FLAC-Studio/releases/download/v0.1.2/SHA256SUMS.txt)

MSI 與兩支應用程式均未簽章。對應的第三方原始碼封存與發布說明見 [v0.1.2 正式發布頁](https://github.com/Kaido-MSVC/FLAC-Studio/releases/tag/v0.1.2)。

下載後可在 PowerShell 執行下列指令，將結果與 `SHA256SUMS.txt` 中同名檔案的值相比。

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath ./FLAC-Studio-0.1.2-Windows-x64-Portable.zip
```

## 使用

1. 解壓縮 Portable ZIP，從資料夾執行 `FLACStudio.exe`，或執行 MSI 安裝到預設的 `%ProgramFiles%\FLAC Studio`。兩種版本皆需 Microsoft Visual C++ v14 x64 可轉散發套件，由 Microsoft 單獨提供。 [Microsoft 下載文件](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist)
2. 在「批次轉檔」加入音訊檔或資料夾，也可從檔案總管拖曳。指定輸出位置，選擇 FLAC、WAV 或 AIFF、同名處理及是否保留資料夾結構。
3. 在「編碼設定」選擇 FLAC 官方壓縮等級 0 至 8、最大壓縮、相容性模式，或逐項覆寫參數。設定可另存成版本化 JSON，同一份設定可供 GUI 與 CLI 讀取。
4. 開始轉檔後，程式會重新解碼成品，逐樣本比對、核對音訊規格與 PCM 雜湊，通過後才提交成品。同名檔可回報錯誤或自動加尾碼。轉檔紀錄可匯出 JSON。
5. 在「音訊驗證」讀取規格和中繼資料，驗證一個檔案，或比對兩個檔案。使用「壓縮比較」跑指定組合，依容量選擇並套用最佳設定。

點選清單欄名可排序，拖曳欄界可調整欄寬，從「欄位」選單選擇要顯示的資訊。將滑鼠移至檔名可查看完整來源路徑。批次頁會顯示下一批或目前執行中的編碼設定，以及以已驗證檔案計算的容量比例。容量比例是輸出檔案大小除以來源檔案大小，包含容器和中繼資料。整體進度綜合各檔案的寫入、驗證與提交進度。處理速度計入寫入與比對所處理的 PCM 時長。預估剩餘時間會在已有完成樣本可估算時顯示。

「偏好設定」的語言預設跟隨 Windows 顯示語言。顯示語言超出支援範圍時使用英文。手動切換會立即更新介面和 Qt 檔案對話方塊，並保留目前工作及結果。介面外觀支援跟隨 Windows、淺色與深色。「說明」選單可查詢版本及完整離線授權資訊。建置提交可從「複製版本資訊」取得。

### Windows MSI 安裝

精靈依序顯示歡迎、MIT 授權同意、安裝位置、安裝選項、安裝確認、進度與完成畫面。可在安裝位置頁輸入或瀏覽資料夾。預設為 `%ProgramFiles%\FLAC Studio`，安裝範圍為此電腦的所有使用者。升級時，精靈優先採用 Windows Installer 登記的既有位置。

「建立桌面捷徑」初次安裝時預設勾選，可在安裝選項取消。安裝後可在所有使用者的桌面找到捷徑。修復與後續升級沿用先前選擇。靜默安裝可指定 `STUDIO_DESKTOP_SHORTCUT=0`。安裝成功後可勾選「啟動 FLAC Studio」，按下完成時由 Windows 桌面殼層啟動 GUI，這個選項預設未勾選。

同一份 MSI 可開啟三種語言的精靈。直接開啟 MSI 使用英文，繁體中文及日文可透過內嵌的 Windows Installer 語言轉換指定。Windows Installer 的正式 MSI 介面沒有依 Windows 顯示語言自動套用內嵌轉換的設定。

```powershell
msiexec.exe /i ".\FLAC-Studio-0.1.2-Windows-x64.msi"
msiexec.exe /i ".\FLAC-Studio-0.1.2-Windows-x64.msi" TRANSFORMS=:1028
msiexec.exe /i ".\FLAC-Studio-0.1.2-Windows-x64.msi" TRANSFORMS=:1041
```

已安裝 v0.1.1 等較舊版本時，直接開啟本 MSI 即可升級，舊版會在同一安裝交易中移除。若已安裝相同版本號的其他套件，請先從 Windows「已安裝的應用程式」解除安裝該套件，再開啟本 MSI。精靈的同意選項適用於 FLAC Studio 的 MIT 授權，第三方元件保有各自授權授予的權利。完整原文隨程式安裝。 [Windows Installer 語言轉換](https://learn.microsoft.com/windows/win32/msi/transforms)

## CLI

```powershell
.\flac-studio-cli.exe --help
.\flac-studio-cli.exe convert "來源.wav" "輸出.flac" --level 8 --threads 2
.\flac-studio-cli.exe convert "來源.flac" "輸出.wav"
.\flac-studio-cli.exe convert "來源.aifc" "輸出.flac"
.\flac-studio-cli.exe convert "來源.wav" "輸出.aiff"
.\flac-studio-cli.exe convert "來源.flac" "重新壓縮.flac" --profile "設定.json"
.\flac-studio-cli.exe info "來源.flac" --json
.\flac-studio-cli.exe verify "來源.wav" "輸出.flac" --json
.\flac-studio-cli.exe batch "音訊資料夾" --output-dir "輸出資料夾" --recursive --preserve-folders --suffix
.\flac-studio-cli.exe batch "來源.flac" --output-dir "輸出資料夾" --format aiff
.\flac-studio-cli.exe profile-save "設定.json" --level 8 --block-size 4096 --exhaustive true
.\flac-studio-cli.exe benchmark "來源.wav" --levels 0,5,8 --trials 3 --seconds 30 --json
.\flac-studio-cli.exe benchmark "來源.wav" --search --trials 12 --seconds 60 --report "比較.json"
```

壓縮比較可重複指定 `--candidate 設定.json` 以比較自訂組合。比較以相同 PCM 為基準，輸出比例為輸出位元組除以來源位元組。排名以輸出檔大小為主，大小相同時以編碼時間排序。編碼耗時涵蓋讀取來源至完成寫入，另行解碼驗證的耗時不納入速度。次數和時間是上限，時間於處理區塊之間檢查。

`--lang auto|zh-TW|ja-JP|en-US` 控制 CLI 的人類可讀訊息，預設為 `auto`。JSON 格式、欄位及結束代碼不受語言選項影響。

| 結束代碼 | 意義 |
| --- | --- |
| 0 | 作業成功 |
| 2 | 指令或選項用法有誤 |
| 3 | 轉檔、驗證、讀寫或批次項目失敗 |
| 4 | 未預期的執行錯誤 |
| 124 | 壓縮測試達到時間上限 |
| 130 | 作業取消 |

## 音訊與中繼資料

- 支援 RIFF WAV、AIFF 與 FLAC 互轉，以及 FLAC 重新壓縮。可讀取 AIFF-C 的 `NONE`（大端序）與 `sowt`（小端序），輸出使用標準 AIFF。可辨識 `.aif`、`.aiff` 與 `.aifc`，剖析依檔頭判定。
- WAV 與 FLAC 支援 1–8 聲道，以及 WAV 的標準整數 PCM 與 WAVE_FORMAT_EXTENSIBLE。AIFF 支援 4–32 位元整數 PCM、單聲道、立體聲與左／右／中三聲道。規格對四聲道列出多種配置，六聲道順序亦與 FLAC 常見 5.1 不同。無法確認對應的配置和含 `CHAN` 配置的 AIFF 會回報錯誤。有效位元深度獨立於容器位元深度，可保留如 24 位元容器內的 20 位元 PCM。
- WAV 可保留可表示的聲道遮罩。FLAC 的自訂聲道遮罩須停用 Streamable Subset。遇到浮點 PCM、未支援的聲道配置或格式會回報失敗。
- FLAC 重新壓縮保留 Vorbis 標籤、ReplayGain、封面、CUE Sheet、Padding 和 APPLICATION。重新產生 STREAMINFO、MD5 及定位偏移。APPLICATION 區塊如含自訂偏移意義，會原樣保留並提示。未知 FLAC 區塊及無法映射到輸出的附加資訊會有警告。
- 跨容器保留標題、演出者、專輯、專輯演出者、日期、年份、曲風、作曲者、備註、音軌與碟片編號及總數。支援 MusicBrainz、ISRC、ASIN、BARCODE、CATALOGNUMBER、PUBLISHER、ReplayGain 與可對應的自訂文字。保留 Unicode、多值與重複值。
- 支援 WAV 的 RIFF INFO／CSET、WAV 與 AIFF／AIFF-C 的 ID3v2.2–2.4、AIFF 的原生文字與 COMT 文字，以及 FLAC 的 Vorbis Comment 和 PICTURE。WAV 與 AIFF 輸出使用 ID3v2.4，並為相容的簡短 ASCII 欄位寫入原生區塊。若兩處文字不一致，標準欄位使用 ID3，原生值放入 `RIFF INFO:` 或 `AIFF TEXT:` 開頭的獨立標籤。原生值若只是同欄位 ID3 值的 ASCII 降級版本（去掉重音，無法對應的字元成為 `?`），視為副本略過並顯示警告。只有原生文字、沒有 ID3 時，原生值直接對應到標準欄位。
- 封面及其他附圖保留原始位元組、類型、MIME 與描述。程式可從常見的 JPEG／PNG 標頭補讀基本尺寸，轉檔過程只讀取標頭。警告、欄位名稱對應及無法跨容器保存的資料見 [中繼資料限制](SECURITY_REVIEW.md#中繼資料保留範圍與限制)。
- JSON 的 `vorbis_comments` 與 `text_tags` 提供文字預覽，每個輸入最多顯示 128 筆，每筆預覽最多 1,024 個 UTF-16 碼元或 UTF-8 位元組，依來源格式而定。轉檔有獨立的保存上限。
- 逐樣本比對採每個樣本框的交錯聲道順序。PCM MD5 對齊 FLAC 的帶正負號、小端序 PCM 定義。FLAC Studio PCM SHA-256 先加入 `FLACStudio-PCM-v1` 和一個 NUL，接著加入取樣率、位元深度、聲道數、聲道遮罩（各為 32 位元小端序），最後加入相同的 PCM 位元組。完整檔案雜湊可另用 `Get-FileHash`。
- 批次會以 CPU 執行緒、檔案數與工作緩衝區估算值決定同時處理檔案數。記憶體配額屬於批次排程估算。單檔設定最高 16 個編碼執行緒。
- 輸入與輸出請直接選取實體檔案及資料夾路徑。轉檔、設定與報告會拒絕經過 Windows 重新解析點的路徑。檔案系統需支援以控制代碼維持暫存檔自動清除狀態及提交輸出。
- WAV 與 AIFF 受容器的 32 位元區塊大小限制。Ogg FLAC、RF64 和 BW64 尚未支援。

### 中繼資料限制

PCM 無損驗證涵蓋音訊規格及解碼樣本。跨容器的中繼資料依可用欄位轉換。

- ID3 可留存附圖資料、類型、MIME 與描述。FLAC PICTURE 的尺寸、色彩深度及色盤大小在 ID3 中無直接對應。
- FLAC 的原生 CUESHEET 與 APPLICATION 區塊在 FLAC 重新壓縮時保留，轉成 WAV 或 AIFF 時會警告。部分 RIFF／AIFF 專屬區塊與未知 FLAC 區塊也會警告。
- 可轉換的 ID3 框架包括常用文字、TXXX、COMM 文字、MusicBrainz UFID 與圖片。歌詞、評分、章節、私有資料及加密、壓縮等框架超出支援範圍。無法對應、損毀或超過上限的資料會警告，遇到不安全的結構會拒絕轉檔。 [中繼資料保留範圍與限制](SECURITY_REVIEW.md#中繼資料保留範圍與限制)

## 建置與本機封裝

需要支援 C++23 的 MSVC x64、CMake 3.28 以上、Ninja、Git、PowerShell 7 和 Qt 6.12.1 MSVC x64（含 LinguistTools 及 Qt Base 繁體中文和日文翻譯）。預設測試另需 Python 3。範例沿用已下載的 FLAC 官方原始碼，省略 `-FlacSource` 可由 CMake 取得固定版本。編輯翻譯前可執行 `cmake --build build/release --target update_translations` 更新 `translations/` 內的來源檔。

```powershell
pwsh -NoProfile -File ./scripts/build.ps1 -QtRoot C:/Qt/6.12.1/msvc2022_64 -BuildDir build/release
```

`-Analyze` 與 `-Asan` 可分別在獨立建置目錄開啟 MSVC 靜態分析與 AddressSanitizer。若使用舊的建置目錄並遇到 Ninja 標頭依賴追蹤異常，改用新的 `-BuildDir` 重新設定。

封裝採用乾淨提交且通過測試的 Release 執行檔。封裝腳本會核對 Git 提交、兩支執行檔的雜湊及 Qt 對應原始碼。提供可用的 WiX Toolset 建置環境，即可產出 MSI。只需要 Portable ZIP 時加上 `-PortableOnly`。

```powershell
pwsh -NoProfile -File ./scripts/package.ps1 -QtRoot C:/Qt/6.12.1/msvc2022_64 -BuildDir build/release -MetadataArchives ./out/third-party-source -QtSourceArchive ./out/third-party-source/qtbase-everywhere-src-6.12.1.tar.xz -QtTranslationsSourceArchive ./out/third-party-source/qttranslations-everywhere-src-6.12.1.tar.xz
```

重建 MSI 需要 WiX 7.0.0、同版的 `WixToolset.UI.wixext`、`WixToolset.Util.wixext` 及原始碼 ZIP。可在執行封裝的工作目錄以 `wix extension add WixToolset.Util.wixext/7.0.0` 登記本機擴充套件。預設從 `out/third-party-source/wix-7.0.0-source.zip` 讀取 WiX 原始碼，亦可指定 `-WixSourceArchive`。 [WiX 原始碼](https://codeload.github.com/wixtoolset/wix/zip/b8977d6f88e7b68e000bac226a2814f236770570) [WiX 擴充套件授權](packaging/MS-RL.txt)

只有安裝程式與開發文件變更時，可驗證並沿用已測試的 Portable ZIP：

```powershell
pwsh -NoProfile -File ./scripts/package-msi-refresh.ps1 -FromCandidate out/FLAC-Studio-0.1.1 -OutputDir out/FLAC-Studio-0.1.1-msi
```

TagLib 2.3.2 與 utfcpp 4.2.0 使用固定來源與 SHA-256，建置可自動取得，或以 `-MetadataArchives` 指定已下載的封存檔資料夾。

測試與限制見 [驗收紀錄](VERIFICATION.md)。自有程式碼採 [MIT](LICENSE)。 [第三方元件與授權](THIRD_PARTY_NOTICES.md)
