# FLAC Studio v0.1.2 驗收

## v0.1.2 正式發布驗收

程式、依賴釘選、建置與封裝輸入均與原建置一致。公開原始碼 ZIP 對應 `v0.1.2` 標籤，套件保留當時的建置識別碼。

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

## v0.1.1 正式發布驗收

GitHub 上的 `v0.1.1` 標籤指向 `ecb2451e175936e4890774a6d3f4f60aba9a564a`。MSI、Portable 與第三方原始碼沿用已驗收的檔案。經由公開下載網址重新取得的九個附件均核對檔案大小和 SHA-256。公開目錄樹、原始碼附件和 GitHub 自動產生的 ZIP 皆核對 136 個檔案。 [正式發布](https://github.com/Kaido-MSVC/FLAC-Studio/releases/tag/v0.1.1)

維護者以 foobar2000 比對實際轉檔，確認標籤正常保留。維護者也以最新候選 MSI 確認安裝、解除安裝及降版警告均正常。跨容器中繼資料完整性缺失的發布阻擋項目已解除。

正式 MSI 與 Portable ZIP 逐位元組沿用已驗收的中繼資料候選檔案。其內建的建置提交為 `7884e7860af4627652c5b550c9df1ef0c2aee8bf`。公開原始碼 ZIP 對應 `v0.1.1` 標籤，程式、依賴釘選、建置與封裝輸入均與該候選提交一致。公開快照更新發布文件並排除本機需求文件與歷史，套件保留當時的建置文件與建置識別碼。

乾淨 Release 及 AddressSanitizer 各通過 9/9 CTest。三語及合併後的 MSI 已通過 ICE，MSI 與 Portable 逐檔核對 105 個項目一致。Portable 在只含 Windows 系統目錄的 PATH 下完成獨立中繼資料矩陣。MSI 與兩支應用程式均未簽章。 [正式附件](https://github.com/Kaido-MSVC/FLAC-Studio/releases/tag/v0.1.1)

MSI 升級、修復、交易回復、靜默安裝、完成後啟動權杖，以及 UNC、非 NTFS 和完整隔離模糊測試，仍待驗收。

## 第四階段追加：中繼資料完整性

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

上述結果為正式發布沿用的中繼資料候選版驗收證據。完整執行日誌由維護者保存。

## 第四階段安全與程式品質驗收

建置及封裝來源為 `71d7ce13e115a4ba8edded360817f9586656d6b4`。審查確認並修復 1 項 P1、10 項 P2 及 2 項低風險問題。各項證據、修復提交、依賴盤點及待驗收事項見 [第四階段安全審查](SECURITY_REVIEW.md)。

| 驗收項目 | 結果 |
| --- | --- |
| 乾淨 Windows x64 Release | CTest 8/8 通過，21.56 秒。包含 WAV、FLAC、AIFF、AIFF-C、PCM、異常輸入、批次取消、重試、輸出失敗，以及 GUI 三語、深淺色與 100% 至 200% 的四組縮放。 Release 日誌 |
| MSVC 靜態分析與 ASan | C6297、C6262 已修正並用 `/analyze` 確認。初次分析的四則 GUI 測試 C6011 經複核為測試斷言造成的誤報。ASan 的 CTest 8/8 通過，61.28 秒。 靜態分析 ASan 日誌 |
| Portable CLI | 在解壓目錄及僅含 Windows 系統目錄的 PATH 下，AIFF → FLAC 和 PCM 驗證通過。 封裝證據 |
| MSI ICE 與有效載荷 | 三語個別 MSI 與合併後的 MSI 都通過 ICE。Windows Installer 管理解包回傳 0。和 Portable 比對 103 個相對路徑與 SHA-256，全部一致。MSI 與兩支應用程式均未簽章。 封裝日誌 |
| 待人工驗收 | 使用者已驗收前一凍結候選版的安裝及解除安裝。本次重建的 MSI 尚需隔離環境驗收自訂位置 ACL、安裝與移除、升級、修復、交易回復和完成後啟動權杖。 [驗收範圍](SECURITY_REVIEW.md#已知限制與待人工驗收) |

第四階段舊候選套件及其證據由維護者保存。正式發布沿用追加中繼資料修復後的 MSI 與 Portable。

## 功能完善第一階段

- Windows x64 Release 使用 C++23、Qt Widgets 6.12.1、MSVC 19.52.37029、CMake 4.5.0、Ninja 1.13.2 與 libFLAC 1.5.0。
- 依賴、核心音訊與 CLI 回歸共 3 項通過。GUI 回歸 4 項通過，涵蓋 100%、125%、150%、200% 有效 Qt 縮放、三語、深淺色、六個頁籤及離線授權。
- 在 Windows Qt Widgets 拖入 Unicode WAV、排序後移除指定檔案、轉檔中切換語言並核對輸出檔大小與 PCM 比對結果。重啟視窗後核對欄位顯示與寬度。九張實際 GUI 截圖包含三語各自的空白、已加入及轉檔中狀態，存於本機 `out/freeze-gui/`。
- 排版參考 Windows 與 Fluent 的控制項層級，空白清單採置中提示，批次進度以每個工作項目的實際階段計算。 [Windows App Design](https://learn.microsoft.com/windows/apps/design/) [Fluent 2](https://fluent2.microsoft.design/) [Unity Empty States](https://www.foundations.unity.com/patterns/empty-states) [HandBrake Queue](https://handbrake.fr/docs/en/1.7.0/advanced/queue.html)

## 功能完善第二階段

- Windows x64 Release 建置及 8 項 CTest 通過。AIFF 獨立測試包含 30 組位元深度與取樣率、1–3 聲道、交錯聲道訊號、四種轉檔方向、AIFF-C 兩種端序、非零 SSND 位移、跨容器標籤、遞迴批次與壓縮比較。
- 核對 8／16／20／24／32 位元及 44.1／48／88.2／96／176.4／192 kHz 的 PCM MD5、SHA-256 與實際樣本。涵蓋 Unicode 與超過 260 字元的來源路徑。截斷、超限區塊、無效位移、負數或非整數取樣率、損毀版本、浮點及未知聲道配置會拒絕。模擬超過 32 位元容器上限的來源宣告，確認在寫入 PCM 前回報錯誤。取消時驗證來源位元組、未提交成品與暫存清理。
- 以獨立測試工具 SoundFile 0.14.0／libsndfile 1.2.2 完成 18 次逐樣本交叉比對，包含獨立產生的 AIFF 與 AIFF-C、現有 CC0 鋼琴錄音及 67,737,644 位元組的重複錄音。大檔 WAV → AIFF → FLAC 的兩次輸出 SHA-256 都是 `2b1d4a2090c4ce234d5c7e4434c7761b3b8948a49f763756db766d57f75cf017`（PCM）。工具及證據位於忽略的本機 `out/freeze-oracle/`。
- AIFF 採原規格的單聲道、立體聲、左／右／中三聲道。跨格式保留可對應的 ASCII 文字欄位。其他中繼資料與聲道配置的處理方式見 README。 [AIFF 1.3](https://mmsp.ece.mcgill.ca/Documents/AudioFormats/AIFF/Docs/AIFF-1.3.pdf) [AIFF-C](https://mmsp.ece.mcgill.ca/Documents/AudioFormats/AIFF/Docs/AIFF-C.9.26.91.pdf) [RFC 9639](https://www.rfc-editor.org/rfc/rfc9639.html)

## 功能完善第三階段

- 保留 0.1.1 產品版本、每部電腦安裝、預設資料夾、UpgradeCode 與同版本保護。每次建立套件都產生新 ProductCode 與 PackageCode。桌面捷徑由 MSI 元件交易管理，捷徑目標和工作目錄使用選定的安裝資料夾。升級預設採 MSI 登記的安裝位置與登錄中的桌面選項。
- 完成畫面使用 WiX Util 7.0.0 的 `WixUnelevatedShellExec`。核取方塊預設未勾選，動作只由成功完成畫面的按鈕觸發。Windows 桌面殼層無法受理時，保留 MSI 的安裝結果與詳細日誌。 [WiX 啟動動作](https://docs.firegiant.com/wix/tools/wixext/util/)
- 目前 Windows 已有 v0.1.1。為驗證精靈的升級路徑，在保留既有安裝的情況下，使用獨立的 0.1.2 測試套件走到安裝確認並取消。正式候選套件維持 0.1.1。Windows Installer 成本計算驗證選項開啟與關閉都保留主程式，只有開啟時排定桌面捷徑功能，且解析至共用桌面。此項為安裝計畫驗證。
- 以英語及同一測試套件的 `:1028`、`:1041` 開啟精靈並核對選項文案、預設勾選與取消。英語取消勾選後從確認頁返回，選擇維持未勾選。日本語接受了含繁中、日文及空格的自訂路徑，取消後未建立資料夾。三語均回傳 1602，記錄於本機 `out/freeze-msi-prototype/`。

### 第三階段待人工驗收

請在可還原的 Windows 11 x64 測試環境執行以下安裝交易，並保留 MSI 詳細日誌。

1. 全新安裝兩次，第一次保留桌面選項，第二次取消。在兩次測試中分別勾選及保留未勾選的完成後啟動選項。至少一次用含中文、日文及空格的資料夾。核對共用桌面與開始功能表捷徑、捷徑目標與工作目錄、安裝圖示，以及「工作管理員 → 詳細資料」的 `FLACStudio.exe` 提高權限狀態。
2. 安裝 v0.1.0 到自訂目錄，再升級至此候選版，核對自訂目錄及降級保護。測試已有桌面選項的後續升級時，使用較高版本的獨立測試套件，分別確認保留兩種選擇。
3. 分別測試含捷徑與無捷徑的修復和解除安裝。在測試目錄與桌面放置自建測試檔或其他名稱的捷徑，確認解除安裝後仍在。
4. 以 `/qn` 測試預設及 `STUDIO_DESKTOP_SHORTCUT=0`，確認 GUI 維持未啟動。以測試轉換在安裝交易中注入失敗，確認回復舊版及既有使用者資料。

## 先前 v0.1.1 候選版

原始基準為 `cd2bec5259749d4a8b4f1e0cca2d875c1b399968`。v0.1.0 的驗收記錄保留於 [歷史文件](docs/VALIDATION.md)。

## 來源與建置

- Windows 11 x64、C++23、MSVC 19.52.37029.0、CMake + Ninja、Qt 6.12.1 和 libFLAC 1.5.0。沿用既有 Qt SDK、LinguistTools 和官方 FLAC 原始碼。
- Qt Linguist 編譯三份應用程式翻譯，內嵌 Qt Base 繁體中文與日文標準對話方塊翻譯。編譯設定會拒絕未完成的應用程式翻譯。
- 「關於 FLAC Studio」在 Windows 讀回程式、Qt/libFLAC 版本、編譯器、架構及當次建置的 Git 提交。
- 「說明 → 授權資訊」以 Qt Resource 提供 45 個項目及 50 份授權檔引用。清冊、版本歸屬與對應原始碼參見 [第三方元件與授權](THIRD_PARTY_NOTICES.md)。

## 測試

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

## MSI 安裝精靈修正

應用程式和既有 Portable ZIP 沿用提交 `4ee8ee7b4be7e559ce52bae77b48b2222957dc2a` 的有效載荷。重建 MSI 時，安裝精靈與原始碼 ZIP 對應修正後的提交。

- 在 Windows 以 WiX 7.0.0 編譯 `WixUI_InstallDir`。同一 MSI 的英文、繁體中文 `TRANSFORMS=:1028` 及日文 `TRANSFORMS=:1041` 均已實際開啟精靈。項目同意前停用下一步，勾選後可前進。
- 已在精靈讀回預設的 `C:\Program Files\FLAC Studio\`。瀏覽至 D 槽、含中文、日文及空格的路徑後可進入安裝確認。輸入含 `|` 的路徑會觸發 Windows Installer 1324 錯誤。安裝確認前取消並讀回 1602，沒有建立測試安裝資料夾。
- 回歸 CTest 7/7 通過。MSI 預設英文。繁中與日文使用內嵌轉換，Windows Installer 的正式開啟方式沒有自動依 Windows 顯示語言選擇此類轉換的設定。 [Microsoft MSI 本地化](https://learn.microsoft.com/windows/win32/msi/localizing-the-language-displayed-by-dialogs) [內嵌轉換](https://learn.microsoft.com/windows/win32/msi/transforms)

### 管理員與高 DPI 人工驗收

以下流程請在可還原的測試環境，以系統管理員身分執行。使用測試專用路徑，並保留所選語言的原始 MSI 供維護使用。

1. 全新安裝時依序走完歡迎、授權、位置、確認、進度及完成。選擇其他磁碟機上含中文、日文和空格的資料夾，核對安裝位置、開始功能表啟動、Windows「已安裝的應用程式」的圖示與版本。
2. 解除安裝測試套件，再以 `msiexec.exe /i "<v0.1.0 MSI>" "INSTALLFOLDER=%TEMP%\FLAC Studio 測試 日本語" /qn /norestart /l*v v010.log` 安裝舊版。開啟新版 MSI，核對預設採用舊版的路徑，完成後只應剩新版登記。以相同方式驗證英文、繁中與日文套件對舊版的偵測。
3. 重新開啟同一份新版 MSI，選「修復」並確認程式及捷徑仍可啟動。可先在測試專用安裝資料夾建立一個 MSI 未管理的 `保留.wav` 測試檔，解除安裝後核對該檔與使用者輸出資料夾仍在。
4. 執行 `msiexec.exe /i "<新版 MSI>" /qn /norestart /l*v install.log`，完成後執行 `msiexec.exe /x "<新版 MSI>" /qn /norestart /l*v uninstall.log`。核對退出碼、安裝登記、捷徑與測試檔。
5. 若要驗證安裝交易中的失敗回復，從測試快照啟用詳細日誌，在獨立驗收副本用測試轉換於 `InstallFiles` 後注入失敗。核對 Windows Installer 記錄 Rollback，並驗證舊版、其安裝位置和測試檔均可讀取。安裝前取消與安裝交易開始後的回復各自記錄。
6. 在 Windows 設定將測試螢幕縮放改為 125%、150%、200% 後重新開啟三語精靈。檢查歡迎、授權、目標資料夾及確認畫面，尤其是發行者資訊、按鈕、可捲動授權全文與橫幅。測試結束後還原縮放。
