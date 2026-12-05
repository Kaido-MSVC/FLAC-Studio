<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="zh_TW" sourcelanguage="en_US">
<context>
    <name>StudioCli</name>
    <message>
        <source>Converting %1%</source>
        <translation>轉檔中 %1%</translation>
    </message>
    <message>
        <source>Verifying %1%</source>
        <translation>驗證中 %1%</translation>
    </message>
    <message>
        <source>TAK source MD5 is absent.</source>
        <translation>來源 TAK 檔案沒有 MD5。</translation>
    </message>
    <message>
        <source>TAK source MD5 verified: %1</source>
        <translation>已核對來源 TAK 的 MD5：%1</translation>
    </message>
    <message>
        <source>TAK input requires FLAC output.</source>
        <translation>TAK 來源須輸出為 FLAC。</translation>
    </message>
    <message>
        <source>Tag values must use KEY=VALUE.</source>
        <translation>標籤值須使用 KEY=VALUE 格式。</translation>
    </message>
    <message>
        <source>Specify at least one tag change.</source>
        <translation>請至少指定一項標籤變更。</translation>
    </message>
    <message>
        <source>The picture index is out of range.</source>
        <translation>圖片編號超出範圍。</translation>
    </message>
    <message>
        <source>Set a FLAC tag. Repeat the key for multiple values.</source>
        <translation>設定 FLAC 標籤。多值請重複指定同一標籤名稱。</translation>
    </message>
    <message>
        <source>Append a value to a FLAC tag.</source>
        <translation>新增一個 FLAC 標籤值。</translation>
    </message>
    <message>
        <source>Remove all values of a FLAC tag.</source>
        <translation>移除指定 FLAC 標籤的所有值。</translation>
    </message>
    <message>
        <source>FLAC picture type (0–20).</source>
        <translation>FLAC 圖片類型（0–20）。</translation>
    </message>
    <message>
        <source>Description for an imported FLAC picture.</source>
        <translation>匯入 FLAC 圖片的說明。</translation>
    </message>
    <message>
        <source>--%1 requires true or false.</source>
        <translation>--%1 需要 true 或 false。</translation>
    </message>
    <message>
        <source>--lang requires auto, zh-TW, ja-JP, or en-US.</source>
        <translation>--lang 需要 auto、zh-TW、ja-JP 或 en-US。</translation>
    </message>
    <message>
        <source>%1  %2 bytes (%3%)  saved %4 bytes  %5 ms  %6×  PCM verified
</source>
        <translation>%1  %2 位元組（%3%）  節省 %4 位元組  %5 ms  %6×  PCM 驗證通過
</translation>
    </message>
    <message>
        <source>&lt;command&gt; [files…]</source>
        <translation>&lt;指令&gt; [檔案…]</translation>
    </message>
    <message>
        <source>A batch supports up to 20,000 files.</source>
        <translation>每批最多 20000 個檔案。</translation>
    </message>
    <message numerus="yes">
        <source>%1 Hz · %2-bit · %n channel(s) · %3 sample frames
PCM MD5  %4
PCM SHA-256  %5
</source>
        <translation>
            <numerusform>%1 Hz · %2 位元 · %n 聲道 · %3 個樣本框
PCM MD5  %4
PCM SHA-256  %5
</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%1 · %2 Hz · %3-bit · %n channel(s) · %4 sample frames
File size %5 bytes, channel mask 0x%6
</source>
        <translation>
            <numerusform>%1 · %2 Hz · %3 位元 · %n 聲道 · %4 個樣本框
檔案大小 %5 位元組，聲道遮罩 0x%6
</numerusform>
        </translation>
    </message>
    <message>
        <source>--format requires flac, wav, auto, rf64, bw64, or aiff.</source>
        <translation>--format 必須指定 flac、wav、auto、rf64、bw64 或 aiff。</translation>
    </message>
    <message>
        <source>FLAC Studio lossless audio tool
  convert &lt;source&gt; &lt;output.wav|.rf64|.bw64|.flac|.aiff&gt;
  info &lt;audio&gt;
  verify &lt;audio&gt; [comparison audio]
  batch &lt;file or folder&gt;... --output-dir &lt;folder&gt;
  benchmark &lt;audio&gt; [--levels 0,5,8 | --candidate profile.json | --search]
  profile-save &lt;profile.json&gt;</source>
        <translation>FLAC Studio 無損音訊工具
  convert &lt;來源&gt; &lt;輸出.wav|.rf64|.bw64|.flac|.aiff&gt;
  info &lt;音訊&gt;
  verify &lt;音訊&gt; [比對音訊]
  batch &lt;檔案或資料夾&gt;... --output-dir &lt;資料夾&gt;
  benchmark &lt;音訊&gt; [--levels 0,5,8 | --candidate profile.json | --search]
  profile-save &lt;profile.json&gt;</translation>
    </message>
    <message>
        <source>Add a numeric suffix to resolve name conflicts.</source>
        <translation>遇到同名輸出時加上數字尾碼。</translation>
    </message>
    <message>
        <source>Output format: flac, wav, auto (WAV or RF64), rf64, bw64, or aiff.</source>
        <translation>輸出格式為 flac、wav、auto（WAV 或 RF64）、rf64、bw64 或 aiff。</translation>
    </message>
    <message>
        <source>Batch CPU thread limit. 0 selects automatically.</source>
        <translation>批次可用 CPU 執行緒上限，0 自動。</translation>
    </message>
    <message>
        <source>Batch output folder.</source>
        <translation>批次輸出資料夾。</translation>
    </message>
    <message>
        <source>Benchmark canceled.
</source>
        <translation>已取消測試。
</translation>
    </message>
    <message>
        <source>Benchmark time limit reached.
</source>
        <translation>已達時間上限。
</translation>
    </message>
    <message>
        <source>Benchmark time limit.</source>
        <translation>壓縮測試時間上限。</translation>
    </message>
    <message>
        <source>Canceled.</source>
        <translation>已取消。</translation>
    </message>
    <message>
        <source>Choose one of a level list, automatic search, or profile comparison.</source>
        <translation>等級清單、自動搜尋和設定檔比較請擇一使用。</translation>
    </message>
    <message>
        <source>Comma-separated compression levels to benchmark.</source>
        <translation>壓縮測試的等級清單，以逗號隔開。</translation>
    </message>
    <message>
        <source>command</source>
        <translation>指令</translation>
    </message>
    <message>
        <source>Compare custom profiles. Repeat the option to add more profiles.</source>
        <translation>比較自訂進階設定檔。此選項可重複指定。</translation>
    </message>
    <message>
        <source>count</source>
        <translation>數量</translation>
    </message>
    <message>
        <source>Decoding and available source hash checks passed.
</source>
        <translation>解碼與可用的來源雜湊驗證通過。
</translation>
    </message>
    <message>
        <source>Done  %1
</source>
        <translation>完成  %1
</translation>
    </message>
    <message>
        <source>Estimated batch memory budget (MiB).</source>
        <translation>批次記憶體估算配額（MiB）。</translation>
    </message>
    <message>
        <source>Expected a value from %1 to %2: %3</source>
        <translation>數值應在 %1–%2 之間：%3</translation>
    </message>
    <message>
        <source>Export the benchmark report to a new JSON file.</source>
        <translation>匯出壓縮測試至新的 JSON 檔。</translation>
    </message>
    <message>
        <source>format</source>
        <translation>格式</translation>
    </message>
    <message>
        <source>Invalid command, argument count, or required options. Use --help for usage.</source>
        <translation>指令、參數數量或必要選項不符。使用 --help 查看用法。</translation>
    </message>
    <message>
        <source>Load an encoder profile.</source>
        <translation>載入編碼設定檔。</translation>
    </message>
    <message>
        <source>Maximum benchmark trials.</source>
        <translation>壓縮測試次數上限。</translation>
    </message>
    <message>
        <source>Maximum number of concurrent files.</source>
        <translation>平行檔案上限。</translation>
    </message>
    <message>
        <source>Message language.</source>
        <translation>訊息語言。</translation>
    </message>
    <message>
        <source>Operation and file paths.</source>
        <translation>執行的工作及檔案路徑。</translation>
    </message>
    <message>
        <source>Output JSON.</source>
        <translation>輸出 JSON。</translation>
    </message>
    <message>
        <source>path</source>
        <translation>路徑</translation>
    </message>
    <message>
        <source>Preserve the source folder structure.</source>
        <translation>保留來源資料夾結構。</translation>
    </message>
    <message>
        <source>Sample-by-sample verification passed.
</source>
        <translation>逐樣本驗證通過。
</translation>
    </message>
    <message>
        <source>Search for smaller output within the trial and time limits.</source>
        <translation>在次數與時間限制內，搜尋較小的編碼設定。</translation>
    </message>
    <message>
        <source>Search source subfolders recursively.</source>
        <translation>遞迴搜尋來源子資料夾。</translation>
    </message>
    <message>
        <source>seconds</source>
        <translation>秒</translation>
    </message>
    <message>
        <source>Smallest output  %1
</source>
        <translation>最小輸出  %1
</translation>
    </message>
    <message>
        <source>Source: %1 bytes
</source>
        <translation>來源 %1 位元組
</translation>
    </message>
    <message>
        <source>Specify a command. Use --help for usage.</source>
        <translation>請指定指令。使用 --help 查看用法。</translation>
    </message>
    <message>
        <source>Task failed: %1</source>
        <translation>作業失敗：%1</translation>
    </message>
    <message>
        <source>trials</source>
        <translation>次</translation>
    </message>
    <message>
        <source>Use maximum compression settings. Individual options can override them.</source>
        <translation>套用最大壓縮組合，可再覆寫個別設定。</translation>
    </message>
    <message>
        <source>value</source>
        <translation>值</translation>
    </message>
    <message>
        <source>Verified and saved %1
</source>
        <translation>已驗證並儲存 %1
