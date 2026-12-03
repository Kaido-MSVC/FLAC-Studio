# FLAC Studio 驗收

## v1.0.0 第三階段音訊播放

使用者確認第二階段人工驗收通過。第二階段與 GUI 修正已建立本機回復提交 `0aa5d3a75a1e0d2f293d875660816cb3eca2fa9c`，並由該提交建立 `dev/v1.0.0-phase3`。第三階段本機候選版採用 C++23、MSVC 19.52.37029、Qt 6.12.1、libFLAC 1.5.0、TagLib 2.3.2 與 utfcpp 4.2.0。

Windows x64 Release GUI 的 SHA-256 為 `493109BD70A01DB2C749CE846B39D6D51598AEFFD0952E7023B02A68C2E79A0E`。請保留候選目錄內的 DLL、外掛程式及 `qt.conf`。

### 播放功能與輸出架構

- 音訊播放分頁支援開啟、拖放、記憶上次成功開啟的目錄、播放、暫停、繼續、停止、時間定位、音量、靜音與裝置選擇。顯示來源格式、取樣率、位元深度、聲道、標題、演出者、專輯及可預覽的內嵌封面。
- 背景 Qt 執行緒沿用 Windows 唯讀檔案開啟、libFLAC 與 RIFF/WAVE、RF64、BW64 的 PCM 讀取器。Windows 音訊接收有號 16 位元或 32 位元 PCM，單次解碼保留一個區塊，Qt 輸出要求約 100 ms 的軟體緩衝。檔案位移與取樣框索引採 64 位元。STREAMINFO 未記錄總取樣框數時，先嘗試使用 libFLAC 的尾端查詢。
- 唯一輸出路徑為 Qt `QAudioSink` 的 Windows WASAPI 共享模式。Qt 6.12.1 原始碼使用 `AUDCLNT_SHAREMODE_SHARED` 與自動 PCM 轉換。Windows 混音器及 Qt 可能依選用的裝置做格式轉換、聲道轉換或重取樣。 [Qt Multimedia](https://doc.qt.io/qt-6.12/qtmultimedia-index.html) [Microsoft WASAPI](https://learn.microsoft.com/en-us/windows/win32/coreaudio/wasapi)

### 測試與記憶體

| 驗證項目 | 結果 |
| --- | --- |
| Windows x64 Release 與既有回歸 | CTest **11/11 通過**，包括四種 DPI、三種語言、轉檔及 FLAC 標籤編輯。初次 GUI 回歸在背景執行緒結束時出現 Windows 堆積錯誤。將 Qt 裝置通知移到 GUI 執行緒後，背景列舉、解碼及輸出的最終回歸通過。 Release 建置 最終 CTest |
| PCM 與來源檔 | 針對 FLAC、RIFF、RF64、BW64 核對 PCM 及反覆定位，涵蓋 44.1／48／96／192 kHz、8／16／24／32 位元及單聲道、雙聲道、六聲道。播放前後逐位元組核對小檔來源，另驗證拒絕浮點 WAV 及截斷 FLAC。 [測試原始碼](tests/core.cpp) |
| WASAPI 實際端點 | 以靜音串流測試有效音訊端點。涵蓋 FLAC、RIFF、BW64、暫停、繼續、停止、反覆定位、切換端點、播至結尾及裝置不支援的 PCM 格式。GUI 同時驗證成功開啟後的目錄、標籤及封面。 [GUI 測試原始碼](tests/gui.cpp) |
| 大型檔案 | 使用既有 **8,589,934,592 位元組 RF64** 與 **1,604,109,325 位元組 FLAC**。兩檔在六個位置的 PCM 相同，包含超過 4 GiB 檔案位移與接近最後一個取樣框的位置。實際 GUI 對兩檔各做四次定位及靜音播放。 PCM 抽樣 GUI 大檔定位 |
| 記憶體 | 上述 GUI 大型檔案測試觀察到的峰值工作集為 **51,146,752 位元組（48.8 MiB）**，抽樣最高私用記憶體為 **15,650,816 位元組（14.9 MiB）**。量測包含整個 GUI 測試行程及 Qt DLL，取樣迴圈在每次讀取 Windows 行程計數器與模組清單後等候 20 ms，共 20 個樣本。 量測及已載入模組 |
| 記憶體安全回歸 | MSVC AddressSanitizer 的 `core_audio` 與 100% DPI 的 `gui_scale_1` 均通過。 核心 ASan GUI ASan |

### 授權、部署與安全審查

新增的可執行元件是 Qt 6.12.1 原廠 `Qt6Multimedia.dll`（1,434,424 位元組）及其依賴 `Qt6Network.dll`（1,753,912 位元組）。沿用已驗證的 Windows 平台、現代樣式及 JPEG 外掛程式。實測載入 Windows 自帶的 MMDevApi、AUDIOSES 與 Mfplat，候選目錄排除 FFmpeg、Qt 媒體及 TLS 外掛程式。

依 Qt 原廠 SBOM 採 LGPL-3.0-only，隨附現有 LGPL／GPL 條文、Qt Multimedia SPDX 清冊及 DLL 內含 DR Libs 0.14.6 的原始授權。依官方 SHA-256 核對的 Qt Multimedia 對應原始碼 為 10,652,900 位元組，與執行檔分開保存。已更新封裝明細及對應來源檔檢查。 [第三方授權](THIRD_PARTY_NOTICES.md) 原廠部署輸出

與第二階段 GUI 修正版比較，兩個 EXE、Qt DLL 與外掛合計由 **31,761,744** 增至 **34,936,768** 位元組，增加 **3,175,024 位元組（3.03 MiB）**。此數字以未壓縮的執行元件計算。 部署檔案清冊與雜湊

安全審查採 Full Audit Mode、`quick`，完成一輪來源檢查及一次最終覆蓋複核。確認漏洞 0 項，4 個來源單元已檢查、3 個延後、1 個範圍外。Windows 缺少正式檔案驗證器所需的開檔旗標，記憶體內的結構及語意驗證通過，安全審查狀態為 `incomplete`。延後項目包含未支援檔案的 AIFF 平行解析路徑、原生解碼函式庫、實體拔除及遠端檔案系統等待時限。 安全審查報告

使用者已確認第三階段本機人工功能驗收通過，功能凍結。實體音訊裝置拔除仍待人工驗證。本階段未推送、建立正式標籤或發布。

## v1.0.0 第二階段進度與本機驗收

使用者確認第一階段人工驗收通過後，建立本機回復提交 `023b8fc`。第二階段變更在 `dev/v1.0.0-phase2` 開發工作樹，沿用 C++23、MSVC 19.52.37029、Qt 6.12.1、libFLAC 1.5.0、TagLib 2.3.2 與 utfcpp 4.2.0。

目前已完成實作、Release 建置、自動測試及大型 FLAC 音訊完整性驗證，停在本機人工驗收。第二階段尚未提交、推送、建立正式標籤或發布。

| 功能 | 實作與驗收 |
| --- | --- |
| Vorbis Comment | GUI／CLI 共用新增、修改、移除和追加值。支援 TITLE、ARTIST、ALBUM、ALBUMARTIST、DATE、TRACKNUMBER、TRACKTOTAL、DISCNUMBER、DISCTOTAL、GENRE、COMPOSER、COMMENT、COPYRIGHT、自訂欄位及 Unicode。測試保留未編輯欄位、重複值和空值，也驗證鍵名操作不分大小寫。 |
| PICTURE | 讀取內嵌封面、預覽 JPEG／PNG、選擇圖片類型及說明、新增、替換、移除和原樣匯出。測試 1200 × 1200 JPEG、PNG、多圖、空封面及匯出位元組。外部 URL 不會讀取，其他既有內嵌格式可保留及匯出。匯入及預覽 JPEG／PNG 的畫素上限為 16,777,216。 |
| 批次及容量 | GUI 和 CLI 均可套用明確指定的標籤操作，逐檔提交到指定資料夾。單檔可管理封面。測試原有標籤的 FLAC 和完全沒有標籤／封面的 FLAC，確認批次只改動指定欄位。 |
| 音訊及交易 | 設定不觸發編碼器。來源使用既有唯讀控制代碼，壓縮影格以 1 MiB 區塊複製，提交前核對影格 SHA-256 及解碼 PCM。小檔獨立核對未修改 STREAMINFO、APPLICATION、保留區塊和封面，以及取消、同名輸出、過期的編輯版本。 |
| PADDING | 編輯差額可由既有 PADDING 容納時，維持第一個音訊影格的位置。容量不足時會重算音訊起始位置。兩種情況都另存副本，因此均有串流複製 I/O；既有來源不進行就地寫入。 |

Windows x64 Release 的 **11 項** CTest 均通過，包含四種 GUI 縮放與獨立 Mutagen／SoundFile 核對。新增 GUI 流程實際開啟 FLAC、修改 Unicode 標題、匯入 PNG 並儲存副本。首次 GUI 回歸的分頁數斷言仍要求六頁，更新後四項皆通過。另以本機驗收目錄及限制後的 PATH 重跑編輯測試，確認 JPEG 外掛可用。 Release 回歸 GUI 重跑

MSVC AddressSanitizer 的 `core_audio` 和 `flac_editor_workflows` 共 **2 項通過**。Qt Linguist 從來源擷取 484 筆文字，繁體中文、日文與英文翻譯檔均包含對應項目。 ASan 日誌

Full Audit Mode 的 `quick` 審查完成一輪來源檢查及一次覆蓋度複核。已審查 7 個單元，確認漏洞 0 項，另有 4 個覆蓋單元延後。結構與語意驗證已通過。正式檔案驗證器因 Windows 不具備所需的安全開檔旗標而停止，審查狀態維持 `incomplete`。 安全審查報告

以第一階段留下的 **802,025,089 位元組 FLAC** 實測新增 TITLE。來源含 1,073,741,814 個取樣框。執行時間 **130.16 秒**，包含完整串流寫入、壓縮影格核對與雙邊 PCM 解碼比對。執行期間一次讀得 CLI 峰值工作集 14,110,720 位元組，行程結束後未取得完整峰值。來源與成品檔案等長，音訊起始位置均為 48,552 位元組。來源整檔 SHA-256 未改變，獨立串流核對的壓縮影格 SHA-256 為 `f4e259ec03e9681e8df3d54a7226bb16782a7b6fc78b0406cca4853ebad51309`，PCM MD5／SHA-256 與第一階段獨立來源結果一致。 效能 音訊完整性

JPEG 使用 Qt Base 6.12.1 原廠 SDK 的 `qjpeg.dll` 及內含的 LibJPEG-turbo 3.2.1，依 Qt SPDX 清冊保留 IJG、BSD-3-Clause 原廠授權與著作權。既有 Qt Base 對應原始碼封存的 SHA-256 已核對。產品端補上 IJG 指定聲明，封裝腳本納入外掛、授權清冊及原廠檔案。此次交付為本機驗收執行檔。 [第三方授權聲明](THIRD_PARTY_NOTICES.md)

| 本機驗收檔案 | SHA-256 |
| --- | --- |
| `build/v100-phase2/bin/FLACStudio.exe` | `97290CDDDB96FFADAA29A9F8B9CB1186B770131D35E9A1498A38864F27FDBC3A` |
| `build/v100-phase2/bin/flac-studio-cli.exe` | `FC0E3F100EBF55E9F54227668A3C8F4E178AD114B2FB67C3AA41679980DD71AA` |
| `build/v100-phase2/bin/imageformats/qjpeg.dll` | `90FF30DF6D7E5A074AAD2640A6A368ED0AB1984640BD90FD2876B5A87A7F6A95` |

### 第二階段人工驗收回饋修正

新版 Windows x64 Release 位於 FLACStudio.exe，版本為 `1.0.0`。來源為 `dev/v1.0.0-phase2` 的本機工作樹，基準提交為 `023b8fc`。建置採用原有的 C++23、Qt 6.12.1、libFLAC 1.5.0、TagLib 2.3.2 與 utfcpp 4.2.0。舊候選版仍在 `build/v100-phase2/bin`。

| 項目 | 修正及驗證 |
| --- | --- |
| 對話方塊 | 使用既有 QSettings，分別記憶 FLAC 開啟、單檔另存、批次另存、封面匯入及匯出的位置。轉檔、驗證、壓縮比較、編碼設定檔及報告的選取位置也依用途管理。GUI 測試涵蓋重啟、無效的記憶目錄、取消及 FLAC 開啟失敗。 |
| 拖放 | 轉檔頁維持原流程。驗證頁可接收一個音訊檔案或一對比較來源，壓縮比較頁可接收一個音訊來源或一組 JSON 編碼器設定檔。FLAC 編輯器接收單一 FLAC 或多檔批次，封面頁每次可新增一張 JPEG 或 PNG。測試涵蓋拖至比較欄位、拒絕不合規格的拖放、取消切換時保留未存的標籤及封面，以及批次處理所有選取檔案。 |
| 標籤表格 | 原地設定既有欄位，替換選取值時保留同名的其他值，新增的列置於底部。測試涵蓋空值、移除、選取與捲動位置、可調整的名稱欄、延展的值欄和完整 Tooltip。另存後重新讀取中繼資料順序與內容，並逐樣本比對原始音訊及副本。 |

本輪 Release CTest 的 **11 個項目皆通過**。四個 GUI 縮放項目（100%、125%、150%、200%）以最終建置驗證，涵蓋繁體中文、日文、英文及淺色／深色介面。9 個項目初次通過。兩個獨立中繼資料項目初次因 Python 搜尋路徑缺少原有測試工具而無法載入，加入既有的 `out/metadata-deps/oracles` 後通過。另以只有 Windows 系統路徑的 PATH 及候選目錄內的 Qt 外掛執行 GUI 測試，確認本機目錄可載入平台、樣式與 JPEG 外掛。依本次範圍，沿用前次 8 GiB 大型檔案證據。 建置 初次 CTest 獨立中繼資料核對 最終 GUI 回歸 本機執行環境

| 新版驗收檔案 | SHA-256 |
| --- | --- |
| `build/v100-phase2-gui-fix/bin/FLACStudio.exe` | `A48CFCFD141A92CB6A69C20B9C318986635E23C158270A98CF3DD326E868DA62` |
| `build/v100-phase2-gui-fix/bin/flac-studio-cli.exe` | `33CFCE8ACEEB4A9BDDE34F3BFADB976F46F64AABDFEB183B00B11262259F7418` |

使用者已確認第二階段本機人工驗收通過。包含 GUI 修正的本機提交作為第三階段回復基準。

## v1.0.0 第一階段本機驗收

本機開發分支為 `dev/v1.0.0-phase1`，起點為 `984f826c855ff7dae8a74f80d09dfcf4518d942a`。起始工作樹乾淨，其程式碼、建置、測試及翻譯與正式 `v0.1.2` 公開快照一致。建置來源包含本階段未提交的變更。

使用者已確認第一階段候選版通過人工驗收。此階段以本機 Git 提交作為第二階段的回復基準。

| 輸出選項 | 讀取辨識 | 寫入與限制 |
| --- | --- | --- |
| WAV | 讀取 `RIFF/WAVE` 整數 PCM | 32 位元 RIFF、data 大小。輸出超過容器上限會回報錯誤。 |
| WAV（自動） | 依實際檔頭讀取 | 完整 RIFF 大小含標頭、標籤與填補位元組。溢出時改用 RF64，副檔名保留 `.wav`。來源未提供總取樣數時，先預留可用於 ds64 的區塊，完成寫入才決定格式。 |
| RF64 | 讀取 `RF64/WAVE`、ds64 及延伸區塊大小表 | 寫入 64 位元 RIFF 大小、data 大小與取樣框數。 |
| BW64 | 讀取 `BW64/WAVE`、ds64 及延伸區塊大小表 | 寫入 64 位元大小，ds64 保留欄位按規格填零。僅支援 PCM 容器及既有 WAV 通用標籤對應，遇到 BWF／ADM 區塊會提示略過。 |

同一核心負責 GUI、CLI 與批次。WAV 系列沿用整數 PCM 的 8、16、24、32 位元容器、4–32 有效位元、1–8 聲道及取樣率檢查。自訂或未指定聲道配置的來源轉 FLAC 時，沿用 Streamable Subset 限制。已知 WAV 輸出大小先檢查磁碟可用空間，未知長度、壓縮輸出與並行作業依實際寫入結果判定。轉檔經固定大小區塊、逐樣本驗證及無覆寫提交。8 GiB 是本階段實測上限，程式容量另受檔案系統、檔案偏移量及 FLAC STREAMINFO 的 36 位元取樣框數限制。

| 驗收項目 | 實測結果 |
| --- | --- |
| Windows x64 Release | Windows 11 25H2、MSVC 19.52.37029.0、Windows SDK 10.0.28000.0、C++23、CMake 4.5.0、Ninja 1.13.2、Qt 6.12.1、libFLAC 1.5.0、TagLib 2.3.2、utfcpp 4.2.0。GUI 和 CLI 的 PE 為 x64，兩支均保留高熵 ASLR、Dynamic Base 及 DEP 旗標。 |
| Release 功能回歸 | 10 項通過。新測試驗證 RF64／BW64 雙向轉換、未知與重複 FourCC、ds64 表格、填補、截斷、WAV 標籤、來源無總取樣數、輸出格式選項及錯誤後暫存清理。另驗證 GUI 的 BW64 轉檔。既有核心、CLI、AIFF、中繼資料與四種縮放回歸通過。 |
| AddressSanitizer | 獨立 MSVC ASan 建置的 `core_audio` 與 `long_wave_workflows` 兩項通過。載入既有 MSVC ASan 執行階段僅調整測試行程的 PATH。 |
| 授權 | RF64／BW64 依 EBU Tech 3306 與 ITU-R BS.2088-2 自行實作。規格以官方連結引用，工作樹無規格原文或第三方範例碼副本。沿用既有 Qt、libFLAC、TagLib、utfcpp 和其授權清冊，兩份中繼資料來源封存的 SHA-256 與釘選值相符。 [EBU Tech 3306](https://tech.ebu.ch/publications/tech3306) [ITU-R BS.2088-2](https://www.itu.int/rec/R-REC-BS.2088-2-202511-I/en) [第三方授權聲明](THIRD_PARTY_NOTICES.md) |
| 安全審查 | Full Audit Mode，`quick`，一輪來源檢查及一次覆蓋度複核。已確認漏洞 0，延後 9 個覆蓋項目，另有 2 個範圍外項目。結構及語意檢查通過，正式檔案驗證器因 Windows 的安全開檔旗標不可用而未完成。 審查報告 |

Release 測試初次執行發現 GUI 測試仍使用原音訊篩選字串，中繼資料工具則因自動找到 Python 3.15 而無法載入為 Python 3.14 編譯的 NumPy。更新 GUI 測試的篩選字串，並在 BW64 測試前重新加入已完成的 FLAC 輸出作為來源。明確選用既有 Python 3.14 後，重跑受影響項目通過。 Release 初次執行 中繼資料重跑 GUI 重跑 ASan 日誌

### 大型檔案

兩個來源都在本機 NTFS 磁碟實際寫入 48 kHz、16 位元、立體聲測試 PCM。轉 FLAC 使用壓縮等級 0 和兩個執行緒。表內為各 CLI 命令從啟動至完成的時間，包含程式內的逐樣本核對，另以 Python 檢查輸出標頭並串流重算 PCM MD5。

| 流程 | WAV 輸入／輸出大小 | WAV → FLAC | FLAC → WAV 系列 | PCM MD5 |
| --- | ---: | ---: | ---: | --- |
| RIFF → FLAC → 自動 RIFF | 4,294,967,300 位元組 | 179.363 秒 | 143.523 秒 | `cb60355989d47e29c19baea86846e672` |
| BW64 → FLAC → 自動 RF64 | 8,589,934,592 位元組 | 326.924 秒 | 377.578 秒 | `561764ad57150843b794aa207b710408` |

RIFF 的容量欄位從檔案開頭扣除 8 位元組。第一列的 RIFF 欄位為 4,294,967,292，對應此聲道及取樣框大小可寫入的最大 RIFF。8 GiB 的 FLAC 於總取樣數仍可用時，強制輸出標準 WAV 正確拒絕。接著將該測試 FLAC 的 STREAMINFO 總取樣數設為未知，驗證自動模式可在完成寫入時回填 RF64 的 ds64，保留 2,147,483,628 個取樣框。兩組的 PCM MD5 與 SHA-256 均和獨立產生的來源雜湊相符。 [大型檔案測試程式](tests/long_wave_large.py) 逐筆結果

本機人工驗收執行檔位於 `build/v100-phase1/bin`，附驗收用的既有 Qt 平台及樣式外掛。檔案雜湊如下。

| 執行檔 | SHA-256 |
| --- | --- |
| `FLACStudio.exe` | `944EB0918B3D7DAD8105B616BFC6D4E0878D6A563AA4DFDA271FC9C30412D0F2` |
| `flac-studio-cli.exe` | `076F53F4B00FBBAE7F81F4358D20CE39BAEE33A1A095B1A6541471D0F83A65CE` |

## v0.1.2 正式發布驗收

建置提交為 `21bd6c045e6528bcc42c018984e32f40495d94f7`。公開原始碼 ZIP 對應 `v0.1.2` 標籤，程式、依賴釘選、建置與封裝輸入均與該建置提交一致。公開快照更新發布文件並排除本機需求文件與歷史，套件保留當時的建置識別碼。

| 驗收項目 | 實測結果 |
| --- | --- |
| 乾淨 Windows x64 Release | 在乾淨工作樹與全新建置目錄完成，CTest 9/9，20.70 秒。包含核心、CLI、AIFF、四組 GUI 縮放，以及 Mutagen／SoundFile 中繼資料矩陣。 |
| 版本與 DLL 載入 | 兩支 EXE 的檔案版本與產品版本皆為 0.1.2，「關於 FLAC Studio」顯示 0.1.2。PE 保留高熵 ASLR、DEP 與 `0x0A00` 相依載入旗標。TagLib 採靜態連結。MSI 與兩支應用程式均未簽章。 |
| MSI 與 Portable | 三語分別通過 ICE，嵌入語言轉換後再通過 ICE。MSI 管理解包回傳 0，105 個相對路徑及檔案 SHA-256 與 Portable 一致。 |
| 解壓後的 Portable | 使用只含 Windows 系統目錄的 PATH，CLI 版本、完整中繼資料矩陣、實際 WAV → FLAC 轉檔與逐樣本驗證均通過，GUI 從解壓目錄載入 Qt 與外掛程式並正常啟動。 |
| 安裝與解除安裝 | 在沒有既有安裝的 Windows 11 x64 以 `msiexec /qn` 安裝及解除安裝，皆回傳 0。安裝後 105 個檔案與 Portable 一致，開始功能表與共用桌面捷徑可啟動 GUI，安裝版 CLI 轉檔驗證通過。解除安裝後移除登記、安裝資料夾與兩個捷徑，使用者輸出保留。 |
| 正式 v0.1.1 → v0.1.2 MSI 升級 | 在 Windows 11 家用版 25H2 x64（組建 26200.9974）實測。舊版 MSI 從 GitHub 正式發布頁下載，大小為 11,010,048 位元組，SHA-256 與既有發布清單一致（`a94575e4819bfe05c800fe0859432af45e8380def9587114daf9ff10c6dd01a1`）。舊版以 `msiexec /qn /norestart` 安裝至測試專用位置，新版直接升級，兩次均回傳 0。日誌確認舊版移除，升級後保留原安裝位置，Windows 只登記一筆 0.1.2，且兩支 EXE 版本均為 0.1.2。 |
| 升級後捷徑、程式與使用者資料 | 開始功能表與共用桌面捷徑皆在原位置啟動新版 GUI，工作目錄指向安裝位置。新版 CLI 顯示 0.1.2，完成 WAV → FLAC 轉檔，舊版與新版輸出的 PCM 均與來源逐樣本相符。四項 GUI 測試設定（語言、主題、工作數及輸出資料夾）及合成來源、轉檔輸出的 SHA-256 在升級及移除時均保留。 |
| 測試環境清理 | 新版 MSI 解除安裝回傳 0。確認測試安裝登記、程式資料夾及兩個共用捷徑均已清除。測試設定先核對保留結果，之後只清除測試建立的值。 |

維護者另行確認 v0.1.2 的安裝、升級及解除安裝正常。

本版未重跑 AddressSanitizer（ASan）與 MSVC `/analyze`。MSI 修復、交易回復、三語精靈互動操作、完成後啟動權杖、升級時原先停用桌面捷徑的組合，以及 UNC、非 NTFS 和完整隔離模糊測試均未驗收。

## v0.1.1 驗收

### 第五階段人工驗收

維護者以 foobar2000 比對實際轉檔，確認標籤正常保留，同時確認最新候選 MSI 的安裝、解除安裝與降版警告均正常。跨容器中繼資料的發布阻擋項目已解除。測試使用建置提交 `7884e7860af4627652c5b550c9df1ef0c2aee8bf` 的 MSI 與 Portable。

MSI 升級、修復、交易回復、靜默安裝、完成後啟動權杖，以及 UNC、非 NTFS 和完整隔離模糊測試仍待驗收。下列歷史紀錄保留各階段當時的狀態。

GitHub 上的 `v0.1.1` 是 Latest 正式版，標籤指向 `ecb2451e175936e4890774a6d3f4f60aba9a564a`。MSI、Portable 與第三方原始碼沿用已驗收的檔案。公開來源快照更新發布文件並排除內部需求與歷史。經由公開下載網址重新取得的九個附件均核對檔案大小和 SHA-256。公開目錄樹、原始碼附件和 GitHub 自動產生的 ZIP 皆核對 136 個檔案。 [正式發布](https://github.com/Kaido-MSVC/FLAC-Studio/releases/tag/v0.1.1) 發布後證據

### 第四階段追加：中繼資料完整性

使用 Mutagen 1.48.1 獨立讀回 ID3v2／Vorbis Comment／PICTURE。使用 SoundFile 0.14.0 與 libsndfile 1.2.2 解碼，逐樣本與預先產生的 44.1 kHz、16 位元、2 聲道 PCM 比對。每條路徑測試有資料、無資料及損毀資料。每次轉檔後重算來源檔 SHA-256。 [測試原始碼](tests/metadata.py)

| 路徑 | 標籤、圖片與 PCM | 損毀來源 |
| --- | --- | --- |
| WAV → FLAC | 通過 | 警告後保留 PCM |
| FLAC → WAV | 通過 | 明確拒絕，無輸出 |
| AIFF → FLAC | 通過 | 警告後保留 PCM |
| FLAC → AIFF | 通過 | 明確拒絕，無輸出 |
| WAV → FLAC → WAV | 兩段都通過 | 第一段警告後，兩段 PCM 均相符 |
| AIFF → FLAC → AIFF | 兩段都通過 | 第一段警告後，兩段 PCM 均相符 |
| AIFF-C → FLAC | `NONE` 通過，另以有標籤的 `sowt` 複驗 | `NONE` 警告後保留 PCM |
| FLAC → FLAC | 通過 | 明確拒絕，無輸出 |

每段有標籤的測試比較繁中、日文、歐洲語言及組合字元、標準欄位、自訂欄位、重複值、空值，以及圖片類型、MIME、描述與 SHA-256。另驗證 RIFF 預設 ISO-8859-1、明確 CSET、原生與 ID3 衝突、AIFF COMT、ID3v2.2／2.3 的舊編碼及日期、ID3v2.4 的 unsynchronisation、32 MiB 與欄位數上限。封裝完整但影像資料截斷的樣本保留同一份圖片位元組。

| 圖片樣本 | 原始資料 SHA-256 |
| --- | --- |
| JPEG 1200×1200 | `7a8a3cd84ed85d4b94844c32feba2dc0a8b360d6fbdec247091b384975407b43` |
| PNG | `44ea688c5cbd2ac764432a29c3b4c361342aaa26eea5c2ad816a4d8fd0e2601f` |

第三方測試工具只安裝到本機隔離測試資料夾。用對應的 Python 設定 `PYTHONPATH`，建置時傳入 `-MetadataOracles -PythonExecutable <python.exe>` 即會在 CTest 加入 `metadata_workflows`。 [保存限制](SECURITY_REVIEW.md#中繼資料保留範圍與限制)

候選建置來源為本機提交 `7884e7860af4627652c5b550c9df1ef0c2aee8bf`。Release 在乾淨獨立工作樹及全新的建置目錄完成。原始碼 ZIP 重新執行 Git 封存後逐位元組雜湊一致。此處的最終驗收結果記在目前工作樹。

| 驗收項目 | 實測結果 |
| --- | --- |
| 乾淨 Windows x64 Release | CTest 9/9，19.80 秒。含既有 8 項安全與功能回歸，以及獨立中繼資料測試。 Release 日誌 |
| AddressSanitizer | CTest 9/9，74.70 秒。應用程式、libFLAC 和 TagLib 都以 ASan 編譯，Qt 使用原廠 DLL。未回報 ASan 錯誤。 ASan 日誌 |
| MSVC `/analyze` | 新增及變更的產品程式碼未出現 C 系列診斷。完整分析的四則 C6011 位於原有 GUI 測試，延續原第四階段已複核的誤報。 完整分析 最終增量分析 |
| 版本與 DLL 載入 | 兩支 EXE 的檔案版本與產品版本皆是 0.1.1，PE 均保留 `0x0A00` 相依載入旗標。TagLib 採靜態連結。 CLI PE GUI PE |
| MSI 與 Portable | 三語分別通過 ICE，嵌入語言轉換後再通過 ICE。MSI 管理解包回傳 0，105 個相對路徑及檔案 SHA-256 與 Portable 一致。已核對桌面捷徑兩種功能選擇與完成按鈕條件。MSI 與 GUI 為未簽章候選版。 封裝驗證 |
| 解壓後的 Portable | 使用只含 Windows 系統目錄的 PATH，再次通過完整中繼資料測試矩陣。 獨立測試日誌 |

本機候選目錄為 `out/FLAC-Studio-0.1.1-metadata/`，清理後其 SHA-256 清單與建置清單封存於 `out/v0.1.1-formal-evidence/cleanup-history/FLAC-Studio-0.1.1-metadata/`。已重算並逐檔核對清單內 8 個封裝的 SHA-256。MSI 完整安裝交易留待隔離環境人工驗收。正式發布仍暫停，待使用者以 foobar2000 複驗實際來源。 SHA-256 清單

### 第四階段安全與程式品質驗收

建置及封裝來源為 `71d7ce13e115a4ba8edded360817f9586656d6b4`。審查確認並修復 1 項 P1、10 項 P2 及 2 項低風險問題。各項證據、修復提交、依賴盤點及待驗收事項見 [第四階段安全審查](SECURITY_REVIEW.md)。

| 驗收項目 | 結果 |
| --- | --- |
| 乾淨 Windows x64 Release | CTest 8/8 通過，21.56 秒。包含 WAV、FLAC、AIFF、AIFF-C、PCM、異常輸入、批次取消、重試、輸出失敗，以及 GUI 三語、深淺色與 100% 至 200% 的四組縮放。 Release 日誌 |
| MSVC 靜態分析與 ASan | C6297、C6262 已修正並用 `/analyze` 確認。初次分析的四則 GUI 測試 C6011 經複核為測試斷言造成的誤報。ASan 的 CTest 8/8 通過，61.28 秒。 靜態分析 ASan 日誌 |
| Portable CLI | 在解壓目錄及僅含 Windows 系統目錄的 PATH 下，AIFF → FLAC 和 PCM 驗證通過。 封裝證據 |
| MSI ICE 與有效載荷 | 三語個別 MSI 與合併後的 MSI 都通過 ICE。Windows Installer 管理解包回傳 0。和 Portable 比對 103 個相對路徑與 SHA-256，全部一致。MSI 與兩支應用程式均未簽章。 封裝日誌 |
| 待人工驗收 | 使用者已驗收前一凍結候選版的安裝及解除安裝。本次重建的 MSI 尚需隔離環境驗收自訂位置 ACL、安裝與移除、升級、修復、交易回復和完成後啟動權杖。 [驗收範圍](SECURITY_REVIEW.md#已知限制與待人工驗收) |

本機候選目錄為 `out/FLAC-Studio-0.1.1-stage4/`，包含 MSI、Portable ZIP、原始碼 ZIP 與對應第三方來源。六個封裝檔均已核對 SHA-256 清單。原始碼 ZIP 按實際建置提交封存，後續加入工作樹的驗收紀錄見本文件與安全審查。第五階段待使用者確認。

### 功能完善第一階段

- Windows x64 Release 使用 C++23、Qt Widgets 6.12.1、MSVC 19.52.37029、CMake 4.5.0、Ninja 1.13.2 與 libFLAC 1.5.0。
- 依賴、核心音訊與 CLI 回歸共 3 項通過。GUI 回歸 4 項通過，涵蓋 100%、125%、150%、200% 有效 Qt 縮放、三語、深淺色、六個頁籤及離線授權。
- 在 Windows Qt Widgets 拖入 Unicode WAV、排序後移除指定檔案、轉檔中切換語言並核對輸出檔大小與 PCM 比對結果。重啟視窗後核對欄位顯示與寬度。九張實際 GUI 截圖包含三語各自的空白、已加入及轉檔中狀態，存於本機 `out/freeze-gui/`。
- 排版參考 Windows 與 Fluent 的控制項層級，空白清單採置中提示，批次進度以每個工作項目的實際階段計算。 [Windows App Design](https://learn.microsoft.com/windows/apps/design/) [Fluent 2](https://fluent2.microsoft.design/) [Unity Empty States](https://www.foundations.unity.com/patterns/empty-states) [HandBrake Queue](https://handbrake.fr/docs/en/1.7.0/advanced/queue.html)

### 功能完善第二階段

- Windows x64 Release 建置及 8 項 CTest 通過。AIFF 獨立測試包含 30 組位元深度與取樣率、1–3 聲道、交錯聲道訊號、四種轉檔方向、AIFF-C 兩種端序、非零 SSND 位移、跨容器標籤、遞迴批次與壓縮比較。
- 核對 8／16／20／24／32 位元及 44.1／48／88.2／96／176.4／192 kHz 的 PCM MD5、SHA-256 與實際樣本。涵蓋 Unicode 與超過 260 字元的來源路徑。截斷、超限區塊、無效位移、負數或非整數取樣率、損毀版本、浮點及未知聲道配置會拒絕。模擬超過 32 位元容器上限的來源宣告，確認在寫入 PCM 前回報錯誤。取消時驗證來源位元組、未提交成品與暫存清理。
- 以獨立測試工具 SoundFile 0.14.0／libsndfile 1.2.2 完成 18 次逐樣本交叉比對，包含獨立產生的 AIFF 與 AIFF-C、現有 CC0 鋼琴錄音及 67,737,644 位元組的重複錄音。大檔 WAV → AIFF → FLAC 的兩次輸出 SHA-256 都是 `2b1d4a2090c4ce234d5c7e4434c7761b3b8948a49f763756db766d57f75cf017`（PCM）。工具及證據位於忽略的本機 `out/freeze-oracle/`。
- AIFF 採原規格的單聲道、立體聲、左／右／中三聲道。跨格式保留可對應的 ASCII 文字欄位。其他中繼資料與聲道配置的處理方式見 README。 [AIFF 1.3](https://mmsp.ece.mcgill.ca/Documents/AudioFormats/AIFF/Docs/AIFF-1.3.pdf) [AIFF-C](https://mmsp.ece.mcgill.ca/Documents/AudioFormats/AIFF/Docs/AIFF-C.9.26.91.pdf) [RFC 9639](https://www.rfc-editor.org/rfc/rfc9639.html)

### 功能完善第三階段

- 保留 0.1.1 產品版本、每部電腦安裝、預設資料夾、UpgradeCode 與同版本保護。每次建立套件都產生新 ProductCode 與 PackageCode。桌面捷徑由 MSI 元件交易管理，捷徑目標和工作目錄使用選定的安裝資料夾。升級預設採 MSI 登記的安裝位置與登錄中的桌面選項。
- 完成畫面使用 WiX Util 7.0.0 的 `WixUnelevatedShellExec`。核取方塊預設未勾選，動作只由成功完成畫面的按鈕觸發。Windows 桌面殼層無法受理時，保留 MSI 的安裝結果與詳細日誌。 [WiX 啟動動作](https://docs.firegiant.com/wix/tools/wixext/util/)
- 目前 Windows 已有 v0.1.1。為驗證精靈的升級路徑，在保留既有安裝的情況下，使用獨立的 0.1.2 測試套件走到安裝確認並取消。正式候選套件維持 0.1.1。Windows Installer 成本計算驗證選項開啟與關閉都保留主程式，只有開啟時排定桌面捷徑功能，且解析至共用桌面。此項為安裝計畫驗證。
- 以英語及同一測試套件的 `:1028`、`:1041` 開啟精靈並核對選項文案、預設勾選與取消。英語取消勾選後從確認頁返回，選擇維持未勾選。日本語接受了含繁中、日文及空格的自訂路徑，取消後未建立資料夾。三語均回傳 1602，記錄於本機 `out/freeze-msi-prototype/`。

#### 第三階段待人工驗收

請在可還原的 Windows 11 x64 測試環境執行以下安裝交易，並保留 MSI 詳細日誌。

1. 全新安裝兩次，第一次保留桌面選項，第二次取消。在兩次測試中分別勾選及保留未勾選的完成後啟動選項。至少一次用含中文、日文及空格的資料夾。核對共用桌面與開始功能表捷徑、捷徑目標與工作目錄、安裝圖示，以及「工作管理員 → 詳細資料」的 `FLACStudio.exe` 提高權限狀態。
2. 安裝 v0.1.0 到自訂目錄，再升級至此候選版，核對自訂目錄及降級保護。測試已有桌面選項的後續升級時，使用較高版本的獨立測試套件，分別確認保留兩種選擇。
3. 分別測試含捷徑與無捷徑的修復和解除安裝。在測試目錄與桌面放置自建測試檔或其他名稱的捷徑，確認解除安裝後仍在。
4. 以 `/qn` 測試預設及 `STUDIO_DESKTOP_SHORTCUT=0`，確認 GUI 維持未啟動。以測試轉換在安裝交易中注入失敗，確認回復舊版及既有使用者資料。

### 先前 v0.1.1 候選版

原始基準為 `cd2bec5259749d4a8b4f1e0cca2d875c1b399968`。v0.1.0 的驗收記錄保留於 [歷史文件](docs/VALIDATION.md)。

### 來源與建置

- Windows 11 x64、C++23、MSVC 19.52.37029.0、CMake + Ninja、Qt 6.12.1 和 libFLAC 1.5.0。沿用既有 Qt SDK、LinguistTools 和官方 FLAC 原始碼。
- Qt Linguist 編譯三份應用程式翻譯，內嵌 Qt Base 繁體中文與日文標準對話方塊翻譯。編譯設定會拒絕未完成的應用程式翻譯。
- 「關於 FLAC Studio」在 Windows 讀回程式、Qt/libFLAC 版本、編譯器、架構及當次建置的 Git 提交。未設定專案網址，待正式建立遠端倉庫再加入。
- 「說明 → 授權資訊」以 Qt Resource 提供 45 個項目及 50 份授權檔引用。清冊、版本歸屬與對應原始碼參見 [第三方元件與授權](THIRD_PARTY_NOTICES.md)。

### 測試

| 項目 | 結果 |
| --- | --- |
| CTest | 7 項全數通過。包含原有依賴、核心音訊及 CLI 測試，以及四個 Windows GUI 縮放測試。 |
| 轉檔與無損驗證 | WAV → FLAC、FLAC → WAV 和 FLAC → FLAC 通過，使用逐樣本比對及 PCM MD5/SHA-256。核心既有覆寫拒絕、取消清理及中繼資料測試一併通過。 |
| GUI 即時切換 | 開始轉檔或驗證後切換語言，作業正常完成；佇列、轉檔狀態、指定路徑、編碼等級和驗證結果保留。使用獨立偏好設定測試儲存及重新開啟。 |
| GUI 版面、主題與 DPI | 使用 Windows Qt Widgets 測試三語 × 淺色和深色 × 100%、125%、150%、200% 有效 Qt 縮放。檢查最小尺寸的六個頁籤、按鈕、折行標籤、下拉選單、關於程式和授權對話方塊。 |
| 系統語言 | 在目前 Windows 顯示語言環境實測 `auto`。額外以繁中、日文、英文、德文和簡體中文標籤驗證映射與英文備援。 |
| CLI 相容性 | 三語說明、無效語言選項、原有 exit code，及外部路徑帶 `%1` 時各語言的相同錯誤 JSON。 |
| 離線授權 | 三語的每個授權項目都逐一切換，並比對視窗顯示的授權全文與 Qt Resource。Qt 標準對話方塊翻譯也納入測試。 |

最終成品的免安裝 ZIP、MSI、實際 GUI 截圖、雜湊與未驗收範圍見本機候選版資料夾內的驗收報告。

### MSI 安裝精靈修正

應用程式和既有 Portable ZIP 沿用提交 `4ee8ee7b4be7e559ce52bae77b48b2222957dc2a` 的有效載荷。重建 MSI 時，安裝精靈與原始碼 ZIP 對應修正後的提交。

- 在 Windows 以 WiX 7.0.0 編譯 `WixUI_InstallDir`。同一 MSI 的英文、繁體中文 `TRANSFORMS=:1028` 及日文 `TRANSFORMS=:1041` 均已實際開啟精靈。項目同意前停用下一步，勾選後可前進。
- 已在精靈讀回預設的 `C:\Program Files\FLAC Studio\`。瀏覽至 D 槽、含中文、日文及空格的路徑後可進入安裝確認。輸入含 `|` 的路徑會觸發 Windows Installer 1324 錯誤。安裝確認前取消並讀回 1602，沒有建立測試安裝資料夾。
- 回歸 CTest 7/7 通過。MSI 預設英文。繁中與日文使用內嵌轉換，Windows Installer 的正式開啟方式沒有自動依 Windows 顯示語言選擇此類轉換的設定。 [Microsoft MSI 本地化](https://learn.microsoft.com/windows/win32/msi/localizing-the-language-displayed-by-dialogs) [內嵌轉換](https://learn.microsoft.com/windows/win32/msi/transforms)

#### 管理員與高 DPI 人工驗收

以下流程請在可還原的測試環境，以系統管理員身分執行。使用測試專用路徑，並保留所選語言的原始 MSI 供維護使用。

1. 全新安裝時依序走完歡迎、授權、位置、確認、進度及完成。選擇其他磁碟機上含中文、日文和空格的資料夾，核對安裝位置、開始功能表啟動、Windows「已安裝的應用程式」的圖示與版本。
2. 解除安裝測試套件，再以 `msiexec.exe /i "<v0.1.0 MSI>" "INSTALLFOLDER=D:\FLAC Studio 測試 日本語" /qn /norestart /l*v v010.log` 安裝舊版。開啟新版 MSI，核對預設採用舊版的路徑，完成後只應剩新版登記。以相同方式驗證英文、繁中與日文套件對舊版的偵測。
3. 重新開啟同一份新版 MSI，選「修復」並確認程式及捷徑仍可啟動。可先在測試專用安裝資料夾建立一個 MSI 未管理的 `保留.wav` 測試檔，解除安裝後核對該檔與使用者輸出資料夾仍在。
4. 執行 `msiexec.exe /i "<新版 MSI>" /qn /norestart /l*v install.log`，完成後執行 `msiexec.exe /x "<新版 MSI>" /qn /norestart /l*v uninstall.log`。核對退出碼、安裝登記、捷徑與測試檔。
5. 若要驗證安裝交易中的失敗回復，從測試快照啟用詳細日誌，在獨立驗收副本用測試轉換於 `InstallFiles` 後注入失敗。核對 Windows Installer 記錄 Rollback，並驗證舊版、其安裝位置和測試檔均可讀取。安裝前取消與安裝交易開始後的回復各自記錄。
6. 在 Windows 設定將測試螢幕縮放改為 125%、150%、200% 後重新開啟三語精靈。檢查歡迎、授權、目標資料夾及確認畫面，尤其是發行者資訊、按鈕、可捲動授權全文與橫幅。測試結束後還原縮放。
