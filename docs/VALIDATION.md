# 驗收紀錄

## 階段一／環境

- Windows x64，Visual Studio 2026 18.12.1，MSVC 19.52.37029，CMake 4.5.0，Ninja 1.13.2，Qt 6.12.1。
- 本機 FLAC 原始碼為乾淨的 1.5.0 標籤提交 `1507800de4b70e21be71f38caa0d9079d0bc6e45`，`git fsck` 無錯誤。CMake 以靜態目標編譯 libFLAC。
- CTest `dependencies` 通過。原廠 MSVC 建置的 `set_num_threads(2)` 回傳 1，表示此組態未編入多執行緒支援。單檔多執行緒需要補上 Windows 的執行緒支援。
- 查閱官方 Release、標籤原始碼與上游安全公告頁。此階段未從已查閱來源辨識出命中 FLAC 1.5.0 的公告。

## 階段二／轉檔與 PCM 驗證

- Release 編譯通過，CTest 2/2 通過。本階段測試使用自行產生的測試音訊。
- 三種轉檔方向均用逐樣本和雜湊比對。涵蓋 8、16、24、32 位元，44.1、48、96、192 kHz，單聲道、立體聲、六聲道以及繁體中文、日文與符號檔名。
- 驗證 WAV 浮點與截斷、FLAC 截斷與 STREAMINFO MD5 錯誤、不同 PCM、來源不被更動、目標先存在及提交前出現同名檔、驗證階段取消與暫存清理。
- 本階段的測試入口為 `studio_core_test.exe`。進階編碼選項及 FLAC 附加中繼資料保留進入下一階段。

## 階段三／編碼設定及中繼資料

- Release 建置通過，CTest 2/2 通過。測試使用手工組成的 Vorbis Comment、ReplayGain、PNG 封面、CUE Sheet、APPLICATION、Padding、過期定位表及未知區塊。
- 自訂聲道遮罩保留至 FLAC 與 WAVE_FORMAT_EXTENSIBLE。開啟 Subset 時明確拒絕需要自訂遮罩的來源。
- 逐樣本驗證通過。封面、CUE Sheet 和 APPLICATION 的位元組內容一致，定位表以新框重建，未知區塊發出警告。
- 設定檔 JSON 可往返。無效窗函數、區塊大小與布林值均遭拒絕。確認 1.5.0 的 Escape Coding 與 Rice Parameter Search Distance 在正式建置無作用，故不呈現。

## 階段四／批次與 Windows 單檔多執行緒

- Release 建置通過，CTest 2/2 通過。Windows 執行緒介接令 libFLAC 設定兩個執行緒成功。相同的 libFLAC 官方編碼器以兩執行緒轉檔並通過逐樣本驗證。
- 驗證平行資料夾批次、遞迴、子資料夾結構、同名錯誤與尾碼，並檢查 CPU 與估算記憶體配額下的排程限制。
- 測試單檔多執行緒編碼中取消，確認處理中和排隊中的檔案都取消且未留下輸出或暫存。作業系統強制終止後的暫存清理尚未驗證。
- 未修改本機上游目錄。建置目錄中的編碼器副本另外檢查工作執行緒建立失敗，避免錯誤增加執行緒計數。

## 階段五／Qt Widgets 與 CLI

- Release 建置通過，CTest 3/3 通過。CLI 整合測試涵蓋 Unicode 路徑、資訊、逐樣本驗證、獨立計算的兩種 PCM 雜湊、設定檔、批次及結束代碼。
- Windows agent-desktop 實際操作「新增檔案」、原生開檔對話方塊、設定輸出資料夾與「開始轉檔」。清單顯示 1／1 驗證通過，單檔及整體進度均為 100%。
- 以 CLI 再次比對 GUI 產出的 FLAC。44.1 kHz／16 位元／立體聲／132300 個樣本框，PCM SHA-256 為 f4810379fb4677148fb458c64fa824ac21b40feae0578848d1e209e8405d1775。

## 階段六／壓縮效率比較

- 從新的 Release 目錄重新編譯，CTest 3/3 通過。修正建置程序的編譯器診斷語系設定，避免 Ninja 在繁體中文環境把標頭依賴記錄成亂碼而重用舊物件檔。
- CLI 整合測試涵蓋指定壓縮等級、限制試驗數、進階設定檔組合、自動搜尋、匯出 JSON、輸出與中繼資料大小、速度、最佳結果及各試驗 PCM SHA-256 一致性。
- 比較過程建立唯讀來源鎖。排名依輸出容量最小、相同大小時依編碼時間最短。時間上限於每個編／解碼處理區塊之間檢查。

## 階段七／風險驗證與效能

- Release、MSVC /analyze 及 AddressSanitizer 三組建置各自通過 CTest 3/3。編譯專案程式碼時使用 /W4。AddressSanitizer 涵蓋專案程式碼與靜態 libFLAC，Qt 使用原廠二進位檔。clang-tidy 23.1.4 可用，本輪採 MSVC /analyze 與 AddressSanitizer 作為靜態與執行期檢查。
- 增加可開啟並驗證的 260 字元以上 Unicode 路徑、20 位元有效 PCM、非零容器填補位元、未記錄 MD5 或總長度時的尾端截斷，以及強制終止獨立轉檔測試程序的案例。
- 在 NTFS 實測轉檔程序遭強制終止，暫存檔由作業系統清理，沒有成品。提交以檔案控制代碼重新命名，遇到同名目的檔會失敗。相容路徑在不支援延伸刪除狀態的檔案系統上會先解除刪除狀態再重新命名，該檔案系統及步驟間的強制終止未實測。
- 使用 triangelx 的 CC0 鋼琴錄音 Emotional Piano（來源 SHA-1 `e8c449fba4fe1eb5e67e0923b6b696f2105584c5`）。測試素材保留於忽略的本機輸出資料夾。 [原始音訊與授權](https://commons.wikimedia.org/wiki/File:Emotional_piano.wav)
- 以兩個編碼執行緒、Padding 為 0 比較同一錄音。等級 0、5、8 分別為 1,111,262、969,333、960,778 位元組，量測編碼耗時約 23、52、148 ms，三者 PCM SHA-256 相同。測量反映本機一次執行。
- 24 次重複組成 67,737,644 位元組的 WAV，兩執行緒、等級 5 輸出 23,228,321 位元組的 FLAC，編碼約 1.13 秒。CLI 再比對 16,934,400 個樣本框，PCM SHA-256 為 `2b1d4a2090c4ce234d5c7e4434c7761b3b8948a49f763756db766d57f75cf017`。
- Qt 6.12.1 為官方修正版本，候選套件的允許清單限定 Qt Base 對應 DLL 和外掛程式。檢閱 FLAC 原廠公告及 Qt 對應安全公告。 [FLAC 公告](https://github.com/xiph/flac/security/advisories) [Qt 安全公告](https://wiki.qt.io/List_of_known_vulnerabilities_in_Qt_products)

## 階段八／封裝

本機候選套件與驗證證據以 `out/` 內各獨立輸出目錄為準。封裝會驗證乾淨提交、Release 測試憑據、執行檔及 Qt Base 對應原始碼的雜湊。套件附產品授權、第三方授權與 SPDX 清冊。另在同一目錄產生完整原始碼封存和 SHA-256 清單。

實際安裝、升級、修復及解除安裝屬於 MSI 生命週期驗收。候選套件的靜態、解封與 Portable 執行證據，見封裝目錄的驗證紀錄。