</translation>
    </message>
    <message>
        <source>TAK input supports FLAC, WAV, RF64, and BW64 output.</source>
        <translation>TAK 輸入可輸出為 FLAC、WAV、RF64 及 BW64。</translation>
    </message>
    <message>
        <source>Set an audio tag. Repeat the key for multiple values.</source>
        <translation>設定音訊標籤。要加入多個值時可重複指定欄位名稱。</translation>
    </message>
    <message>
        <source>Append a value to an audio tag.</source>
        <translation>附加值至音訊標籤。</translation>
    </message>
    <message>
        <source>Remove all values of an audio tag.</source>
        <translation>移除音訊標籤欄位的所有值。</translation>
    </message>
    <message>
        <source>Picture type (FLAC 0–20, TAK 3 or 4).</source>
        <translation>圖片類型（FLAC 為 0–20，TAK 為 3 或 4）。</translation>
    </message>
    <message>
        <source>Description for an imported picture.</source>
        <translation>匯入圖片的描述。</translation>
    </message>
    <message>
        <source>Comparison TAK MD5 is absent.</source>
        <translation>比對檔案的 TAK 未儲存 MD5。</translation>
    </message>
    <message>
        <source>Comparison TAK MD5 verified: %1</source>
        <translation>比對檔案的 TAK MD5 驗證通過（%1）</translation>
    </message>
