# FLAC Studio v0.1.1 第四階段安全與品質審查

## 第四階段追加：中繼資料完整性

| 編號／等級 | 確認的影響與處置 |
| --- | --- |
| S4-14／P1 | 使用者以 foobar2000 確認 WAV 轉 FLAC 曾發生演出者問號、`é` 變為 `e`、專輯等欄位與 1200×1200 JPEG 封面遺失。先前的 FLAC 轉 WAV／AIFF 也會遺失標籤。舊程式只讀寫四種 ASCII 原生欄位，未讀取 WAV／AIFF 的 ID3，跨容器也不寫入 FLAC PICTURE。修復後以 ID3v2、Vorbis Comment 與 PICTURE 轉換，並針對不可表達的資訊回報警告。維護者已用 foobar2000 複驗實際轉檔，標籤正常保留。 |

- RIFF／FORM 的外層長度、填補位元組、資料邊界與音訊聲道驗證沿用原有守衛。原生文字、ID3 frame、FLAC 的長度欄位與計數在配置和讀取前核對剩餘範圍。結構超出容器時拒絕輸入。位於有效 WAV／AIFF 區塊內的損毀標籤會略過並警告。有問題的 FLAC Comment／PICTURE 結構或 UTF-8 會明確拒絕。
- WAV／AIFF 累計讀取的中繼資料為 32 MiB，每份 ID3 或 INFO 最多檢查 4,096 個項目，轉換模型最多 4,096 筆文字與 64 張圖。單一 ID3 文字 frame 和原生文字欄位上限約 128 KiB，ID3 圖片 frame 以 24 位元長度為上限，Vorbis 跨容器文字值另限 131,072 個 UTF-16 碼元。FLAC 既有的 32 MiB 與 1,024 區塊守衛保留，Comment 與 PICTURE 各受 24 位元區塊長度和 4,096 筆 Comment 上限約束。達到上限會警告或拒絕。批次規劃將每檔基礎記憶體估算由 176 MiB 提高至 224 MiB，再加上音訊編碼工作緩衝區。
- ID3 依 frame 的明確編碼與 BOM 驗證 UTF-8、UTF-16 與 ISO-8859-1。RIFF INFO 依 CSET 宣告或格式規定的 ISO-8859-1 預設值處理。AIFF 原生文字按 ASCII 處理。從來源讀到的 Unicode 保留原字元及組合順序。ID3 的結構及圖片欄位經長度檢查後才交給 TagLib，不開啟附圖中的路徑或 URL。JPEG／PNG 尺寸只從有界標頭取得，沒有把影像內容交給解碼器。受損的影像資料如有完整可驗證的封裝欄位，仍可作為原始位元組保存。
- 來源與輸出沿用持有控制代碼的讀取、同目錄暫存、PCM 比對與禁止覆寫提交。中繼資料中的聲道遮罩保留欄位只能由音訊核心設定。合成損毀樣本逐一核對來源 SHA-256 與輸出交易結果。 [獨立回歸](tests/metadata.py) [驗收記錄](VERIFICATION.md)
- TagLib 2.3.2 靜態連結，來源採 MPL-1.1。utfcpp 4.2.0 採 BSL-1.0，使用上游固定提交。兩個來源封存均驗證 SHA-256，與執行檔分開保留對應原始碼及授權。TagLib WAV／AIFF 檔案編輯、其他可選格式及 zlib 未啟用。CVE-2023-47466 影響 TagLib 2.0 以前的 WAV 寫入。兩個固定提交的 OSV 查詢各回傳零筆，結果受資料庫涵蓋率限制。 [TagLib 2.3.2](https://github.com/taglib/taglib/releases/tag/v2.3.2) [NVD](https://nvd.nist.gov/vuln/detail/CVE-2023-47466) [第三方元件與授權](THIRD_PARTY_NOTICES.md)

### 中繼資料保留範圍與限制

| 類型 | 行為與限制 |
| --- | --- |
| 跨容器文字與重複值 | 標準欄位使用對應的 Vorbis 名稱及 ID3 frame。自訂文字使用 TXXX。可安全成對的 `TRACKTOTAL`／`DISCTOTAL` 別名會轉為 ID3 `TRCK`／`TPOS` 的總數，讀回 FLAC 時用 `TOTALTRACKS`／`TOTALDISCS`。早期 ID3 年份、日月與時間可合併成日期。未能合併的值保留在 `ID3V2:TDAT`／`ID3V2:TIME`。跨格式可能改變欄位拼法、框架順序及標籤序列化。 |
| 未知編碼、異常欄位 | 未標示的 RIFF 字元集使用規格預設值。若來源軟體使用其他未標示的位元組，只有合法的預設字元可按規格解讀。無效或不支援的編碼會警告。Vorbis 欄位名限 libFLAC 1.5.0 支援的 ASCII 範圍，長度最多 1,024 字元。含 NUL 的 Vorbis 值無法無歧義地映射至 ID3 文字，跨容器會警告。 |
| ID3 框架 | 保留已對應的標準文字、TXXX、COMM 文字、MusicBrainz UFID、APIC／支援的 ID3v2.2 PIC。其餘 UFID、歌詞、評分、播放次數、網址框架、章節、私有／一般封裝資料、RVA2、非對應框架、加密、壓縮和帶分組的框架會警告。COMM 的語言與描述無法直接映射，文字保留並警告。 |
| RIFF／AIFF 專屬資料 | 未對應的 INFO 欄位、CSET 的區域資訊、BWF `bext`、iXML、XMP、cue／smpl、AIFF `MARK`／`INST`／`APPL` 及 COMT 的時間與標記關聯會警告。原生區塊與 ID3 若有同值，按可比對值的次數合併。衝突的原生值保留為獨立文字標籤，輸出使用標準欄位的 ID3 值。AIFF-C 僅輸入，支援既有 `NONE` 與 `sowt`。 |
| FLAC 專屬區塊 | CUESHEET、APPLICATION 只在 FLAC 重新壓縮時保留，跨容器會警告。未知區塊會警告。索引、填補、STREAMINFO 及 encoder vendor 可能依輸出重新產生。 |
| 封面及其他圖片 | 圖片類型、MIME、描述與未改動的資料可往返。ID3 無 FLAC 圖片尺寸、色彩深度與色盤大小欄位，寫入 ID3 時會警告。讀回 FLAC 可從常見 JPEG／PNG 標頭重新取得部分值，其他值以 0 表示未知。同描述的多張 APIC 都寫入，可能被部分 ID3 讀取工具合併。超過目的格式上限、型別不受支援或欄位格式損毀時會警告。 |

## 原第四階段安全與品質審查

功能凍結基準為 `af5f0c6471dfd75422a094fdd8bb8e006f6d99f6`。主要修復提交為 `15be3d9a3defab4c85d5951a35c2184d0da4fda8`。靜態分析後的修正及候選套件建置來源為 `71d7ce13e115a4ba8edded360817f9586656d6b4`。本機 Git 實際存在，開始時已追蹤的檔案與凍結基準一致，唯一未追蹤的是原有需求文件。修改前後核對該文件 SHA-256 均為 `d7c6c736f6a44aa41f02913d021b031b4bc9387c5f409c832d6743f1a19d36a6`。

## 審查方法與範圍

採標準審查深度，涵蓋 Windows 11 x64 的 GUI、CLI、檔案系統和每部電腦安裝。以凍結提交定位原始路徑，逐項追蹤輸入來源、解析界線、錯誤處理、資源生命週期及最後寫入。檔案、音訊與安裝相關程式碼已複核，再以受控的既有與新增測試確認正常行為。既有階段驗收是比對基準，本次以新證據判定修復結果。需要特定權限、網路或檔案系統才能確認的事項列於待驗收。

| 審查面向 | 檢查重點 |
| --- | --- |
| 音訊與中繼資料 | WAV、AIFF、AIFF-C 區塊界線、端序、位深、取樣率、聲道、樣本數、串流讀取和 PCM 比對。FLAC 檢查中繼資料大小、回呼錯誤、終止狀態、編碼參數、寫入和驗證。封面區塊由程式作為中繼資料處理，音訊預覽流程沒有將封面交給影像解碼器。 |
| 檔案及提交 | Unicode、長路徑、保留名稱、重新解析點、路徑重用、同名檔案、硬連結、獨占暫存建立與無覆寫提交。查核轉檔、報告和設定檔共用輸出程式。 |
| 執行緒、資源與介面 | 檢查 GUI 事件排程、工作取消／重試、解碼器資源、批次累積診斷、設定檔 I/O、CLI 文字輸出與錯誤回傳。檢查操作日誌和報告所含路徑，匯出報告的檔名和目錄資訊屬使用者資料。 |
| 封裝與平台 | 檢查 WiX 安裝範圍、安裝選項、交易、捷徑、完成後啟動動作、實際 DLL 與 Qt 外掛清單、簽章、套件與來源的 SHA-256。檢查 Release PE 及 CMake 設定。 |

### 第三方依賴與資料來源

| 元件 | 實際版本與可達性判定 |
| --- | --- |
| Qt Base／Widgets、Windows 平台與樣式外掛 | SDK 和套件五支 Qt DLL 均為 6.12.1.0，Qt Base 來源為 `5af1a37e31a869cd6eb8a73d82e2c71a450e6634`。Qt Translations 6.12.1 隨程式內嵌。Qt 公告將 CVE-2026-105924 的 CBOR 轉換問題及 CVE-2026-116337 的 HTTP 問題列為 6.12.1 已修正。本程式使用 JSON 設定，封裝清單沒有 Qt Network、Qt SVG、Qt Multimedia、Qt 5Compat 或 Qt WebSockets 模組。固定提交的 OSV 查詢回傳零筆。 [Qt 版本公告](https://www.qt.io/blog/qt-6.12.1-released) [Qt 公告清單](https://wiki.qt.io/List_of_known_vulnerabilities_in_Qt_products) [CVE-2026-116337](https://www.qt.io/blog/security-issue-cve-2026-116337) |
| Qt 內嵌來源與資料 | 原廠 SPDX 清冊確認 libpng 1.6.59、FreeType 2.15.0、HarfBuzz 15.1.0、PCRE2 10.49、zlib 1.4。完整下游清冊也包含 D3D12／Vulkan、Unicode、字型與加密雜湊等來源。libpng 的 GHSA-qvg3-h654-xq3j 於 1.6.59 修正。按上述版本查詢 OSV 的 OSS-Fuzz 記錄回傳零筆。這些結果受資料庫涵蓋範圍限制。 [完整內嵌清冊](licenses/catalog.json) [libpng 公告](https://github.com/pnggroup/libpng/security/advisories/GHSA-qvg3-h654-xq3j) [PCRE2 版本紀錄](https://github.com/PCRE2Project/pcre2/releases) [zlib 版本紀錄](https://github.com/madler/zlib/releases) |
| libFLAC | 靜態連結 1.5.0，固定提交 `1507800de4b70e21be71f38caa0d9079d0bc6e45`。OSV 精確提交查到 OSV-2024-678，涉及官方 `flac` CLI 的 ReplayGain 合成。比對上游 CMake 與呼叫位置後，判定應用程式的 libFLAC 路徑未連結該程式及功能。原有 Windows 執行緒介接與執行緒建立守衛仍有效。 [Xiph 安全公告](https://github.com/xiph/flac/security/advisories) [OSV-2024-678](https://osv.dev/vulnerability/OSV-2024-678) |
| WiX 與 VC 執行階段 | WiX 7.0.0 與同版 UI／Util 產出 MSI，來源為 `b8977d6f88e7b68e000bac226a2814f236770570`。精確提交的 OSV 查詢零筆，WiX 專案公告頁也未列出已發布項目。驗收機的 VC 14.52.37029.0 DLL 由 Windows 環境提供，候選 ZIP 與 MSI 有效載荷沒有包含它們。 [WiX 公告](https://github.com/wixtoolset/wix/security) [Microsoft VC 執行階段](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist) |

## 已確認問題與修復

以修復後的檔案行號定位，可透過上述凍結提交核對原始行為。除另列的靜態分析調整外，以下修復均在 `15be3d9`。本階段的來源分析與測試未確認 P0。

| 編號／等級 | 觸發與影響 | 修復與回歸證據 |
| --- | --- | --- |
| S4-01／P1 | GUI 接受拖曳來源提議的移動動作，內部只排入檔案路徑。來源依 Qt 拖放契約處理時可能將原檔視為已轉移而移除。 | 只接受可用的複製動作。GUI 事件測試確認拒絕僅支援移動的請求，並核對同時提供複製與移動時回傳複製。 [拖曳程式](src/gui/studio_window.cpp#L943) [Qt 拖放契約](https://doc.qt.io/qt-6/dnd.html#drag-and-drop-actions) |
| S4-02／P2 | 來源遞迴列舉和輸出規劃曾以路徑預查。實際使用時重新解析完整路徑，父目錄被重新指向時可能存取選定範圍外的檔案。 | 以持有的父目錄控制代碼逐層解析單一成員，從控制代碼列舉內容，暫存檔與提交皆使用相對成員名稱。拒絕重新解析點及保留名稱。原生本機 Junction 測試確認不沿連結掃描或讀寫，既有 Unicode、長路徑與批次回歸保留。 [目錄與提交](src/core/windows_file.cpp#L104) [批次列舉](src/core/batch.cpp#L53) [Windows 檔案開啟](https://learn.microsoft.com/windows/win32/api/winternl/nf-winternl-ntcreatefile) [Windows 同目錄更名](https://learn.microsoft.com/windows-hardware/drivers/ddi/ntifs/ns-ntifs-_file_rename_information) |
| S4-03／P2 | 舊式檔案系統備援在第二次建立暫存檔後，可能因刪除狀態設定失敗留下暫存檔。更名前解除刪除狀態也有殘留時窗。 | 全程維持控制代碼管理的刪除狀態，成功以無覆寫語意更名後才保留檔案。能力不足時安全回報。測試驗證取消、同名保護、本機 NTFS 上的測試程序異常終止與暫存清除。 [暫存與提交](src/core/windows_file.cpp#L233) |
| S4-04／P2 | libFLAC 的讀取回呼中止後，解碼器可能在 `ABORTED` 回傳成功，原外層迴圈仍等待新樣本。已確認損毀時也可能在回呼中繼續讀取，延後錯誤及取消。 | 偵測失敗終止狀態，回呼會中止已知錯誤與取消，容器掃描亦檢查停止權杖。以正常 FLAC 和替代讀取回呼模擬 I/O 失敗，確認立即走錯誤路徑。截斷和 PCM 取消案例一併回歸。 [解碼器錯誤路徑](src/core/flac.cpp#L120) [讀取故障測試](tests/core.cpp#L103) |
| S4-05／P2 | 至多 20,000 個批次結果可以各自保留大量區塊名稱及診斷，總記憶體可能遠超工作中的編碼緩衝區估算。 | 批次每個檔案最多保留 64 個區塊名稱與 32 則個別診斷，必要時加上省略提示。提交成功的狀態以轉檔結果為準。直接轉檔與音訊標籤的保存方式維持原設計。透過來源複核及批次回歸確認，累積到上限的極端壓力列為未執行。 [批次結果整理](src/core/batch.cpp#L201) |
| S4-06／P3 | 編碼器複製的中繼資料區塊在容器擴容前尚未由 RAII 接管，配置例外時可洩漏。 | 複製後立即由 `MetadataBlock` 接管，再移入容器。重壓縮中繼資料回歸通過。配置失敗時的所有權以 C++ 例外路徑複核。 [中繼區塊所有權](src/core/metadata.cpp#L226) |
| S4-07／P2 | GUI 先清除失敗或已取消的列，再規劃重試。路徑規劃失敗時，前次狀態與重試資格可能消失。 | 規劃成功後才初始化批次列。UI 自動測試建立隔離的同名輸出，再令重試規劃失敗，驗證原輸出位元組、失敗列及重試按鈕。 [開始批次](src/gui/studio_window.cpp#L573) [GUI 回歸](tests/gui.cpp#L265) |
| S4-08／P2 | 開啟或儲存設定檔時，儲存裝置或 UNC 讀寫可阻塞 GUI 主執行緒。 | 沿用工作執行緒處理設定檔 I/O，以既有事件機制更新介面。設定檔使用一般檔案控制代碼及 64 KiB 限制。匯出會在提交前確認取消。CLI 的設定檔讀寫通過 CTest，GUI 背景轉交與取消檢查已複核來源。慢速 UNC 的實際等待留待驗收。 [設定檔操作](src/gui/pages.cpp#L259) [設定檔讀取](src/core/options.cpp#L153) |
| S4-09／P2 | CLI 在驗證批次資源及編碼選項前，可能建立輸出資料夾。 | 將選項、CPU 與記憶體配額檢查移到批次規劃前。回歸測試確認無效的布林選項與資源不足分別回傳預期代碼，且沒有建立輸出資料夾。 [CLI 批次](src/cli/main.cpp#L207) [CLI 回歸](tests/cli.py#L59) |
| S4-10／P2 | 音訊來源的文字標籤可包含控制字元，使 CLI 終端呈現與實際紀錄不同。 | 人類可讀的標籤預覽以可見形式表示控制字元、行分隔及方向覆寫。JSON 保留原標籤。以一般含換行的標籤比對文字輸出和 JSON。 [CLI 文字預覽](src/cli/main.cpp#L88) [標籤回歸](tests/cli.py#L39) |
| S4-11／P2 | Release 靜態匯入原依預設 DLL 搜尋順序。必要 DLL 未在可信的正常位置時，工作目錄或 PATH 可成為候補來源。 | 兩支 Release EXE 設定 `/DEPENDENTLOADFLAG:0xA00`，靜態匯入限制在應用程式與系統目錄。開發建置同步放置 Qt DLL。以 PE 回讀與精簡 PATH 的 Portable 測試驗證。Qt 動態外掛另有自己的信任邊界。 [連結設定](CMakeLists.txt#L77) [Microsoft 連結器說明](https://learn.microsoft.com/cpp/build/reference/dependentloadflag) |
| S4-12／P2 | 既有 MSI 更新腳本只比對項目總數及各行雜湊，重複清冊列可能代替尚未核對的檔案。 | 逐項從實際相對路徑集合移除已核對的項目。直接執行驗證區塊，確認 102 筆有效項目均接受，僅在記憶體中重複一列時會拒絕。完整封裝使用乾淨檢出、建置收據與執行檔雜湊。 [MSI 更新清冊驗證](scripts/package-msi-refresh.ps1#L54) |
| S4-13／P3 | MSVC 靜態分析指出 AIFF 32 位元位移 C6297 以及目錄列舉堆疊空間 C6262。 | 使用 64 位元承接明確的無號位移，並將目錄緩衝區縮至 8 KiB。修正提交 `71d7ce1`，以重新分析和 CTest 檢查。 [AIFF 傳輸位元組](src/core/aiff.cpp#L239) [目錄列舉](src/core/windows_file.cpp#L168) |

## 驗收與候選產物

候選套件及以下 Release、ASan 結果均對應 `71d7ce13e115a4ba8edded360817f9586656d6b4`。在獨立工作樹與全新的建置目錄重建 Release。靜態分析與 ASan 各用獨立組態。本報告和驗收紀錄另以文件提交納入工作樹，原始碼 ZIP 對應實際建置的提交。
從本機 Git 重新匯出該提交的 ZIP 進行位元組雜湊核對，與交付的原始碼 ZIP 完全一致。 雜湊複驗

| 項目 | 實測結果與證據 |
| --- | --- |
| 乾淨 Windows x64 Release | 完成建置並產生兩支執行檔的建置收據。CTest 8/8，21.56 秒。依賴、核心音訊、CLI、AIFF 工作流程，以及四個 GUI 縮放案例通過。 Release 日誌 |
| MSVC 靜態分析 | 完成原始分析及修正後重跑。C6297、C6262 都在重新編譯後消失。原始分析的四則 C6011 位於 `tests/gui.cpp` 第 144、163、168、170 行。複核確認呼叫前的 `require()` 會在空指標時終止測試程序。保留診斷，未關閉警告。 初次分析 修正後分析 |
| AddressSanitizer | 對專案與本次編譯的 libFLAC 加入 ASan，沿用原廠 Qt DLL。CTest 8/8，61.28 秒，已執行案例未回報 ASan 錯誤。 ASan 日誌 |
| WAV、FLAC、AIFF 與 AIFF-C | 核心與 AIFF CTest 驗證 PCM 逐樣本比對和雜湊。AIFF 涵蓋 8／16／20／24／32 位元 × 六種取樣率的 30 組輸入，以及單至三聲道。AIFF-C 涵蓋 `NONE`、`sowt`、非零 SSND 位移。截斷、非法數值、超出容器上限及不支援的編碼均走錯誤路徑。 [AIFF 測試](tests/aiff.py) [核心測試](tests/core.cpp) |
| 批次與輸出安全 | CTest 通過取消、重試規劃失敗、來源位元組保全、同名拒絕及暫存清除。另對主要修復提交 `15be3d9` 的實際執行檔測試 Junction，直接作為輸入或輸出時均回傳 3，遞迴批次只處理實體目錄的一筆輸入。最終提交保留這些路徑防護，只縮小列舉緩衝區。 Junction 測試 清冊測試 |
| GUI | Windows Qt Widgets 三語、深淺色及 100%、125%、150%、200% 四種有效 Qt 縮放通過自動化回歸。包含拖放複製語意、工作中切換語言及重試狀態。 [GUI 測試](tests/gui.cpp) |
| Portable CLI | 從全新解壓目錄執行，PATH 只保留 Windows 系統目錄，清空 `QT_PLUGIN_PATH`。AIFF → FLAC 回傳成功且 `pcm_equal=true`，PCM SHA-256 為 `48c31b8ddee2a8c9d6f88f53b9e07b7a81980d81409ce2cdb37547e41201f345`。這台驗收機已有 Windows 所需 VC 執行階段。 封裝證據 |
| MSI、有效載荷與清冊 | 封裝流程完成四次 WiX ICE 驗證，包含三語個別 MSI 與最終內嵌轉換 MSI。以 Windows Installer 管理解包回傳 0，和 Portable 逐一比對 103 個相對路徑與 SHA-256。回讀桌面捷徑的兩種功能規劃、完成按鈕的啟動條件與三個語言 ID。校驗清單六個封裝檔的 SHA-256 全部核對。 封裝日誌 封裝證據 |
| PE、簽章與 Portable 內容 | 兩支 Release EXE 均回讀到高熵 ASLR、DEP 相容與 `0x0A00` 相依 DLL 載入旗標。Qt 五支 DLL 的 Authenticode 狀態均為 `Valid`。MSI 與兩支應用程式 EXE 均為 `NotSigned`。Portable 清單與特徵掃描未找到開發檔、私鑰、常見 Token 或已知本機工作目錄字串。 GUI PE CLI PE Portable 掃描 |


| 產物 | SHA-256 |
| --- | --- |
| Windows x64 MSI | `16225c3e6e4ed3d11db5108d6670abcfbe693847c83bd368977db2692fbe9b32` |
| Windows x64 Portable ZIP | `55a7c413b4cf0292d6bf5612e21e71671798848900e89759703e7aae87ccd523` |
| 原始碼 ZIP | `98ba9550b51bc3df4f022f9304e9c60a151095390ca7d7b8958af21e83014fec` |
| SHA-256 清單 | `dd5bb475517c9517b3b84b448892ddaaca6ce04821fb8894c1d885089a2904df` |

## 已知限制與待人工驗收

- 依本版範圍，FLAC 還原為 WAV／AIFF 時的完整 Tag／Metadata 保留及 GUI 視覺重整留到下一版。本階段只調整批次診斷與終端預覽，跨容器的保存規則沿用既有行為。
- 使用者已人工確認凍結候選 MSI 的安裝與解除安裝。對本次重建 MSI 執行了發行資料表及有效載荷驗證。適合隔離 Windows 環境驗證的項目仍包含自訂目錄的有效 ACL、升級與修復、交易回復、實際共用桌面捷徑生命週期、勾選完成後啟動的處理序權杖。安裝目錄可由操作者自訂，實際可寫性取決於安裝目的地與父目錄。來源未證實安裝後啟動會承接管理員權杖。
- UNC 實體共享、非 NTFS、DFS、真實磁碟容量不足及 OS 同步 I/O 長時間不返回，仍需相應環境驗收。重新解析點遭拒絕後可重新選擇實體路徑。S4-04 的取消作用於呼叫間的檢查點，已進入底層同步 I/O 的呼叫要等作業系統回傳。
- Qt 動態外掛會受啟動環境影響。使用者控制的 Portable 目錄、Qt 外掛環境或可寫入的安裝位置須視為應用程式信任範圍。現有報告涵蓋來源與本機良性輸入回歸。完整隔離型模糊測試、資源耗盡及權限交易目前缺少可還原且限制網路與寫入的 Windows 環境。
- CFG 是後續強化項目。應用程式簽章亦留待發布流程決定。雜湊核對可驗證交付檔案一致性，發行者身分由數位簽章另外證明。

## 第五階段建議

第四階段確認並修復 1 項 P1、10 項 P2 及 2 項 P3。其後追加的中繼資料 P1 已修復，維護者已完成檔案實測。正式發布沿用已驗收的中繼資料候選套件，安裝交易與測試環境的剩餘範圍請見驗收紀錄。 [正式發布驗收](VERIFICATION.md#正式發布驗收)