</context>
<context>
    <name>StudioCore</name>
    <message>
        <source>TAK support is disabled in this build.</source>
        <translation>此建置未啟用 TAK 支援。</translation>
    </message>
    <message>
        <source>TAK conversion supports FLAC output only.</source>
        <translation>TAK 轉檔僅支援輸出 FLAC。</translation>
    </message>
    <message>
        <source>TAK support is unavailable: %1</source>
        <translation>TAK 功能無法使用：%1</translation>
    </message>
    <message>
        <source>The TAK APEv2 tag could not be read completely.</source>
        <translation>無法完整讀取 TAK 的 APEv2 標籤。</translation>
    </message>
    <message>
        <source>TAK APEv2 field %1 could not be preserved.</source>
        <translation>無法保留 TAK APEv2 欄位 %1。</translation>
    </message>
    <message>
        <source>Playback supports FLAC and integer PCM WAV, RF64 or BW64.</source>
        <translation>播放支援 FLAC，以及整數 PCM 的 WAV、RF64 或 BW64。</translation>
    </message>
    <message>
        <source>The FLAC metadata edit is invalid or exceeds a size limit.</source>
        <translation>FLAC 中繼資料編輯無效或超過大小上限。</translation>
    </message>
    <message>
        <source>Choose a valid JPEG or PNG within the cover size limit.</source>
        <translation>請選擇大小符合限制的有效 JPEG 或 PNG。</translation>
    </message>
    <message>
        <source>Metadata editing requires native FLAC.</source>
        <translation>請選擇原生 FLAC 檔案以編輯中繼資料。</translation>
    </message>
    <message>
        <source>The selected FLAC picture no longer exists.</source>
        <translation>選取的 FLAC 圖片已不存在。</translation>
    </message>
    <message>
        <source>The FLAC picture does not contain embedded image bytes.</source>
        <translation>此 FLAC 圖片項目沒有內嵌影像資料。</translation>
    </message>
    <message>
        <source>Choose a new .flac file for the edited copy.</source>
        <translation>請為編輯後的副本選擇一個新的 .flac 檔案。</translation>
    </message>
    <message>
        <source>The source FLAC metadata changed. Open it again before saving.</source>
        <translation>來源 FLAC 的中繼資料已變更，請重新開啟後再儲存。</translation>
    </message>
    <message>
        <source>The edited FLAC audio bytes differ from the source.</source>
        <translation>編輯後的 FLAC 音訊位元組與來源不同。</translation>
    </message>
    <message>
        <source>The RF64 or BW64 ds64 chunk is missing or invalid.</source>
        <translation>RF64 或 BW64 的 ds64 區塊遺失或無效。</translation>
    </message>
    <message>
        <source>BWF or ADM metadata will not be copied.</source>
        <translation>轉換時不會保留 BWF 或 ADM 中繼資料。</translation>
    </message>
    <message>
        <source>The WAV output exceeds the supported file offset range.</source>
        <translation>WAV 輸出超過支援的檔案偏移量範圍。</translation>
    </message>
    <message>
        <source>WAV (automatic)</source>
        <translation>WAV（自動）</translation>
    </message>
    <message>
        <source>The output extension does not match the selected format.</source>
        <translation>輸出副檔名與選取的格式不符。</translation>
    </message>
    <message>
        <source>There is not enough free disk space for the output.</source>
        <translation>磁碟剩餘空間不足，無法儲存輸出檔案。</translation>
    </message>
    <message>
        <source>The source exceeds the FLAC STREAMINFO sample count limit.</source>
        <translation>來源超過 FLAC STREAMINFO 的取樣數上限。</translation>
    </message>
    <message>
        <source>FLAC comments or pictures are malformed or exceed the metadata limits.</source>
        <translation>FLAC 註記或圖片的格式有誤，或超過中繼資料上限。</translation>
    </message>
    <message>
        <source>Some source metadata is unsupported, invalid, or exceeds a limit and was omitted.</source>
        <translation>部分來源中繼資料不受支援、格式有誤或超過上限，已略過。</translation>
    </message>
    <message>
        <source>ID3 and native text disagree. The differing native values were retained in separate tags.</source>
        <translation>ID3 與容器原生文字不一致。不同的原生值已保留在獨立標籤。</translation>
    </message>
    <message>
        <source>Native text that is an ASCII-downgraded copy of ID3 was skipped.</source>
        <translation>原生文字為 ID3 的 ASCII 降級版本，已略過。</translation>
    </message>
    <message>
        <source>The metadata preview shows at most 128 text tags.</source>
        <translation>中繼資料預覽最多顯示 128 個文字標籤。</translation>
    </message>
    <message>
        <source>Some FLAC tags or blocks have no destination mapping or exceed a limit and were omitted.</source>
        <translation>部分 FLAC 標籤或區塊無法對應到輸出格式，或超過上限，已略過。</translation>
    </message>
    <message>
        <source>The destination metadata exceeds the conversion limit.</source>
        <translation>輸出的中繼資料超過轉檔上限。</translation>
    </message>
    <message>
        <source>ID3 stores the original picture bytes, but has no fields for FLAC picture dimensions, depth, or palette size.</source>
        <translation>ID3 已保留原始圖片位元組。FLAC 記錄的圖片尺寸、色彩深度及色盤大小在 ID3 沒有對應欄位。</translation>
    </message>
    <message>
        <source>Pictures with identical descriptions were retained. Some ID3 readers may show only one.</source>
        <translation>描述相同的圖片皆已保留。部分 ID3 讀取工具可能只顯示其中一張。</translation>
    </message>
    <message>
        <source>0 lets libFLAC choose. Enter 5–15 to set it explicitly. Higher precision can require more bits for coefficients.</source>
        <translation>0 由 libFLAC 決定，或指定 5–15。提高精確度可能增加係數成本。</translation>
    </message>
    <message>
        <source>0–15, default 0. The effective order depends on the block size, predictor order, and maximum partition order.</source>
        <translation>0–15，預設 0。實際階數受區塊大小、預測階數及最大分割階數限制。</translation>
    </message>
    <message>
        <source>0–15, inherited from the compression level by default. The Subset limit is 8.</source>
        <translation>0–15，預設沿用壓縮等級。Subset 上限為 8。</translation>
    </message>
    <message>
        <source>0–16777215. 0 removes padding. Defaults to retaining source FLAC padding or allocating 8192 bytes for WAV sources.</source>
        <translation>0–16777215。0 移除。預設保留來源 FLAC，WAV 來源預留 8192 位元組。</translation>
    </message>
    <message>
        <source>0–32, inherited from the compression level by default. 0 uses fixed predictors only. The Subset limit at 48 kHz or lower is 12.</source>
        <translation>0–32，預設沿用壓縮等級。0 只使用固定預測器，Subset 在 48 kHz 以下或等於 48 kHz 時上限為 12。</translation>
    </message>
    <message>
        <source>0–3600. 0 removes the seek table. Defaults to rebuilding FLAC seek points or indexing WAV sources every 10 seconds.</source>
        <translation>0–3600。0 移除定位表。預設重建來源點位，WAV 來源每 10 秒產生索引。</translation>
    </message>
    <message>
        <source>0–8, default 5. Higher levels usually produce smaller files and take longer to encode.</source>
        <translation>0–8，預設 5。數字愈高，通常壓得愈小、編碼愈慢。</translation>
    </message>
    <message>
        <source>1–16, default 1. More threads can speed up larger files and use more memory. Batches share the total thread budget.</source>
        <translation>1–16，預設 1。大檔可加速，會提高記憶體用量。批次工作受總執行緒上限約束。</translation>
    </message>
    <message>
        <source>A batch must contain 1–20,000 audio files.</source>
        <translation>每批可處理 1–20000 個音訊檔案。</translation>
    </message>
    <message>
        <source>Some diagnostics were omitted from this batch result.</source>
        <translation>此批次結果已省略部分診斷資訊。</translation>
    </message>
    <message>
        <source>A benchmark needs at least one candidate, with limits of 1–64 trials and 1–3600 seconds.</source>
        <translation>壓縮測試需至少一個組合，測試上限 1–64 次及 1–3600 秒。</translation>
    </message>
    <message>
        <source>A FLAC metadata block is incomplete or duplicated.</source>
        <translation>FLAC 中繼資料區塊不完整或重複。</translation>
    </message>
    <message>
        <source>A source seek point beyond the end of the audio was skipped.</source>
        <translation>已略過超出音訊長度的來源定位點。</translation>
    </message>
    <message>
        <source>Some text tags exceed the FLAC comment block limit and were omitted.</source>
        <translation>部分文字標籤超過 FLAC 註記區塊上限，已略過。</translation>
    </message>
    <message>
        <source>Some pictures exceed the FLAC picture block limit and were omitted.</source>
        <translation>部分圖片超過 FLAC 圖片區塊上限，已略過。</translation>
    </message>
    <message>
        <source>A WAV chunk extends past the end of the file.</source>
        <translation>WAV 區塊超出檔案邊界。</translation>
    </message>
    <message>
        <source>A WAV chunk header is incomplete or there are too many chunks.</source>
        <translation>WAV 區塊標頭不完整或區塊過多。</translation>
    </message>
    <message>
        <source>An LPC order of 0 disables window functions and LPC model search.</source>
        <translation>LPC 階數為 0，窗函數與 LPC 模型搜尋設定不會生效。</translation>
    </message>
    <message>
        <source>APPLICATION (ID %1) was preserved as-is. Timing or offset data in this block is defined by the original application.</source>
        <translation>已原樣保留 APPLICATION（ID %1），其內部時間或位移資訊由原應用程式定義。</translation>
    </message>
    <message>
        <source>Block %1 · exhaustive LPC</source>
        <translation>區塊 %1・窮舉 LPC</translation>
    </message>
    <message>
        <source>Block %1 · QLP search</source>
        <translation>區塊 %1・搜尋 QLP</translation>
    </message>
    <message>
        <source>Block size</source>
        <translation>區塊大小</translation>
    </message>
    <message>
        <source>Canceled.</source>
        <translation>已取消。</translation>
    </message>
    <message>
        <source>Cannot allocate FLAC metadata.</source>
        <translation>無法配置 FLAC 中繼資料。</translation>
    </message>
    <message>
        <source>Cannot apply the FLAC encoder settings.</source>
        <translation>無法套用 FLAC 編碼設定。</translation>
    </message>
    <message>
        <source>Cannot safely access folder %1 (Windows error %2).</source>
        <translation>無法安全存取資料夾 %1（Windows 錯誤 %2）。</translation>
    </message>
    <message>
        <source>Cannot enumerate the source folder safely.</source>
        <translation>無法安全列舉來源資料夾。</translation>
    </message>
    <message>
        <source>Cannot commit the verified output. The destination may already exist (Windows error %1).</source>
        <translation>無法提交已驗證輸出，目標可能已存在（Windows 錯誤 %1）。</translation>
    </message>
    <message>
        <source>Cannot create a file descriptor.</source>
        <translation>無法建立檔案描述元。</translation>
    </message>
    <message>
        <source>Cannot create a temporary benchmark folder.</source>
        <translation>無法建立壓縮測試暫存資料夾。</translation>
    </message>
    <message>
        <source>Cannot create a temporary file in the output folder (Windows error %1).</source>
        <translation>無法建立同資料夾暫存檔（Windows 錯誤 %1）。</translation>
    </message>
    <message>
        <source>Cannot create FLAC metadata.</source>
        <translation>無法建立 FLAC 中繼資料。</translation>
    </message>
    <message>
        <source>Cannot create the FLAC decoder.</source>
        <translation>無法建立 FLAC 解碼器。</translation>
    </message>
    <message>
        <source>Cannot create the FLAC encoder.</source>
        <translation>無法建立 FLAC 編碼器。</translation>
    </message>
    <message>
        <source>AIFF-C is supported for input only.</source>
        <translation>AIFF-C 僅支援作為輸入。</translation>
    </message>
    <message>
        <source>Cannot find an available output name.</source>
        <translation>無法分配可用的輸出名稱。</translation>
    </message>
    <message>
        <source>Cannot finish writing the temporary file: %1</source>
        <translation>無法寫入完整的暫存檔：%1</translation>
    </message>
    <message>
        <source>Cannot initialize the FLAC decoder: %1</source>
        <translation>FLAC 解碼器初始化失敗：%1</translation>
    </message>
    <message>
        <source>Cannot open source file %1 (Windows error %2).</source>
        <translation>無法開啟來源檔案：%1（Windows 錯誤 %2）</translation>
    </message>
    <message>
        <source>Cannot open the file stream: %1</source>
        <translation>無法開啟檔案串流：%1</translation>
    </message>
    <message>
        <source>Cannot read the FLAC metadata block.</source>
        <translation>無法讀取 FLAC 中繼資料區塊。</translation>
    </message>
    <message>
        <source>Cannot read the profile, or it exceeds 64 KiB.</source>
        <translation>無法讀取設定檔，或檔案超過 64 KiB。</translation>
    </message>
    <message>
        <source>Cannot remove the temporary benchmark file.</source>
        <translation>無法釋出本次壓縮測試的暫存檔。</translation>
    </message>
    <message>
        <source>Cannot retain the committed output file.</source>
        <translation>無法保留已提交的輸出檔案。</translation>
    </message>
    <message>
        <source>Cannot seek in the file: %1</source>
        <translation>檔案定位失敗：%1</translation>
    </message>
    <message>
        <source>Cannot set metadata for the FLAC output.</source>
        <translation>無法設定輸出 FLAC 的中繼資料。</translation>
    </message>
    <message>
        <source>Cannot verify the FLAC stream boundary.</source>
        <translation>無法驗證 FLAC 串流邊界。</translation>
    </message>
    <message>
        <source>Cannot write the verified output to disk.</source>
        <translation>無法將驗證完成的輸出寫入磁碟。</translation>
    </message>
    <message>
        <source>Choose a .json file that does not already exist.</source>
        <translation>請指定尚未存在的 .json 檔案。</translation>
    </message>
    <message>
        <source>Choose a valid folder.</source>
        <translation>請指定有效的資料夾。</translation>
    </message>
    <message>
        <source>Compression level</source>
        <translation>壓縮等級</translation>
    </message>
    <message>
        <source>Corrupt FLAC stream: %1</source>
        <translation>FLAC 串流損毀：%1</translation>
    </message>
    <message>
        <source>Current settings</source>
        <translation>目前設定</translation>
    </message>
    <message>
        <source>Decoded PCM MD5 differs from the FLAC STREAMINFO value.</source>
        <translation>解碼後 PCM MD5 與 FLAC STREAMINFO 不符。</translation>
    </message>
    <message>
        <source>Encoder option requires text: %1</source>
        <translation>編碼設定需要文字：%1</translation>
    </message>
    <message>
        <source>Encoder option requires true or false: %1</source>
        <translation>編碼設定需要 true 或 false：%1</translation>
    </message>
    <message>
        <source>Encoder option value is out of range: %1</source>
        <translation>編碼設定數值超出範圍：%1</translation>
    </message>
    <message>
        <source>Encoder threads per file</source>
        <translation>單檔編碼執行緒</translation>
    </message>
    <message>
        <source>Exhaustive model search</source>
        <translation>窮舉預測模型</translation>
    </message>
    <message>
        <source>Extra RIFF chunks from the WAV will not be copied.</source>
        <translation>轉檔不會複製 WAV 的附加 RIFF 區塊。</translation>
    </message>
    <message>
        <source>FLAC decoding failed or frame properties differ: %1</source>
        <translation>FLAC 解碼失敗或音訊框規格不一致：%1</translation>
    </message>
    <message>
        <source>FLAC encoding or Encoder Verify failed: %1</source>
        <translation>FLAC 編碼或 Encoder Verify 失敗：%1</translation>
    </message>
    <message>
        <source>FLAC metadata is incomplete, exceeds a resource limit, or has invalid STREAMINFO.</source>
        <translation>FLAC 中繼資料不完整、超過資源限制或 STREAMINFO 無效。</translation>
    </message>
    <message>
        <source>FLAC STREAMINFO MD5 verification failed.</source>
        <translation>FLAC STREAMINFO MD5 驗證失敗。</translation>
    </message>
    <message>
        <source>Inherited from the compression level. Requires mid-side stereo and may reduce processing time.</source>
        <translation>預設沿用壓縮等級。需要開啟差分編碼，可能縮短處理時間。</translation>
    </message>
    <message>
        <source>Inherited from the compression level. Tries coding the sum and difference of stereo channels. PCM remains lossless.</source>
        <translation>預設沿用壓縮等級。針對雙聲道嘗試使用左右聲道的和與差，PCM 可完整還原。</translation>
    </message>
    <message>
        <source>Invalid file path: %1</source>
        <translation>檔案路徑無效：%1</translation>
    </message>
    <message>
        <source>Invalid partition count or number of arguments for the window function: %1</source>
        <translation>窗函數的分割數或參數數量無效：%1</translation>
    </message>
    <message>
        <source>Level %1</source>
        <translation>等級 %1</translation>
    </message>
    <message>
        <source>Level 8</source>
        <translation>等級 8</translation>
    </message>
    <message>
        <source>libFLAC 1.5.0 requires fewer than 32 expanded functions for a multi-window specification.</source>
        <translation>libFLAC 1.5.0 的多窗函數展開必須少於 32 個。</translation>
    </message>
    <message>
        <source>Limit minimum bitrate</source>
        <translation>維持最低位元率</translation>
    </message>
    <message>
        <source>Loose mid-side stereo</source>
        <translation>降低立體聲模式重估頻率</translation>
    </message>
    <message>
        <source>LPC window functions</source>
        <translation>LPC 窗函數</translation>
    </message>
    <message>
        <source>Maximum LPC order</source>
        <translation>最大 LPC 階數</translation>
    </message>
    <message>
        <source>Maximum Rice partition order</source>
        <translation>Rice 最大分割階數</translation>
    </message>
    <message>
        <source>Mid-side stereo</source>
        <translation>立體聲差分編碼</translation>
    </message>
    <message>
        <source>Minimum Rice partition order</source>
        <translation>Rice 最小分割階數</translation>
    </message>
    <message>
        <source>More than 32 FLAC window functions were specified.</source>
        <translation>FLAC 窗函數數量超過 32 個。</translation>
    </message>
    <message>
        <source>Off by default. Avoids using only constant subframes for all-silent frames, increasing the size of silent sections.</source>
        <translation>預設關閉。可避免全靜音框只使用常數子框，會增加靜音段大小。</translation>
    </message>
    <message>
        <source>Off by default. Searching several coefficient precisions takes longer and selects the precision automatically.</source>
        <translation>預設關閉。試算多種係數精確度會增加編碼時間，開啟後由搜尋決定精確度。</translation>
    </message>
    <message>
        <source>Off by default. Tries more LPC models to reduce size and typically takes much longer.</source>
        <translation>預設關閉。試算更多 LPC 模型以降低體積，通常明顯增加編碼時間。</translation>
    </message>
    <message>
        <source>On by default. libFLAC decodes as it encodes to verify the result, which takes extra time. The completed file is still decoded and compared separately.</source>
        <translation>預設開啟。由 libFLAC 在編碼時解碼驗證，耗用額外處理時間。完成後仍會重新解碼與比對。</translation>
    </message>
    <message>
        <source>On by default. Limits some parameters and channel layouts for streaming compatibility.</source>
        <translation>預設開啟。限制部分編碼參數與聲道配置，以維持串流相容性。</translation>
    </message>
    <message>
        <source>Only integer PCM in WAVE_FORMAT_EXTENSIBLE is supported.</source>
        <translation>只支援 WAVE_FORMAT_EXTENSIBLE 整數 PCM。</translation>
    </message>
    <message>
        <source>Only integer PCM is supported. Multichannel WAV requires a standard channel mask.</source>
        <translation>只支援整數 PCM。多聲道 WAV 必須提供標準聲道遮罩。</translation>
    </message>
    <message>
        <source>Output metadata exceeds 32 MiB or the block-count limit. Reduce padding or seek points.</source>
        <translation>輸出中繼資料超過 32 MiB 或區塊數上限，可減少 Padding 或定位點。</translation>
    </message>
    <message>
        <source>Padding bytes</source>
        <translation>Padding 位元組</translation>
    </message>
    <message>
        <source>PCM container padding in the WAV contains nonzero bits.</source>
        <translation>WAV 的 PCM 容器填補位元含非零資料。</translation>
    </message>
    <message>
        <source>PCM differs at frame %1, channel %2 (starting at 1).</source>
        <translation>PCM 樣本不同（樣本框 %1，聲道 %2，從 1 開始）。</translation>
    </message>
    <message>
        <source>PCM hashes do not match.</source>
        <translation>PCM 雜湊比對失敗。</translation>
    </message>
    <message>
        <source>Placeholders in the source seek table were skipped.</source>
        <translation>已略過來源定位表的占位項目。</translation>
    </message>
    <message>
        <source>Processing failed: %1</source>
        <translation>處理失敗：%1</translation>
    </message>
    <message>
        <source>QLP coefficient precision</source>
        <translation>QLP 係數精確度</translation>
    </message>
    <message>
        <source>Read failed or the audio file is truncated.</source>
        <translation>讀取失敗或音訊檔案已截斷。</translation>
    </message>
    <message>
        <source>Supported audio formats are integer PCM WAV, RF64, BW64, AIFF, AIFF-C (NONE or sowt), and native FLAC.</source>
        <translation>支援整數 PCM WAV、RF64、BW64、AIFF、AIFF-C（NONE 或 sowt）及原生 FLAC。</translation>
    </message>
    <message>
        <source>Sample rate, bit depth, channel count, or channel order differs.</source>
        <translation>取樣率、位元深度、聲道數或聲道順序不同。</translation>
    </message>
    <message>
        <source>The output extension must be .flac, .wav, .rf64, .bw64, .aiff, or .aif.</source>
        <translation>輸出副檔名必須是 .flac、.wav、.rf64、.bw64、.aiff 或 .aif。</translation>
    </message>
    <message>
        <source>The input and output formats must differ, except for FLAC recompression.</source>
        <translation>請選擇不同的輸入與輸出格式。FLAC 可用相同格式重新壓縮。</translation>
    </message>
    <message>
        <source>Samples per channel in each block. Use 0 for automatic selection or enter 16–65535. The Subset adds further limits.</source>
        <translation>每聲道每區塊的樣本數。0 由 libFLAC 決定，或指定 16–65535。Subset 另限制區塊大小。</translation>
    </message>
    <message>
        <source>Search QLP precision</source>
        <translation>搜尋 QLP 精確度</translation>
    </message>
    <message>
        <source>Seek interval (seconds)</source>
        <translation>定位間隔（秒）</translation>
    </message>
    <message>
        <source>Separate functions with semicolons as in hann;tukey(0.5). The compression level sets the default. More functions use more memory and processing time.</source>
        <translation>以分號隔開，預設沿用壓縮等級。例 hann;tukey(0.5)。增加窗函數會耗用更多記憶體及處理時間。</translation>
    </message>
    <message>
        <source>Source: %1</source>
        <translation>來源：%1</translation>
    </message>
    <message>
        <source>Specify 1–64 advanced profiles.</source>
        <translation>請提供 1–64 個進階設定檔。</translation>
    </message>
    <message>
        <source>The audio source must be a regular file.</source>
        <translation>音訊來源必須是一般檔案。</translation>
    </message>
    <message>
        <source>The CPU or memory budget cannot accommodate one conversion. Adjust the batch limits or encoder settings.</source>
        <translation>目前 CPU 或記憶體配額不足以執行單一轉檔，請調整批次限制或單檔設定。</translation>
    </message>
    <message>
        <source>The file system cannot guarantee temporary file cleanup (Windows error %1).</source>
        <translation>檔案系統無法保證暫存檔清理（Windows 錯誤 %1）。</translation>
    </message>
    <message>
        <source>The files have different total sample counts.</source>
        <translation>兩個檔案的總樣本數不同。</translation>
    </message>
    <message>
        <source>The FLAC channel-mask tag is invalid or duplicated.</source>
        <translation>FLAC 的聲道遮罩標籤無效或重複。</translation>
    </message>
    <message>
        <source>The FLAC encoder settings are incompatible with the audio format: %1</source>
        <translation>FLAC 編碼設定與音訊格式不相容：%1</translation>
    </message>
    <message>
        <source>The FLAC stream ends with bytes that cannot be decoded completely.</source>
        <translation>FLAC 末尾含無法完整解碼的位元組。</translation>
    </message>
    <message>
        <source>The FLAC STREAMINFO audio properties are invalid.</source>
        <translation>FLAC STREAMINFO 的音訊規格無效。</translation>
    </message>
    <message>
        <source>The metadata preview shows at most 128 Vorbis tags.</source>
        <translation>中繼資料預覽最多顯示 128 個 Vorbis 標籤。</translation>
    </message>
    <message>
        <source>The minimum Rice partition order cannot exceed the maximum. Loose mid-side requires mid-side stereo.</source>
        <translation>Rice 最小階數不得大於最大階數。寬鬆立體聲模式須開啟立體聲差分。</translation>
    </message>
    <message>
        <source>The operation reached its time limit.</source>
        <translation>作業已達時間上限。</translation>
    </message>
    <message>
        <source>The output exceeds the RIFF WAV size limit. Choose automatic WAV, RF64, or BW64.</source>
        <translation>輸出超過 RIFF WAV 的容量上限。請選擇自動 WAV、RF64 或 BW64。</translation>
    </message>
    <message>
        <source>The output name already exists or conflicts with another queued file.</source>
        <translation>輸出名稱已存在或與佇列中的其他項目相同。</translation>
    </message>
    <message>
        <source>The output path is invalid or already exists: %1</source>
        <translation>輸出路徑無效或已存在：%1</translation>
    </message>
    <message>
        <source>The profile must be a version 1 FLAC Studio JSON file.</source>
        <translation>設定檔必須為版本 1 的 FLAC Studio JSON。</translation>
    </message>
    <message>
        <source>The relative source folder name is invalid.</source>
        <translation>來源的相對資料夾名稱無效。</translation>
    </message>
    <message>
        <source>The RIFF/WAVE header or file length is invalid.</source>
        <translation>RIFF/WAVE 標頭或檔案長度不符。</translation>
    </message>
    <message>
        <source>The seek table is limited to 65,536 points. The actual interval will be longer than requested.</source>
        <translation>定位索引已限制為 65536 點，實際間隔會比設定值長。</translation>
    </message>
    <message>
        <source>The source channel-mask tag matches the FLAC default.</source>
        <translation>來源的聲道遮罩標籤與 FLAC 預設相同。</translation>
    </message>
    <message>
        <source>The source file was not found.</source>
        <translation>找不到來源檔案。</translation>
    </message>
    <message>
        <source>The source FLAC has no STREAMINFO MD5.</source>
        <translation>來源 FLAC 未記錄 STREAMINFO MD5。</translation>
    </message>
    <message>
        <source>The source folder contains more than 20,000 entries. Narrow the search.</source>
        <translation>來源資料夾含超過 20000 個項目，請縮小搜尋範圍。</translation>
    </message>
    <message>
        <source>The source has no total sample count. A fixed-interval seek table was not created.</source>
        <translation>來源未提供總樣本數，未產生固定間隔定位表。</translation>
    </message>
    <message>
        <source>The source is not stereo. Mid-side settings were skipped.</source>
        <translation>來源非立體聲，已略過立體聲差分設定。</translation>
    </message>
    <message>
        <source>The source seek table is invalid or exceeds 65,536 points. Rebuilding it at 10-second intervals.</source>
        <translation>來源定位表無效或超過 65536 點，改以每 10 秒重建。</translation>
    </message>
    <message>
        <source>The source uses a custom channel layout. Disable Streamable Subset to preserve it.</source>
        <translation>來源使用自訂聲道配置，請關閉 Streamable Subset 以保留。</translation>
    </message>
    <message>
        <source>The speaker count in the WAV channel mask differs from the channel count.</source>
        <translation>WAV 聲道遮罩的揚聲器數與聲道數不一致。</translation>
    </message>
    <message>
        <source>The total sample count in FLAC STREAMINFO differs from the decoded count.</source>
        <translation>FLAC STREAMINFO 的總樣本數與實際解碼結果不符。</translation>
    </message>
    <message>
        <source>The WAV fmt chunk is duplicated or incomplete.</source>
        <translation>WAV 的 fmt 區塊重複或不完整。</translation>
    </message>
    <message>
        <source>The WAV has no PCM data or the data is not aligned to a sample frame.</source>
        <translation>WAV 缺少 PCM 資料，或資料未對齊樣本框。</translation>
    </message>
    <message>
        <source>The WAV LIST chunk is incomplete.</source>
        <translation>WAV 的 LIST 區塊不完整。</translation>
    </message>
    <message>
        <source>The WAV PCM format, sample rate, bit depth, or alignment is invalid.</source>
        <translation>WAV 的 PCM 格式、取樣率、位元深度或對齊值無效。</translation>
    </message>
    <message>
        <source>This candidate differs in PCM SHA-256 from earlier trials.</source>
        <translation>此組合與先前測試的 PCM SHA-256 不同。</translation>
    </message>
    <message>
        <source>This libFLAC build cannot use the requested encoder thread count.</source>
        <translation>目前的 libFLAC 組建無法使用指定的單檔執行緒數。</translation>
    </message>
    <message>
        <source>Unknown block %1</source>
        <translation>未知區塊 %1</translation>
    </message>
    <message>
        <source>Unknown encoder option: %1</source>
        <translation>未知的編碼設定：%1</translation>
    </message>
    <message>
        <source>Unknown FLAC metadata block %1 was not retained.</source>
        <translation>未保留未知 FLAC 中繼資料區塊 %1。</translation>
    </message>
    <message>
        <source>Unsupported FLAC window function: %1</source>
        <translation>不支援的 FLAC 窗函數：%1</translation>
    </message>
    <message>
        <source>Vorbis tags were retained. The encoder identification string was updated to the current libFLAC.</source>
        <translation>Vorbis 標籤保留，編碼器識別字串更新為目前的 libFLAC。</translation>
    </message>
    <message>
        <source>WAV audio lists (wavl) are unsupported.</source>
        <translation>不支援 WAV 的 wavl 音訊清單。</translation>
    </message>
    <message>
        <source>WAV cannot preserve this FLAC layout with unassigned channels.</source>
        <translation>WAV 無法保留這個含未定位聲道的 FLAC 聲道配置。</translation>
    </message>
    <message>
        <source>WAV files with more than one data chunk are unsupported.</source>
        <translation>不支援含多個 data 區塊的 WAV。</translation>
    </message>
    <message>
        <source>Window function value is out of range: %1</source>
        <translation>窗函數數值超出範圍：%1</translation>
    </message>
    <message>
        <source>Window functions must contain 1–2048 characters.</source>
        <translation>窗函數設定不可為空，且上限為 2048 字元。</translation>
    </message>
    <message>
        <source>Write failed: %1</source>
        <translation>寫入失敗：%1</translation>
    </message>
    <message>
        <source>The AIFF chunk structure or file length is invalid.</source>
        <translation>AIFF 區塊結構或檔案長度有誤。</translation>
    </message>
    <message>
        <source>AIFF requires a known mono, stereo, or left/right/center channel layout.</source>
        <translation>AIFF 需要已知的單聲道、立體聲或左／右／中三聲道配置。</translation>
    </message>
    <message>
        <source>The output exceeds the 32-bit AIFF chunk size limit.</source>
        <translation>輸出超過 AIFF 的 32 位元區塊大小上限。</translation>
    </message>
    <message>
        <source>The AIFF sample rate must be a supported positive integer in Hz.</source>
        <translation>AIFF 取樣率須為受支援的正整數 Hz。</translation>
    </message>
    <message>
        <source>The AIFF SSND offset exceeds its chunk.</source>
        <translation>AIFF 的 SSND 位移超過區塊範圍。</translation>
    </message>
    <message>
        <source>The AIFF-C format version is not supported.</source>
        <translation>不支援此 AIFF-C 格式版本。</translation>
    </message>
    <message>
        <source>AIFF sound data length differs from its declared sample count.</source>
        <translation>AIFF 音訊資料長度與宣告的樣本數不一致。</translation>
    </message>
    <message>
        <source>Some AIFF chunks or text tags have no portable mapping and will not be retained.</source>
        <translation>部分 AIFF 區塊或文字標籤無法對應至其他格式，將略過這些資料。</translation>
    </message>
    <message>
        <source>PCM container padding in the AIFF contains nonzero bits.</source>
        <translation>AIFF 的 PCM 容器填補位元包含非零值。</translation>
    </message>
    <message>
        <source>AIFF supports integer PCM with 4 to 32 valid bits in this application.</source>
        <translation>本程式支援有效位元深度為 4 至 32 位元的 AIFF 整數 PCM。</translation>
    </message>
    <message>
        <source>AIFF-C supports only NONE and sowt integer PCM (found %1).</source>
        <translation>僅支援 AIFF-C 的 NONE 與 sowt 整數 PCM（偵測到 %1）。</translation>
    </message>
    <message>
        <source>Supported audio formats are integer PCM WAV, RF64, BW64, AIFF, AIFF-C (NONE or sowt), native FLAC, and TAK.</source>
        <translation>支援整數 PCM WAV、RF64、BW64、AIFF、AIFF-C（NONE 或 sowt）、原生 FLAC 及 TAK。</translation>
    </message>
    <message>
        <source>TAK conversion supports FLAC, WAV, RF64, and BW64 output.</source>
        <translation>TAK 可轉換為 FLAC、WAV、RF64 及 BW64。</translation>
    </message>
    <message>
        <source>Playback supports FLAC, TAK, and integer PCM WAV, RF64 or BW64.</source>
        <translation>可播放 FLAC、TAK 及整數 PCM WAV、RF64 或 BW64。</translation>
    </message>
    <message>
        <source>The TAK APEv2 tag layout cannot be edited safely.</source>
        <translation>無法安全編輯這個 TAK APEv2 標籤結構。</translation>
    </message>
    <message>
        <source>The TAK APEv2 tag layout or requested edit is unsupported.</source>
        <translation>不支援這個 TAK APEv2 標籤結構或編輯操作。</translation>
    </message>
    <message>
        <source>Choose a new .tak file for the edited copy.</source>
        <translation>請為編輯後的副本選擇新的 .tak 檔案。</translation>
    </message>
    <message>
        <source>The source TAK metadata changed. Open it again before saving.</source>
        <translation>來源 TAK 中繼資料已變更。請重新開啟後再儲存。</translation>
    </message>
</context>
<context>
    <name>StudioWindow</name>
    <message>
        <source>Audio files (*.wav *.rf64 *.bw64 *.flac *.aif *.aiff *.aifc *.tak)</source>
        <translation>音訊檔案 (*.wav *.rf64 *.bw64 *.flac *.aif *.aiff *.aifc *.tak)</translation>
    </message>
    <message>
        <source>Audio playback</source>
        <translation>音訊播放</translation>
    </message>
    <message>
        <source>Drop one FLAC, WAV, RF64 or BW64 file to play.</source>
        <translation>拖入一個 FLAC、WAV、RF64 或 BW64 檔案以播放。</translation>
    </message>
    <message>
        <source>Title</source>
        <translation>曲名</translation>
    </message>
    <message>
        <source>Artist</source>
        <translation>演出者</translation>
    </message>
    <message>
        <source>Album</source>
        <translation>專輯</translation>
    </message>
    <message>
        <source>Audio format</source>
        <translation>音訊格式</translation>
    </message>
    <message>
        <source>Audio output device</source>
        <translation>音訊輸出裝置</translation>
    </message>
    <message>
        <source>Output mode</source>
        <translation>輸出模式</translation>
    </message>
    <message>
        <source>Qt Multimedia · WASAPI shared</source>
        <translation>Qt Multimedia · WASAPI 共享模式</translation>
    </message>
    <message>
        <source>Volume</source>
        <translation>音量</translation>
    </message>
    <message>
        <source>Unknown duration</source>
        <translation>長度未知</translation>
    </message>
    <message>
        <source>Resume playback</source>
        <translation>繼續播放</translation>
    </message>
    <message>
        <source>Play</source>
        <translation>播放</translation>
    </message>
    <message>
        <source>Opening audio…</source>
        <translation>正在開啟音訊…</translation>
    </message>
    <message>
        <source>Open or drop an audio file.</source>
        <translation>開啟或拖入音訊檔案。</translation>
    </message>
    <message>
        <source>%1 · %2 Hz · %3-bit · %4 ch</source>
        <translation>%1 · %2 Hz · %3 位元 · %4 聲道</translation>
    </message>
    <message>
        <source>No cover</source>
        <translation>無封面</translation>
    </message>
    <message>
        <source>Open audio for playback</source>
        <translation>開啟音訊以播放</translation>
    </message>
    <message>
        <source>Playable audio (*.flac *.wav *.rf64 *.bw64)</source>
        <translation>可播放的音訊 (*.flac *.wav *.rf64 *.bw64)</translation>
    </message>
    <message>
        <source>Open audio…</source>
        <translation>開啟音訊…</translation>
    </message>
    <message>
        <source>Pause</source>
        <translation>暫停</translation>
    </message>
    <message>
        <source>Stop playback</source>
        <translation>停止播放</translation>
    </message>
    <message>
        <source>Mute</source>
        <translation>靜音</translation>
    </message>
    <message>
        <source>Playback position</source>
        <translation>播放位置</translation>
    </message>
    <message>
        <source>Playback status</source>
        <translation>播放狀態</translation>
    </message>
    <message>
        <source>Drop one JPEG or PNG image to add a cover.</source>
        <translation>拖入一張 JPEG 或 PNG 圖片以新增封面。</translation>
    </message>
    <message>
        <source>Drop FLAC files to edit their tags.</source>
        <translation>拖入 FLAC 檔案以編輯標籤。</translation>
    </message>
    <message>
        <source>Drop local files from File Explorer.</source>
        <translation>請從檔案總管拖入本機檔案。</translation>
    </message>
    <message>
        <source>Drop one or two supported audio files to verify or compare.</source>
        <translation>拖入一個支援的音訊檔案以驗證，或拖入兩個檔案以比較。</translation>
    </message>
    <message>
        <source>Drop one supported audio file or a group of JSON encoder profiles.</source>
        <translation>請拖入一個支援的音訊檔案，或一組 JSON 編碼器設定檔。</translation>
    </message>
    <message>
        <source>Pending tag change</source>
        <translation>待儲存的標籤變更</translation>
    </message>
    <message>
        <source>FLAC tags</source>
        <translation>FLAC 標籤</translation>
    </message>
    <message>
        <source>Tag name</source>
        <translation>標籤名稱</translation>
    </message>
    <message>
        <source>Tag value</source>
        <translation>標籤值</translation>
    </message>
    <message>
        <source>Picture type (3 = front cover)</source>
        <translation>圖片類型（3 為正面封面）</translation>
    </message>
    <message>
        <source>Picture description</source>
        <translation>圖片說明</translation>
    </message>
    <message>
        <source>Select FLAC files to edit.</source>
        <translation>選取要編輯的 FLAC 檔案。</translation>
    </message>
    <message>
        <source>Selected files: %1</source>
        <translation>已選取 %1 個檔案</translation>
    </message>
    <message>
        <source>Select an embedded cover.</source>
        <translation>選取一張內嵌封面。</translation>
    </message>
    <message>
        <source>Preview unavailable.</source>
        <translation>無法預覽。</translation>
    </message>
    <message>
        <source>Open FLAC files…</source>
        <translation>開啟 FLAC 檔案…</translation>
    </message>
    <message>
        <source>Unsaved FLAC changes</source>
        <translation>尚未儲存 FLAC 變更</translation>
    </message>
    <message>
        <source>Discard the pending changes and open other files?</source>
        <translation>要捨棄待儲存的變更並開啟其他檔案嗎？</translation>
    </message>
    <message>
        <source>FLAC files (*.flac)</source>
        <translation>FLAC 檔案 (*.flac)</translation>
    </message>
    <message>
        <source>Save edited copy…</source>
        <translation>另存編輯後的副本…</translation>
    </message>
    <message>
        <source>Choose output folder</source>
        <translation>選擇輸出資料夾</translation>
    </message>
    <message>
        <source>Save or reopen the files before adding more edits.</source>
        <translation>請先儲存或重新開啟檔案，再繼續編輯。</translation>
    </message>
    <message>
        <source>Set tag</source>
        <translation>設定標籤</translation>
    </message>
    <message>
        <source>Append value</source>
        <translation>新增值</translation>
    </message>
    <message>
        <source>Remove tag</source>
        <translation>移除標籤</translation>
    </message>
    <message>
        <source>Replace selected value</source>
        <translation>替換選取的值</translation>
    </message>
    <message>
        <source>Import cover…</source>
        <translation>匯入封面…</translation>
    </message>
    <message>
        <source>Cover images (*.jpg *.jpeg *.png)</source>
        <translation>封面圖片 (*.jpg *.jpeg *.png)</translation>
    </message>
    <message>
        <source>Add cover…</source>
        <translation>新增封面…</translation>
    </message>
    <message>
        <source>Replace cover…</source>
        <translation>替換封面…</translation>
    </message>
    <message>
        <source>Remove cover</source>
        <translation>移除封面</translation>
    </message>
    <message>
        <source>Export cover…</source>
        <translation>匯出封面…</translation>
    </message>
    <message>
        <source>Cover exported.</source>
        <translation>已匯出封面。</translation>
    </message>
    <message>
        <source>Tags</source>
        <translation>標籤</translation>
    </message>
    <message>
        <source>Covers</source>
        <translation>封面</translation>
    </message>
    <message>
        <source>Type</source>
        <translation>類型</translation>
    </message>
    <message>
        <source>Dimensions</source>
        <translation>尺寸</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>容量</translation>
    </message>
    <message>
        <source>Metadata edit results</source>
        <translation>中繼資料編輯結果</translation>
    </message>
    <message>
        <source> · Canceled</source>
        <translation> · 已取消</translation>
    </message>
    <message>
        <source> · Smallest: %1 bytes (%2)</source>
        <translation> · 最小輸出 %1 位元組（%2）</translation>
    </message>
    <message numerus="yes">
        <source>%n trial(s)</source>
        <translation>
            <numerusform>%n 次</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>%n second(s)</source>
        <translation>
            <numerusform>%n 秒</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Tested %1 of %n candidate(s).</source>
        <translation>
            <numerusform>已測試 %1／%n 個組合。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Source: %1 bytes · %n trial(s) completed</source>
        <translation>
            <numerusform>來源 %1 位元組 · 已測試 %n 個組合</numerusform>
        </translation>
    </message>
    <message>
        <source> · Time limit reached</source>
        <translation> · 已達時間上限</translation>
    </message>
    <message>
        <source>
Audio decoding and integrity checks passed
</source>
        <translation>
音訊解碼與完整性檢查通過
</translation>
    </message>
    <message>
        <source>
Metadata blocks
</source>
        <translation>
中繼資料區塊
</translation>
    </message>
    <message>
        <source>
Sample-by-sample comparison passed
</source>
        <translation>
逐樣本比對通過
</translation>
    </message>
    <message>
        <source>Unknown</source>
        <translation>未知</translation>
    </message>
    <message>
        <source>%1 Hz</source>
        <translation>%1 Hz</translation>
    </message>
    <message>
        <source>%1 s</source>
        <translation>%1 秒</translation>
    </message>
    <message>
        <source>%1%</source>
        <translation>%1%</translation>
    </message>
    <message>
        <source>Source total %1 · Verified output %2</source>
        <translation>來源總容量 %1 · 已驗證輸出 %2</translation>
    </message>
    <message>
        <source> · Saved %1</source>
        <translation> · 節省 %1</translation>
    </message>
    <message>
        <source> · Added %1</source>
        <translation> · 增加 %1</translation>
    </message>
    <message>
        <source> · Size ratio %1%</source>
        <translation> · 容量比例 %1%</translation>
    </message>
    <message>
        <source>Running · </source>
        <translation>執行中 · </translation>
    </message>
    <message>
        <source>Next batch · </source>
        <translation>下一批 · </translation>
    </message>
    <message>
        <source> · PCM verification on</source>
        <translation> · 啟用 PCM 驗證</translation>
    </message>
    <message>
        <source>FLAC · Level %1 · Verify %2</source>
        <translation>FLAC · 壓縮等級 %1 · 驗證%2</translation>
    </message>
    <message>
        <source> · Custom settings</source>
        <translation> · 自訂設定</translation>
    </message>
    <message>
        <source>Custom</source>
        <translation>自訂模式</translation>
    </message>
    <message>
        <source>Basic</source>
        <translation>基本模式</translation>
    </message>
    <message>
        <source>Encoder Verify %1 · PCM verification on · Streamable Subset %2</source>
        <translation>Encoder Verify %1 · 啟用 PCM 驗證 · Streamable Subset %2</translation>
    </message>
    <message>
        <source>FLAC · Invalid encoder settings</source>
        <translation>FLAC · 編碼設定有誤</translation>
    </message>
    <message>
        <source>Waiting for file processing…</source>
        <translation>等待開始處理檔案…</translation>
    </message>
    <message>
        <source>No file processing</source>
        <translation>目前沒有處理中的檔案</translation>
    </message>
    <message>
        <source>%1 · %2 · %3 active</source>
        <translation>%1 · %2 · 同時處理 %3 個檔案</translation>
    </message>
    <message>
        <source>Elapsed %1 · Speed %2</source>
        <translation>經過 %1 · 速度 %2</translation>
    </message>
    <message>
        <source> · Remaining %1</source>
        <translation> · 預估剩餘 %1</translation>
    </message>
    <message numerus="yes">
        <source>Added %n audio file(s) · Duplicates skipped: %1</source>
        <translation>
            <numerusform>已新增 %n 個音訊檔案，略過 %1 個重複檔案。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Added %n audio file(s).</source>
        <translation>
            <numerusform>已新增 %n 個音訊檔案。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Removed %n file(s) from the queue.</source>
        <translation>
            <numerusform>已從清單移除 %n 個檔案。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Starting %n file(s) with up to %1 in parallel.</source>
        <translation>
            <numerusform>開始處理 %n 個檔案，最多同時處理 %1 個。</numerusform>
        </translation>
    </message>
    <message>
        <source>Decoding and writing</source>
        <translation>解碼與寫入</translation>
    </message>
    <message>
        <source>Committing output</source>
        <translation>提交輸出</translation>
    </message>
    <message>
        <source>%1  %2</source>
        <translation>%1  %2</translation>
    </message>
    <message numerus="yes">
        <source>%1 · %2 Hz · %3-bit · %n channel(s)
%4 sample frames · %5 bytes · Channel mask 0x%6
</source>
        <translation>
            <numerusform>%1 · %2 Hz · %3 位元 · %n 聲道
%4 個樣本框 · %5 位元組 · 聲道遮罩 0x%6
</numerusform>
        </translation>
    </message>
    <message>
        <source>&amp;File</source>
        <translation>檔案(&amp;F)</translation>
    </message>
    <message>
        <source>Add &amp;files…</source>
        <translation>新增檔案(&amp;F)…</translation>
    </message>
    <message>
        <source>Add f&amp;older…</source>
        <translation>新增資料夾(&amp;O)…</translation>
    </message>
    <message>
        <source>E&amp;xit</source>
        <translation>結束(&amp;X)</translation>
    </message>
    <message>
        <source>A batch supports up to 20,000 files.</source>
        <translation>每批最多 20000 個檔案。</translation>
    </message>
    <message>
        <source>Activity log</source>
        <translation>執行紀錄</translation>
    </message>
    <message>
        <source>Add a numeric suffix</source>
        <translation>同名時加數字尾碼</translation>
    </message>
    <message>
        <source>Audio files (*.wav *.rf64 *.bw64 *.flac *.aif *.aiff *.aifc)</source>
        <translation>音訊檔案 (*.wav *.rf64 *.bw64 *.flac *.aif *.aiff *.aifc)</translation>
    </message>
    <message>
        <source>All files (*)</source>
        <translation>所有檔案 (*)</translation>
    </message>
    <message>
        <source>Add files…</source>
        <translation>新增檔案…</translation>
    </message>
    <message>
        <source>Add folder…</source>
        <translation>新增資料夾…</translation>
    </message>
    <message>
        <source>Columns</source>
        <translation>欄位</translation>
    </message>
    <message>
        <source>Format</source>
        <translation>格式</translation>
    </message>
    <message>
        <source>Sample rate</source>
        <translation>取樣率</translation>
    </message>
    <message>
        <source>Bit depth</source>
        <translation>位元深度</translation>
    </message>
    <message>
        <source>Channels</source>
        <translation>聲道</translation>
    </message>
    <message>
        <source>Duration</source>
        <translation>長度</translation>
    </message>
    <message>
        <source>Source size</source>
        <translation>來源大小</translation>
    </message>
    <message>
        <source>Output size</source>
        <translation>輸出大小</translation>
    </message>
    <message>
        <source>Size ratio</source>
        <translation>容量比例</translation>
    </message>
    <message>
        <source>Size ratio is output file bytes divided by source file bytes for successful items. Sizes include the containers and metadata.</source>
        <translation>容量比例以驗證通過項目的輸出位元組除以來源位元組計算。容量包含容器與中繼資料。</translation>
    </message>
    <message>
        <source>Required: converted files are saved in this folder</source>
        <translation>必填：轉檔後的檔案會存到這個資料夾</translation>
    </message>
    <message>
        <source>Edit encoder settings…</source>
        <translation>編輯編碼設定…</translation>
    </message>
    <message>
        <source>Advanced encoder settings</source>
        <translation>進階編碼設定</translation>
    </message>
    <message>
        <source>Audio properties, metadata, and PCM verification results appear here.</source>
        <translation>此處顯示音訊屬性、中繼資料及 PCM 驗證結果。</translation>
    </message>
    <message>
        <source>Apply selected settings</source>
        <translation>套用選取設定</translation>
    </message>
    <message>
        <source>Audio file</source>
        <translation>音訊檔案</translation>
    </message>
    <message>
        <source>Audio information loaded.</source>
        <translation>已讀取音訊資訊。</translation>
    </message>
    <message>
        <source>Audio properties, metadata, and verification results</source>
        <translation>音訊規格、中繼資料及驗證結果</translation>
    </message>
    <message>
        <source>Audio verification</source>
        <translation>音訊驗證</translation>
    </message>
    <message>
        <source>Audio verified.</source>
        <translation>音訊驗證通過。</translation>
    </message>
    <message>
        <source>Automatic (%1)</source>
        <translation>自動（%1）</translation>
    </message>
    <message>
        <source>Batch conversion</source>
        <translation>批次轉檔</translation>
    </message>
    <message>
        <source>Benchmark</source>
        <translation>壓縮比較</translation>
    </message>
    <message>
        <source>Benchmark finished.</source>
        <translation>壓縮比較結束。</translation>
    </message>
    <message>
        <source>Benchmark report exported.</source>
        <translation>已匯出壓縮測試結果。</translation>
    </message>
    <message>
        <source>Benchmark results</source>
        <translation>壓縮比較結果</translation>
    </message>
    <message>
        <source>Benchmark source</source>
        <translation>壓縮比較來源</translation>
    </message>
    <message>
        <source>Browse…</source>
        <translation>瀏覽…</translation>
    </message>
    <message>
        <source>Cancel current operation</source>
        <translation>取消目前作業</translation>
    </message>
    <message>
        <source>Canceled</source>
        <translation>已取消</translation>
    </message>
    <message>
        <source>Canceled.</source>
        <translation>已取消。</translation>
    </message>
    <message>
        <source>Cancellation requested.</source>
        <translation>已要求取消。</translation>
    </message>
    <message>
        <source>Candidate</source>
        <translation>設定組合</translation>
    </message>
    <message>
        <source>Choose an audio file to read.</source>
        <translation>請選擇要讀取的音訊檔案。</translation>
    </message>
    <message>
        <source>Choose an audio source and any required custom profiles.</source>
        <translation>請指定比較來源與所需的自訂設定檔。</translation>
    </message>
    <message>
        <source>Choose an output folder first.</source>
        <translation>請先指定輸出資料夾。</translation>
    </message>
    <message>
        <source>Choose audio to compare</source>
        <translation>選擇要比對的音訊</translation>
    </message>
    <message>
        <source>Choose audio to verify</source>
        <translation>選擇要驗證的音訊</translation>
    </message>
    <message>
        <source>Choose FLAC Studio profiles to compare</source>
        <translation>選擇要比較的 FLAC Studio 設定檔</translation>
    </message>
    <message>
        <source>Choose folder…</source>
        <translation>選擇資料夾…</translation>
    </message>
    <message>
        <source>Choose profiles…</source>
        <translation>選擇設定檔…</translation>
    </message>
    <message>
        <source>Clear queue</source>
        <translation>清除清單</translation>
    </message>
    <message>
        <source>Color theme</source>
        <translation>顏色主題</translation>
    </message>
    <message>
        <source>Compare with (optional)</source>
        <translation>比對檔案（選填）</translation>
    </message>
    <message>
        <source>Comparison mode</source>
        <translation>比較方式</translation>
    </message>
    <message>
        <source>Compatibility mode</source>
        <translation>相容性模式</translation>
    </message>
    <message>
        <source>Compression level (0–8)</source>
        <translation>壓縮等級（0–8）</translation>
    </message>
    <message>
        <source>Conversion history</source>
        <translation>轉檔紀錄</translation>
    </message>
    <message>
        <source>Conversion queue</source>
        <translation>待轉檔清單</translation>
    </message>
    <message>
        <source>Conversion results exported.</source>
        <translation>已匯出轉檔結果。</translation>
    </message>
    <message>
        <source>CPU thread limit</source>
        <translation>CPU 執行緒上限</translation>
    </message>
    <message>
        <source>Custom profiles</source>
        <translation>自訂設定檔</translation>
    </message>
    <message>
        <source>Dark</source>
        <translation>深色</translation>
    </message>
    <message>
        <source>Encode time</source>
        <translation>編碼時間</translation>
    </message>
    <message>
        <source>Encoder settings</source>
        <translation>編碼設定</translation>
    </message>
    <message>
        <source>Encoder settings loaded.</source>
        <translation>已載入編碼設定。</translation>
    </message>
    <message>
        <source>Encoder settings saved.</source>
        <translation>已儲存編碼設定。</translation>
    </message>
    <message>
        <source>Estimated memory budget</source>
        <translation>記憶體預估配額</translation>
    </message>
    <message>
        <source>Every candidate is verified. Output sizes include metadata.</source>
        <translation>各組合會完整驗證。輸出大小含中繼資料。</translation>
    </message>
    <message>
        <source>Export benchmark</source>
        <translation>匯出壓縮比較</translation>
    </message>
    <message>
        <source>Export conversion results</source>
        <translation>匯出轉檔結果</translation>
    </message>
    <message>
        <source>Export JSON…</source>
        <translation>匯出 JSON…</translation>
    </message>
    <message>
        <source>Export last batch as JSON…</source>
        <translation>匯出最近一批 JSON…</translation>
    </message>
    <message>
        <source>Failed</source>
        <translation>失敗</translation>
    </message>
    <message>
        <source>File progress</source>
        <translation>單檔進度</translation>
    </message>
    <message>
        <source>Finishing cleanup before closing the window.</source>
        <translation>正在清理目前作業，稍後關閉視窗。</translation>
    </message>
    <message>
        <source>FLAC-Studio-batch.json</source>
        <translation>FLAC-Studio-批次.json</translation>
    </message>
    <message>
        <source>FLAC-Studio-benchmark.json</source>
        <translation>FLAC-Studio-壓縮比較.json</translation>
    </message>
    <message>
        <source>Follow Windows</source>
        <translation>跟隨 Windows</translation>
    </message>
    <message>
        <source>Include subfolders</source>
        <translation>搜尋子資料夾</translation>
    </message>
    <message>
        <source>Keep folder structure</source>
        <translation>保留子資料夾結構</translation>
    </message>
    <message>
        <source>Language</source>
        <translation>語言</translation>
    </message>
    <message>
        <source>Leave blank to use the compression level setting</source>
        <translation>留空以沿用壓縮等級</translation>
    </message>
    <message>
        <source>Light</source>
        <translation>淺色</translation>
    </message>
    <message>
        <source>Load encoder settings</source>
        <translation>載入編碼設定</translation>
    </message>
    <message>
        <source>Load profile…</source>
        <translation>載入設定檔…</translation>
    </message>
    <message>
        <source>Maximum compression</source>
        <translation>最大壓縮</translation>
    </message>
    <message>
        <source>Maximum parallel files</source>
        <translation>平行檔案上限</translation>
    </message>
    <message>
        <source>Maximum trials</source>
        <translation>最大測試次數</translation>
    </message>
    <message>
        <source>Name conflicts</source>
        <translation>同名處理</translation>
    </message>
    <message>
        <source>No audio files to add.</source>
        <translation>沒有可新增的音訊檔案。</translation>
    </message>
    <message>
        <source>Off</source>
        <translation>關閉</translation>
    </message>
    <message>
        <source>Official compression level</source>
        <translation>官方壓縮等級</translation>
    </message>
    <message>
        <source>Official levels 0–8</source>
        <translation>官方等級 0–8</translation>
    </message>
    <message>
        <source>On</source>
        <translation>開啟</translation>
    </message>
    <message>
        <source>Operation canceled.</source>
        <translation>作業已取消。</translation>
    </message>
    <message>
        <source>Operation failed: %1</source>
        <translation>操作失敗：%1</translation>
    </message>
    <message>
        <source>Output (bytes)</source>
        <translation>輸出位元組</translation>
    </message>
    <message>
        <source>Output folder</source>
        <translation>輸出資料夾</translation>
    </message>
    <message>
        <source>Output format</source>
        <translation>輸出格式</translation>
    </message>
    <message>
        <source>Output options</source>
        <translation>輸出選項</translation>
    </message>
    <message>
        <source>Output path</source>
        <translation>輸出位置</translation>
    </message>
    <message>
        <source>Output ratio</source>
        <translation>輸出比例</translation>
    </message>
    <message>
        <source>Overall progress</source>
        <translation>整體進度</translation>
    </message>
    <message>
        <source>Passed</source>
        <translation>通過</translation>
    </message>
    <message>
        <source>PCM check</source>
        <translation>逐樣本驗證</translation>
    </message>
    <message>
        <source>Pending</source>
        <translation>待處理</translation>
    </message>
    <message>
        <source>Preferences</source>
        <translation>偏好設定</translation>
    </message>
    <message>
        <source>Preparing candidates…</source>
        <translation>抽樣組合準備中…</translation>
    </message>
    <message>
        <source>Profiles selected: %1</source>
        <translation>已選擇 %1 個設定檔。</translation>
    </message>
    <message>
        <source>Queued</source>
        <translation>排隊中</translation>
    </message>
    <message>
        <source>Read audio information</source>
        <translation>讀取音訊資訊</translation>
    </message>
    <message>
        <source>Ready</source>
        <translation>就緒</translation>
    </message>
    <message>
        <source>Remove selected</source>
        <translation>移除選取</translation>
    </message>
    <message>
        <source>Drag WAV, RF64, BW64, FLAC, or AIFF files or folders here</source>
        <translation>將 WAV、RF64、BW64、FLAC 或 AIFF 檔案或資料夾拖曳到這裡</translation>
    </message>
    <message>
        <source>Report a conflict</source>
        <translation>同名時回報錯誤</translation>
    </message>
    <message>
        <source>Reset defaults</source>
        <translation>還原預設</translation>
    </message>
    <message>
        <source>Retry failed or canceled</source>
        <translation>重跑失敗或已取消項目</translation>
    </message>
    <message>
        <source>Save encoder settings as</source>
        <translation>另存編碼設定</translation>
    </message>
    <message>
        <source>Save profile as…</source>
        <translation>另存設定檔…</translation>
    </message>
    <message>
        <source>Saved (bytes)</source>
        <translation>節省位元組</translation>
    </message>
    <message>
        <source>Search for smaller output</source>
        <translation>自動搜尋較小輸出</translation>
    </message>
    <message>
        <source>Select a source folder</source>
        <translation>選擇來源資料夾</translation>
    </message>
    <message>
        <source>Select audio files</source>
        <translation>選擇音訊</translation>
    </message>
    <message>
        <source>Select smallest</source>
        <translation>選取最小輸出</translation>
    </message>
    <message>
        <source>Source file</source>
        <translation>來源檔案</translation>
    </message>
    <message>
        <source>Speed</source>
        <translation>速度</translation>
    </message>
    <message>
        <source>Start comparison</source>
        <translation>開始比較</translation>
    </message>
    <message>
        <source>Start conversion</source>
        <translation>開始轉檔</translation>
    </message>
    <message>
        <source>Start verification</source>
        <translation>開始驗證</translation>
    </message>
    <message>
        <source>Status</source>
        <translation>狀態</translation>
    </message>
    <message>
        <source>System default</source>
        <translation>跟隨系統語言</translation>
    </message>
    <message>
        <source>Task failed: %1</source>
        <translation>作業失敗：%1</translation>
    </message>
    <message>
        <source>The number of concurrent files depends on encoder threads per file and estimated buffer usage.</source>
        <translation>程式會依單檔執行緒數與緩衝區估算值，降低同時處理的檔案數。</translation>
    </message>
    <message>
        <source>The queue is limited to 20,000 files.</source>
        <translation>清單已達 20000 個檔案上限。</translation>
    </message>
    <message>
        <source>The selected benchmark settings were applied.</source>
        <translation>已套用壓縮測試選取的設定。</translation>
    </message>
    <message>
        <source>Time limit</source>
        <translation>時間上限</translation>
    </message>
    <message>
        <source>Trial limits</source>
        <translation>測試上限</translation>
    </message>
    <message>
        <source>Use default</source>
        <translation>沿用預設</translation>
    </message>
    <message>
        <source>Verification canceled.</source>
        <translation>已取消驗證。</translation>
    </message>
    <message>
        <source>Verified</source>
        <translation>驗證通過</translation>
    </message>
    <message numerus="yes">
        <source>%n file(s) · %1 waiting · %2 active · %3 verified · %4 failed · %5 canceled</source>
        <translation>
            <numerusform>共 %n 個檔案 · 等待 %1 · 處理中 %2 · 驗證通過 %3 · 失敗 %4 · 已取消 %5</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source> · %n source size(s) unknown</source>
        <translation>
            <numerusform> · %n 個來源的大小未知</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>FLAC · Level %1 · %2 · %n encoder thread(s)</source>
        <translation>
            <numerusform>FLAC · 等級 %1 · %2 · %n 個編碼執行緒</numerusform>
        </translation>
    </message>
    <message>
        <source>Verified  %1</source>
        <translation>驗證通過  %1</translation>
    </message>
    <message>
        <source>Verifying</source>
        <translation>驗證中</translation>
    </message>
    <message numerus="yes">
        <source>Batch finished. %1 of %n file(s) verified.</source>
        <translation>
            <numerusform>批次結束，%1／%n 個檔案驗證通過。</numerusform>
        </translation>
    </message>
    <message>
        <source>Working…</source>
        <translation>處理中…</translation>
    </message>
    <message>
        <source>&amp;Help</source>
        <translation>說明(&amp;H)</translation>
    </message>
    <message>
        <source>About FLAC Studio…</source>
        <translation>關於 FLAC Studio…</translation>
    </message>
    <message>
        <source>License information…</source>
        <translation>授權資訊…</translation>
    </message>
    <message>
        <source>About FLAC Studio</source>
        <translation>關於 FLAC Studio</translation>
    </message>
    <message>
        <source>Git commit: %1</source>
        <translation>Git 提交：%1</translation>
    </message>
    <message>
        <source>Unavailable</source>
        <translation>無法取得</translation>
    </message>
    <message>
        <source>Copy version information</source>
        <translation>複製版本資訊</translation>
    </message>
    <message>
        <source>License information</source>
        <translation>授權資訊</translation>
    </message>
    <message>
        <source>Software components</source>
        <translation>軟體元件</translation>
    </message>
    <message>
        <source>Component information and license text</source>
        <translation>元件資訊與授權全文</translation>
    </message>
    <message>
        <source>Copy full license text</source>
        <translation>複製授權全文</translation>
    </message>
    <message>
        <source>Included with Qt %1 (no upstream version recorded)</source>
        <translation>隨 Qt %1 提供（上游未標示版本）</translation>
    </message>
    <message>
        <source>Version: %1</source>
        <translation>版本：%1</translation>
    </message>
    <message>
        <source>License: %1</source>
        <translation>授權：%1</translation>
    </message>
    <message>
        <source>Project website: %1</source>
        <translation>專案網站：%1</translation>
    </message>
    <message>
        <source>Source code: Source ZIP supplied with this build.</source>
        <translation>原始碼：本建置版本隨附的原始碼 ZIP。</translation>
    </message>
    <message>
        <source>Corresponding source archive: %1</source>
        <translation>對應原始碼封存檔：%1</translation>
    </message>
    <message>
        <source>You may replace the Qt DLLs with compatible builds and reverse engineer this application to debug your modifications to the Qt libraries under the LGPL.</source>
        <translation>依 LGPL 條款，可用相容版本取代 Qt DLL，並為了除錯自行修改的 Qt 程式庫，對本程式進行必要的逆向工程。</translation>
    </message>
    <message>
        <source>The embedded license catalog could not be read.</source>
        <translation>無法讀取內建授權清冊。</translation>
    </message>
    <message>
        <source>&amp;Settings</source>
        <translation>設定(&amp;S)</translation>
    </message>
    <message>
        <source>Preferences…</source>
        <translation>偏好設定…</translation>
    </message>
    <message>
        <source>Audio tags</source>
        <translation>音訊標籤</translation>
    </message>
    <message>
        <source>Playable audio (*.flac *.wav *.rf64 *.bw64 *.tak)</source>
        <translation>可播放的音訊 (*.flac *.wav *.rf64 *.bw64 *.tak)</translation>
    </message>
    <message>
        <source>Drop one FLAC, WAV, RF64, BW64 or TAK file to play.</source>
        <translation>拖放一個 FLAC、WAV、RF64、BW64 或 TAK 檔案以播放。</translation>
    </message>
    <message>
        <source>Select FLAC or TAK files to edit.</source>
        <translation>選取要編輯的 FLAC 或 TAK 檔案。</translation>
    </message>
    <message>
        <source>Unsaved tag changes</source>
        <translation>尚未儲存的標籤變更</translation>
    </message>
    <message>
        <source>Open audio tags…</source>
        <translation>開啟音訊標籤…</translation>
    </message>
    <message>
        <source>Audio tags (*.flac *.tak)</source>
        <translation>音訊標籤 (*.flac *.tak)</translation>
    </message>
    <message>
        <source>TAK files (*.tak)</source>
        <translation>TAK 檔案 (*.tak)</translation>
    </message>
    <message>
        <source>Drop FLAC or TAK files to edit their tags.</source>
        <translation>拖放 FLAC 或 TAK 檔案以編輯標籤。</translation>
    </message>
    <message>
        <source>Read-only APEv2</source>
        <translation>唯讀 APEv2</translation>
    </message>
    <message>
        <source>TAK supports one front cover (3) and one back cover (4).</source>
        <translation>TAK 可各儲存一張正面封面（3）及背面封面（4）。</translation>
    </message>
    <message>
        <source>
Audio decoding and available source hash checks passed
</source>
        <translation>
音訊解碼與可用的來源雜湊檢查通過
</translation>
    </message>
    <message>
        <source>TAK source MD5 is absent.</source>
        <translation>來源 TAK 未儲存 MD5。</translation>
    </message>
    <message>
        <source>TAK source MD5 verified: %1</source>
        <translation>來源 TAK MD5 驗證通過（%1）</translation>
    </message>
    <message>
        <source>Comparison TAK MD5 is absent.</source>
        <translation>比對檔案的 TAK 未儲存 MD5。</translation>
    </message>
    <message>
        <source>Comparison TAK MD5 verified: %1</source>
        <translation>比對檔案的 TAK MD5 驗證通過（%1）</translation>
    </message>
</context>
<context>
    <name>PlaybackOutput</name>
    <message>
        <source>Playback failed: %1</source>
        <translation>播放失敗：%1</translation>
    </message>
    <message>
        <source>The audio output device disconnected. Select an available device and play again.</source>
        <translation>音訊輸出裝置已中斷連線。請選擇可用的裝置，再重新播放。</translation>
    </message>
    <message>
        <source>No audio output device is available.</source>
        <translation>目前沒有可用的音訊輸出裝置。</translation>
    </message>
    <message>
        <source>The selected audio device does not support this PCM format.</source>
        <translation>選取的音訊裝置不支援此 PCM 格式。</translation>
    </message>
    <message>
        <source>Cannot return to the beginning of the audio file.</source>
        <translation>無法返回音訊檔案的開頭。</translation>
    </message>
    <message>
        <source>Cannot start the selected audio output device.</source>
        <translation>無法啟動選取的音訊輸出裝置。</translation>
    </message>
    <message>
        <source>Audio output was interrupted. Check the selected device and play again.</source>
        <translation>音訊輸出已中斷。請檢查選取的裝置，再重新播放。</translation>
    </message>
    <message>
        <source>Writing PCM audio to the device failed.</source>
        <translation>無法將 PCM 音訊寫入裝置。</translation>
    </message>
    <message>
        <source>Playback finished.</source>
        <translation>播放完畢。</translation>
    </message>
</context>
</TS>
