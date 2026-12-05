<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="ja_JP" sourcelanguage="en_US">
<context>
    <name>StudioCli</name>
    <message>
        <source>Converting %1%</source>
        <translation>変換中 %1%</translation>
    </message>
    <message>
        <source>Verifying %1%</source>
        <translation>検証中 %1%</translation>
    </message>
    <message>
        <source>TAK source MD5 is absent.</source>
        <translation>入力 TAK ファイルに MD5 がありません。</translation>
    </message>
    <message>
        <source>TAK source MD5 verified: %1</source>
        <translation>入力 TAK の MD5 を検証しました：%1</translation>
    </message>
    <message>
        <source>TAK input requires FLAC output.</source>
        <translation>TAK 入力の出力形式は FLAC に限られます。</translation>
    </message>
    <message>
        <source>Tag values must use KEY=VALUE.</source>
        <translation>タグの値は KEY=VALUE 形式で指定してください。</translation>
    </message>
    <message>
        <source>Specify at least one tag change.</source>
        <translation>タグの変更を少なくとも1件指定してください。</translation>
    </message>
    <message>
        <source>The picture index is out of range.</source>
        <translation>画像番号が範囲外です。</translation>
    </message>
    <message>
        <source>Set a FLAC tag. Repeat the key for multiple values.</source>
        <translation>FLAC タグを設定します。複数の値には同じキーを繰り返し指定してください。</translation>
    </message>
    <message>
        <source>Append a value to a FLAC tag.</source>
        <translation>FLAC タグに値を追加します。</translation>
    </message>
    <message>
        <source>Remove all values of a FLAC tag.</source>
        <translation>指定した FLAC タグのすべての値を削除します。</translation>
    </message>
    <message>
        <source>FLAC picture type (0–20).</source>
        <translation>FLAC 画像の種類（0～20）。</translation>
    </message>
    <message>
        <source>Description for an imported FLAC picture.</source>
        <translation>取り込む FLAC 画像の説明。</translation>
    </message>
    <message>
        <source>--%1 requires true or false.</source>
        <translation>--%1 には true または false を指定してください。</translation>
    </message>
    <message>
        <source>--lang requires auto, zh-TW, ja-JP, or en-US.</source>
        <translation>--lang には auto、zh-TW、ja-JP、en-US のいずれかを指定してください。</translation>
    </message>
    <message>
        <source>%1  %2 bytes (%3%)  saved %4 bytes  %5 ms  %6×  PCM verified
</source>
        <translation>%1  %2 バイト（%3%）  %4 バイト削減  %5 ms  %6×  PCM 検証済み
</translation>
    </message>
    <message>
        <source>&lt;command&gt; [files…]</source>
        <translation>&lt;コマンド&gt; [ファイル…]</translation>
    </message>
    <message>
        <source>A batch supports up to 20,000 files.</source>
        <translation>一括処理は 20,000 件までです。</translation>
    </message>
    <message numerus="yes">
        <source>%1 Hz · %2-bit · %n channel(s) · %3 sample frames
PCM MD5  %4
PCM SHA-256  %5
</source>
        <translation>
            <numerusform>%1 Hz・%2 ビット・%n チャンネル・%3 サンプルフレーム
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
            <numerusform>%1・%2 Hz・%3 ビット・%n チャンネル・%4 サンプルフレーム
ファイルサイズ %5 バイト、チャンネルマスク 0x%6
</numerusform>
        </translation>
    </message>
    <message>
        <source>--format requires flac, wav, auto, rf64, bw64, or aiff.</source>
        <translation>--format には flac、wav、auto、rf64、bw64、aiff のいずれかを指定してください。</translation>
    </message>
    <message>
        <source>FLAC Studio lossless audio tool
  convert &lt;source&gt; &lt;output.wav|.rf64|.bw64|.flac|.aiff&gt;
  info &lt;audio&gt;
  verify &lt;audio&gt; [comparison audio]
  batch &lt;file or folder&gt;... --output-dir &lt;folder&gt;
  benchmark &lt;audio&gt; [--levels 0,5,8 | --candidate profile.json | --search]
  profile-save &lt;profile.json&gt;</source>
        <translation>FLAC Studio ロスレス音声ツール
  convert &lt;入力&gt; &lt;出力.wav|.rf64|.bw64|.flac|.aiff&gt;
  info &lt;音声&gt;
  verify &lt;音声&gt; [比較音声]
  batch &lt;ファイルまたはフォルダー&gt;... --output-dir &lt;フォルダー&gt;
  benchmark &lt;音声&gt; [--levels 0,5,8 | --candidate profile.json | --search]
  profile-save &lt;profile.json&gt;</translation>
    </message>
    <message>
        <source>Add a numeric suffix to resolve name conflicts.</source>
        <translation>同名のファイルがある場合、番号を付けます。</translation>
    </message>
    <message>
        <source>Output format: flac, wav, auto (WAV or RF64), rf64, bw64, or aiff.</source>
        <translation>出力形式は flac、wav、auto（WAV または RF64）、rf64、bw64、aiff です。</translation>
    </message>
    <message>
        <source>Batch CPU thread limit. 0 selects automatically.</source>
        <translation>一括処理の CPU スレッド上限。0 は自動です。</translation>
    </message>
    <message>
        <source>Batch output folder.</source>
        <translation>一括処理の出力フォルダー。</translation>
    </message>
    <message>
        <source>Benchmark canceled.
</source>
        <translation>圧縮比較をキャンセルしました。
</translation>
    </message>
    <message>
        <source>Benchmark time limit reached.
</source>
        <translation>圧縮比較が制限時間に達しました。
</translation>
    </message>
    <message>
        <source>Benchmark time limit.</source>
        <translation>圧縮比較の制限時間。</translation>
    </message>
    <message>
        <source>Canceled.</source>
        <translation>キャンセルしました。</translation>
    </message>
    <message>
        <source>Choose one of a level list, automatic search, or profile comparison.</source>
        <translation>レベル指定、自動探索、プロファイル比較のいずれかを指定してください。</translation>
    </message>
    <message>
        <source>Comma-separated compression levels to benchmark.</source>
        <translation>圧縮比較のレベルをカンマ区切りで指定します。</translation>
    </message>
    <message>
        <source>command</source>
        <translation>コマンド</translation>
    </message>
    <message>
        <source>Compare custom profiles. Repeat the option to add more profiles.</source>
        <translation>カスタムプロファイルを比較します。このオプションは複数回指定できます。</translation>
    </message>
    <message>
        <source>count</source>
        <translation>数</translation>
    </message>
    <message>
        <source>Decoding and available source hash checks passed.
</source>
        <translation>デコードと利用可能な入力ハッシュの検証に合格しました。
</translation>
    </message>
    <message>
        <source>Done  %1
</source>
        <translation>完了  %1
</translation>
    </message>
    <message>
        <source>Estimated batch memory budget (MiB).</source>
        <translation>一括処理に割り当てるメモリーの目安（MiB）。</translation>
    </message>
    <message>
        <source>Expected a value from %1 to %2: %3</source>
        <translation>%1～%2 の値を指定してください: %3</translation>
    </message>
    <message>
        <source>Export the benchmark report to a new JSON file.</source>
        <translation>圧縮比較のレポートを新しい JSON ファイルに出力します。</translation>
    </message>
    <message>
        <source>format</source>
        <translation>形式</translation>
    </message>
    <message>
        <source>Invalid command, argument count, or required options. Use --help for usage.</source>
        <translation>コマンド名、引数の数、または必須オプションを確認してください。使い方は --help にあります。</translation>
    </message>
    <message>
        <source>Load an encoder profile.</source>
        <translation>エンコード設定のプロファイルを読み込みます。</translation>
    </message>
    <message>
        <source>Maximum benchmark trials.</source>
        <translation>圧縮比較の最大試行回数。</translation>
    </message>
    <message>
        <source>Maximum number of concurrent files.</source>
        <translation>同時処理するファイル数の上限。</translation>
    </message>
    <message>
        <source>Message language.</source>
        <translation>メッセージの言語。</translation>
    </message>
    <message>
        <source>Operation and file paths.</source>
        <translation>処理内容とファイルのパス。</translation>
    </message>
    <message>
        <source>Output JSON.</source>
        <translation>JSON で出力します。</translation>
    </message>
    <message>
        <source>path</source>
        <translation>パス</translation>
    </message>
    <message>
        <source>Preserve the source folder structure.</source>
        <translation>入力のフォルダー構成を保持します。</translation>
    </message>
    <message>
        <source>Sample-by-sample verification passed.
</source>
        <translation>サンプル単位の照合に合格しました。
</translation>
    </message>
    <message>
        <source>Search for smaller output within the trial and time limits.</source>
        <translation>回数と時間の上限内で最小サイズの設定を探索します。</translation>
    </message>
    <message>
        <source>Search source subfolders recursively.</source>
        <translation>入力フォルダーを再帰的に検索します。</translation>
    </message>
    <message>
        <source>seconds</source>
        <translation>秒</translation>
    </message>
    <message>
        <source>Smallest output  %1
</source>
        <translation>最小の出力  %1
</translation>
    </message>
    <message>
        <source>Source: %1 bytes
</source>
        <translation>入力: %1 バイト
</translation>
    </message>
    <message>
        <source>Specify a command. Use --help for usage.</source>
        <translation>コマンドを指定してください。使い方は --help で確認できます。</translation>
    </message>
    <message>
        <source>Task failed: %1</source>
        <translation>処理に失敗しました: %1</translation>
    </message>
    <message>
        <source>trials</source>
        <translation>回数</translation>
    </message>
    <message>
        <source>Use maximum compression settings. Individual options can override them.</source>
        <translation>最大圧縮の設定を適用します。個別のオプションで上書きできます。</translation>
    </message>
    <message>
        <source>value</source>
        <translation>値</translation>
    </message>
    <message>
        <source>Verified and saved %1
</source>
        <translation>検証して保存しました: %1
</translation>
    </message>
    <message>
        <source>TAK input supports FLAC, WAV, RF64, and BW64 output.</source>
        <translation>TAK 入力は FLAC、WAV、RF64、BW64 に出力できます。</translation>
    </message>
    <message>
        <source>Set an audio tag. Repeat the key for multiple values.</source>
        <translation>オーディオタグを設定します。複数の値には同じキーを指定してください。</translation>
    </message>
    <message>
        <source>Append a value to an audio tag.</source>
        <translation>オーディオタグに値を追加します。</translation>
    </message>
    <message>
        <source>Remove all values of an audio tag.</source>
        <translation>オーディオタグのすべての値を削除します。</translation>
    </message>
    <message>
        <source>Picture type (FLAC 0–20, TAK 3 or 4).</source>
        <translation>画像の種類（FLAC は 0–20、TAK は 3 または 4）。</translation>
    </message>
    <message>
        <source>Description for an imported picture.</source>
        <translation>インポートする画像の説明。</translation>
    </message>
    <message>
        <source>Comparison TAK MD5 is absent.</source>
        <translation>比較対象の TAK に MD5 がありません。</translation>
    </message>
    <message>
        <source>Comparison TAK MD5 verified: %1</source>
        <translation>比較対象の TAK の MD5 検証に成功しました（%1）。</translation>
    </message>
</context>
<context>
    <name>StudioCore</name>
    <message>
        <source>TAK support is disabled in this build.</source>
        <translation>このビルドでは TAK のサポートが無効です。</translation>
    </message>
    <message>
        <source>TAK conversion supports FLAC output only.</source>
        <translation>TAK 変換の出力形式は FLAC のみです。</translation>
    </message>
    <message>
        <source>TAK support is unavailable: %1</source>
        <translation>TAK を利用できません：%1</translation>
    </message>
    <message>
        <source>The TAK APEv2 tag could not be read completely.</source>
        <translation>TAK の APEv2 タグを完全に読み取れませんでした。</translation>
    </message>
    <message>
        <source>TAK APEv2 field %1 could not be preserved.</source>
        <translation>TAK APEv2 のフィールド %1 を保持できませんでした。</translation>
    </message>
    <message>
        <source>Playback supports FLAC and integer PCM WAV, RF64 or BW64.</source>
        <translation>FLAC と整数 PCM の WAV、RF64、BW64 を再生できます。</translation>
    </message>
    <message>
        <source>The FLAC metadata edit is invalid or exceeds a size limit.</source>
        <translation>FLAC メタデータの編集内容が無効か、サイズの上限を超えています。</translation>
    </message>
    <message>
        <source>Choose a valid JPEG or PNG within the cover size limit.</source>
        <translation>サイズ上限内の有効な JPEG または PNG を選択してください。</translation>
    </message>
    <message>
        <source>Metadata editing requires native FLAC.</source>
        <translation>メタデータの編集にはネイティブ FLAC ファイルが必要です。</translation>
    </message>
    <message>
        <source>The selected FLAC picture no longer exists.</source>
        <translation>選択した FLAC 画像は存在しません。</translation>
    </message>
    <message>
        <source>The FLAC picture does not contain embedded image bytes.</source>
        <translation>この FLAC 画像項目に埋め込み画像データはありません。</translation>
    </message>
    <message>
        <source>Choose a new .flac file for the edited copy.</source>
        <translation>編集したコピーには新しい .flac ファイルを指定してください。</translation>
    </message>
    <message>
        <source>The source FLAC metadata changed. Open it again before saving.</source>
        <translation>元の FLAC メタデータが変更されました。開き直してから保存してください。</translation>
    </message>
    <message>
        <source>The edited FLAC audio bytes differ from the source.</source>
        <translation>編集後の FLAC の音声データが元のファイルと異なります。</translation>
    </message>
    <message>
        <source>The RF64 or BW64 ds64 chunk is missing or invalid.</source>
        <translation>RF64 または BW64 の ds64 チャンクが存在しないか、無効です。</translation>
    </message>
    <message>
        <source>BWF or ADM metadata will not be copied.</source>
        <translation>BWF または ADM のメタデータはコピーされません。</translation>
    </message>
    <message>
        <source>The WAV output exceeds the supported file offset range.</source>
        <translation>WAV 出力が対応するファイルオフセットの範囲を超えています。</translation>
    </message>
    <message>
        <source>WAV (automatic)</source>
        <translation>WAV（自動）</translation>
    </message>
    <message>
        <source>The output extension does not match the selected format.</source>
        <translation>出力拡張子が選択した形式に対応していません。</translation>
    </message>
    <message>
        <source>There is not enough free disk space for the output.</source>
        <translation>出力を保存するディスクの空き容量が不足しています。</translation>
    </message>
    <message>
        <source>The source exceeds the FLAC STREAMINFO sample count limit.</source>
        <translation>入力が FLAC STREAMINFO のサンプル数上限を超えています。</translation>
    </message>
    <message>
        <source>FLAC comments or pictures are malformed or exceed the metadata limits.</source>
        <translation>FLAC のコメントまたは画像が不正か、メタデータの上限を超えています。</translation>
    </message>
    <message>
        <source>Some source metadata is unsupported, invalid, or exceeds a limit and was omitted.</source>
        <translation>未対応、不正、または上限を超えた入力メタデータは省略されました。</translation>
    </message>
    <message>
        <source>ID3 and native text disagree. The differing native values were retained in separate tags.</source>
        <translation>ID3 とコンテナー固有のテキストが異なります。異なる値は別のタグに保持されました。</translation>
    </message>
    <message>
        <source>Native text that is an ASCII-downgraded copy of ID3 was skipped.</source>
        <translation>コンテナー固有のテキストは ID3 を ASCII に変換した複製のため、省略しました。</translation>
    </message>
    <message>
        <source>The metadata preview shows at most 128 text tags.</source>
        <translation>メタデータのプレビューには最大 128 個のテキストタグが表示されます。</translation>
    </message>
    <message>
        <source>Some FLAC tags or blocks have no destination mapping or exceed a limit and were omitted.</source>
        <translation>出力形式に対応しないか上限を超えた FLAC のタグやブロックは省略されました。</translation>
    </message>
    <message>
        <source>The destination metadata exceeds the conversion limit.</source>
        <translation>出力メタデータが変換の上限を超えています。</translation>
    </message>
    <message>
        <source>ID3 stores the original picture bytes, but has no fields for FLAC picture dimensions, depth, or palette size.</source>
        <translation>ID3 に元の画像データを保持しました。FLAC の画像サイズ、色深度、パレットの大きさに対応する ID3 フィールドはありません。</translation>
    </message>
    <message>
        <source>Pictures with identical descriptions were retained. Some ID3 readers may show only one.</source>
        <translation>説明が同じ画像を保持しました。一部の ID3 リーダーでは 1 枚だけ表示される場合があります。</translation>
    </message>
    <message>
        <source>0 lets libFLAC choose. Enter 5–15 to set it explicitly. Higher precision can require more bits for coefficients.</source>
        <translation>0 で libFLAC が自動選択します。明示する場合は 5～15 を指定します。精度を上げると係数のビット数が増えることがあります。</translation>
    </message>
    <message>
        <source>0–15, default 0. The effective order depends on the block size, predictor order, and maximum partition order.</source>
        <translation>0～15（既定値は 0）。実際の次数はブロックサイズ、予測次数、分割次数の最大値で決まります。</translation>
    </message>
    <message>
        <source>0–15, inherited from the compression level by default. The Subset limit is 8.</source>
        <translation>0～15（既定では圧縮レベルに従います）。Subset の上限は 8 です。</translation>
    </message>
    <message>
        <source>0–16777215. 0 removes padding. Defaults to retaining source FLAC padding or allocating 8192 bytes for WAV sources.</source>
        <translation>0～16777215。0 で削除します。既定では入力 FLAC のパディングを保持し、WAV 入力には 8192 バイトを確保します。</translation>
    </message>
    <message>
        <source>0–32, inherited from the compression level by default. 0 uses fixed predictors only. The Subset limit at 48 kHz or lower is 12.</source>
        <translation>0～32（既定では圧縮レベルに従います）。0 は固定予測のみです。48 kHz 以下の Subset では上限が 12 です。</translation>
    </message>
    <message>
        <source>0–3600. 0 removes the seek table. Defaults to rebuilding FLAC seek points or indexing WAV sources every 10 seconds.</source>
        <translation>0～3600。0 でシークテーブルを削除します。既定では FLAC のシークポイントを再作成し、WAV 入力は 10 秒ごとに索引を付けます。</translation>
    </message>
    <message>
        <source>0–8, default 5. Higher levels usually produce smaller files and take longer to encode.</source>
        <translation>0～8（既定値は 5）。一般に値が大きいほどファイルは小さくなり、エンコードに時間がかかります。</translation>
    </message>
    <message>
        <source>1–16, default 1. More threads can speed up larger files and use more memory. Batches share the total thread budget.</source>
        <translation>1～16（既定値は 1）。大きなファイルを高速化できる一方、メモリー使用量が増えます。一括処理には合計スレッド数の上限があります。</translation>
    </message>
    <message>
        <source>A batch must contain 1–20,000 audio files.</source>
        <translation>一括処理には 1～20,000 件の音声ファイルを指定してください。</translation>
    </message>
    <message>
        <source>Some diagnostics were omitted from this batch result.</source>
        <translation>このバッチ結果では一部の診断情報を省略しました。</translation>
    </message>
    <message>
        <source>A benchmark needs at least one candidate, with limits of 1–64 trials and 1–3600 seconds.</source>
        <translation>比較には設定が 1 件以上必要です。試行回数は 1～64 回、制限時間は 1～3600 秒で指定してください。</translation>
    </message>
    <message>
        <source>A FLAC metadata block is incomplete or duplicated.</source>
        <translation>FLAC のメタデータブロックが不完全または重複しています。</translation>
    </message>
    <message>
        <source>A source seek point beyond the end of the audio was skipped.</source>
        <translation>音声の終端を超える入力のシークポイントを除外しました。</translation>
    </message>
    <message>
        <source>Some text tags exceed the FLAC comment block limit and were omitted.</source>
        <translation>FLAC のコメントブロックの上限を超えたテキストタグは省略されました。</translation>
    </message>
    <message>
        <source>Some pictures exceed the FLAC picture block limit and were omitted.</source>
        <translation>FLAC の画像ブロックの上限を超えた画像は省略されました。</translation>
    </message>
    <message>
        <source>A WAV chunk extends past the end of the file.</source>
        <translation>WAV チャンクがファイルの終端を超えています。</translation>
    </message>
    <message>
        <source>A WAV chunk header is incomplete or there are too many chunks.</source>
        <translation>WAV のチャンクヘッダーが不完全か、チャンク数が多すぎます。</translation>
    </message>
    <message>
        <source>An LPC order of 0 disables window functions and LPC model search.</source>
        <translation>LPC 次数が 0 の場合、窓関数と LPC モデル探索は無効になります。</translation>
    </message>
    <message>
        <source>APPLICATION (ID %1) was preserved as-is. Timing or offset data in this block is defined by the original application.</source>
        <translation>APPLICATION（ID %1）はそのまま保持しました。内部の時刻やオフセットの意味は作成元のアプリケーションが定義します。</translation>
    </message>
    <message>
        <source>Block %1 · exhaustive LPC</source>
        <translation>ブロック %1・LPC 全探索</translation>
    </message>
    <message>
        <source>Block %1 · QLP search</source>
        <translation>ブロック %1・QLP 精度探索</translation>
    </message>
    <message>
        <source>Block size</source>
        <translation>ブロックサイズ</translation>
    </message>
    <message>
        <source>Canceled.</source>
        <translation>キャンセルしました。</translation>
    </message>
    <message>
        <source>Cannot allocate FLAC metadata.</source>
        <translation>FLAC メタデータ用のメモリーを確保できません。</translation>
    </message>
    <message>
        <source>Cannot apply the FLAC encoder settings.</source>
        <translation>FLAC のエンコード設定を適用できません。</translation>
    </message>
    <message>
        <source>Cannot safely access folder %1 (Windows error %2).</source>
        <translation>フォルダー %1 に安全にアクセスできません（Windows エラー %2）。</translation>
    </message>
    <message>
        <source>Cannot enumerate the source folder safely.</source>
        <translation>入力フォルダーを安全に列挙できません。</translation>
    </message>
    <message>
        <source>Cannot commit the verified output. The destination may already exist (Windows error %1).</source>
        <translation>検証済みの出力を確定できません。出力先がすでに存在する可能性があります（Windows エラー %1）。</translation>
    </message>
    <message>
        <source>Cannot create a file descriptor.</source>
        <translation>ファイル記述子を作成できません。</translation>
    </message>
    <message>
        <source>Cannot create a temporary benchmark folder.</source>
        <translation>比較用の一時フォルダーを作成できません。</translation>
    </message>
    <message>
        <source>Cannot create a temporary file in the output folder (Windows error %1).</source>
        <translation>出力フォルダーに一時ファイルを作成できません（Windows エラー %1）。</translation>
    </message>
    <message>
        <source>Cannot create FLAC metadata.</source>
        <translation>FLAC メタデータを作成できません。</translation>
    </message>
    <message>
        <source>Cannot create the FLAC decoder.</source>
        <translation>FLAC デコーダーを作成できません。</translation>
    </message>
    <message>
        <source>Cannot create the FLAC encoder.</source>
        <translation>FLAC エンコーダーを作成できません。</translation>
    </message>
    <message>
        <source>AIFF-C is supported for input only.</source>
        <translation>AIFF-C は入力専用です。</translation>
    </message>
    <message>
        <source>Cannot find an available output name.</source>
        <translation>使用可能な出力ファイル名を割り当てられません。</translation>
    </message>
    <message>
        <source>Cannot finish writing the temporary file: %1</source>
        <translation>一時ファイルへの書き込みを完了できません: %1</translation>
    </message>
    <message>
        <source>Cannot initialize the FLAC decoder: %1</source>
        <translation>FLAC デコーダーを初期化できません: %1</translation>
    </message>
    <message>
        <source>Cannot open source file %1 (Windows error %2).</source>
        <translation>入力ファイル %1 を開けません（Windows エラー %2）。</translation>
    </message>
    <message>
        <source>Cannot open the file stream: %1</source>
        <translation>ファイルストリームを開けません: %1</translation>
    </message>
    <message>
        <source>Cannot read the FLAC metadata block.</source>
        <translation>FLAC のメタデータブロックを読み込めません。</translation>
    </message>
    <message>
        <source>Cannot read the profile, or it exceeds 64 KiB.</source>
        <translation>設定プロファイルを読み込めないか、64 KiB を超えています。</translation>
    </message>
    <message>
        <source>Cannot remove the temporary benchmark file.</source>
        <translation>比較用の一時ファイルを削除できません。</translation>
    </message>
    <message>
        <source>Cannot retain the committed output file.</source>
        <translation>確定した出力ファイルを保持できません。</translation>
    </message>
    <message>
        <source>Cannot seek in the file: %1</source>
        <translation>ファイルの位置を移動できません: %1</translation>
    </message>
    <message>
        <source>Cannot set metadata for the FLAC output.</source>
        <translation>FLAC 出力のメタデータを設定できません。</translation>
    </message>
    <message>
        <source>Cannot verify the FLAC stream boundary.</source>
        <translation>FLAC ストリームの終端を検証できません。</translation>
    </message>
    <message>
        <source>Cannot write the verified output to disk.</source>
        <translation>検証済みの出力をディスクに書き込めません。</translation>
    </message>
    <message>
        <source>Choose a .json file that does not already exist.</source>
        <translation>まだ存在しない .json ファイルを指定してください。</translation>
    </message>
    <message>
        <source>Choose a valid folder.</source>
        <translation>有効なフォルダーを指定してください。</translation>
    </message>
    <message>
        <source>Compression level</source>
        <translation>圧縮レベル</translation>
    </message>
    <message>
        <source>Corrupt FLAC stream: %1</source>
        <translation>FLAC ストリームが破損しています: %1</translation>
    </message>
    <message>
        <source>Current settings</source>
        <translation>現在の設定</translation>
    </message>
    <message>
        <source>Decoded PCM MD5 differs from the FLAC STREAMINFO value.</source>
        <translation>デコードした PCM の MD5 が FLAC STREAMINFO の値と一致しません。</translation>
    </message>
    <message>
        <source>Encoder option requires text: %1</source>
        <translation>エンコード設定には文字列が必要です: %1</translation>
    </message>
    <message>
        <source>Encoder option requires true or false: %1</source>
        <translation>エンコード設定には true または false が必要です: %1</translation>
    </message>
    <message>
        <source>Encoder option value is out of range: %1</source>
        <translation>エンコード設定の値が範囲外です: %1</translation>
    </message>
    <message>
        <source>Encoder threads per file</source>
        <translation>ファイルごとのエンコードスレッド数</translation>
    </message>
    <message>
        <source>Exhaustive model search</source>
        <translation>予測モデルの全探索</translation>
    </message>
    <message>
        <source>Extra RIFF chunks from the WAV will not be copied.</source>
        <translation>WAV の追加 RIFF チャンクはコピーされません。</translation>
    </message>
    <message>
        <source>FLAC decoding failed or frame properties differ: %1</source>
        <translation>FLAC のデコードに失敗したか、フレームの仕様が一致しません: %1</translation>
    </message>
    <message>
        <source>FLAC encoding or Encoder Verify failed: %1</source>
        <translation>FLAC のエンコードまたは Encoder Verify に失敗しました: %1</translation>
    </message>
    <message>
        <source>FLAC metadata is incomplete, exceeds a resource limit, or has invalid STREAMINFO.</source>
        <translation>FLAC メタデータが不完全か、上限を超えているか、STREAMINFO が無効です。</translation>
    </message>
    <message>
        <source>FLAC STREAMINFO MD5 verification failed.</source>
        <translation>FLAC STREAMINFO の MD5 検証に失敗しました。</translation>
    </message>
    <message>
        <source>Inherited from the compression level. Requires mid-side stereo and may reduce processing time.</source>
        <translation>圧縮レベルに従います。ミッドサイドステレオが必要です。処理時間を短縮できる場合があります。</translation>
    </message>
    <message>
        <source>Inherited from the compression level. Tries coding the sum and difference of stereo channels. PCM remains lossless.</source>
        <translation>圧縮レベルに従います。ステレオの和信号と差信号による符号化を試します。PCM は完全に復元できます。</translation>
    </message>
    <message>
        <source>Invalid file path: %1</source>
        <translation>ファイルのパスが無効です: %1</translation>
    </message>
    <message>
        <source>Invalid partition count or number of arguments for the window function: %1</source>
        <translation>窓関数の分割数または引数の数が無効です: %1</translation>
    </message>
    <message>
        <source>Level %1</source>
        <translation>レベル %1</translation>
    </message>
    <message>
        <source>Level 8</source>
        <translation>レベル 8</translation>
    </message>
    <message>
        <source>libFLAC 1.5.0 requires fewer than 32 expanded functions for a multi-window specification.</source>
        <translation>libFLAC 1.5.0 では複数の窓関数を展開した結果が 32 個未満である必要があります。</translation>
    </message>
    <message>
        <source>Limit minimum bitrate</source>
        <translation>最低ビットレートを制限</translation>
    </message>
    <message>
        <source>Loose mid-side stereo</source>
        <translation>緩いミッドサイド判定</translation>
    </message>
    <message>
        <source>LPC window functions</source>
        <translation>LPC の窓関数</translation>
    </message>
    <message>
        <source>Maximum LPC order</source>
        <translation>最大 LPC 次数</translation>
    </message>
    <message>
        <source>Maximum Rice partition order</source>
        <translation>Rice 分割次数の最大値</translation>
    </message>
    <message>
        <source>Mid-side stereo</source>
        <translation>ミッドサイドステレオ</translation>
    </message>
    <message>
        <source>Minimum Rice partition order</source>
        <translation>Rice 分割次数の最小値</translation>
    </message>
    <message>
        <source>More than 32 FLAC window functions were specified.</source>
        <translation>FLAC 窓関数が 32 個を超えています。</translation>
    </message>
    <message>
        <source>Off by default. Avoids using only constant subframes for all-silent frames, increasing the size of silent sections.</source>
        <translation>既定ではオフです。無音フレームが定数サブフレームだけになるのを防ぐため、無音区間の容量が増えます。</translation>
    </message>
    <message>
        <source>Off by default. Searching several coefficient precisions takes longer and selects the precision automatically.</source>
        <translation>既定ではオフです。複数の係数精度を試して自動選択するため、エンコードに時間がかかります。</translation>
    </message>
    <message>
        <source>Off by default. Tries more LPC models to reduce size and typically takes much longer.</source>
        <translation>既定ではオフです。容量を抑えるためにより多くの LPC モデルを試すので、通常は処理時間が大幅に増えます。</translation>
    </message>
    <message>
        <source>On by default. libFLAC decodes as it encodes to verify the result, which takes extra time. The completed file is still decoded and compared separately.</source>
        <translation>既定ではオンです。libFLAC はエンコード中にデコードして結果を検証するため、処理時間が増えます。完成後のデコードと照合も行います。</translation>
    </message>
    <message>
        <source>On by default. Limits some parameters and channel layouts for streaming compatibility.</source>
        <translation>既定ではオンです。ストリーミングの互換性を確保するため、一部のパラメーターとチャンネル構成を制限します。</translation>
    </message>
    <message>
        <source>Only integer PCM in WAVE_FORMAT_EXTENSIBLE is supported.</source>
        <translation>WAVE_FORMAT_EXTENSIBLE では整数 PCM に対応しています。</translation>
    </message>
    <message>
        <source>Only integer PCM is supported. Multichannel WAV requires a standard channel mask.</source>
        <translation>整数 PCM に対応しています。マルチチャンネル WAV には標準のチャンネルマスクが必要です。</translation>
    </message>
    <message>
        <source>Output metadata exceeds 32 MiB or the block-count limit. Reduce padding or seek points.</source>
        <translation>出力メタデータが 32 MiB またはブロック数の上限を超えています。パディングやシークポイントを減らしてください。</translation>
    </message>
    <message>
        <source>Padding bytes</source>
        <translation>パディング（バイト）</translation>
    </message>
    <message>
        <source>PCM container padding in the WAV contains nonzero bits.</source>
        <translation>WAV の PCM コンテナーのパディングに 0 以外のビットがあります。</translation>
    </message>
    <message>
        <source>PCM differs at frame %1, channel %2 (starting at 1).</source>
        <translation>PCM が一致しません（フレーム %1、チャンネル %2、番号は 1 から）。</translation>
    </message>
    <message>
        <source>PCM hashes do not match.</source>
        <translation>PCM のハッシュが一致しません。</translation>
    </message>
    <message>
        <source>Placeholders in the source seek table were skipped.</source>
        <translation>入力のシークテーブルのプレースホルダーを除外しました。</translation>
    </message>
    <message>
        <source>Processing failed: %1</source>
        <translation>処理に失敗しました: %1</translation>
    </message>
    <message>
        <source>QLP coefficient precision</source>
        <translation>QLP 係数の精度</translation>
    </message>
    <message>
        <source>Read failed or the audio file is truncated.</source>
        <translation>読み込みに失敗したか、音声ファイルが途中で切れています。</translation>
    </message>
    <message>
        <source>Supported audio formats are integer PCM WAV, RF64, BW64, AIFF, AIFF-C (NONE or sowt), and native FLAC.</source>
        <translation>整数 PCM の WAV、RF64、BW64、AIFF、AIFF-C（NONE または sowt）とネイティブ FLAC に対応しています。</translation>
    </message>
    <message>
        <source>Sample rate, bit depth, channel count, or channel order differs.</source>
        <translation>サンプリングレート、ビット深度、チャンネル数、またはチャンネルの順序が異なります。</translation>
    </message>
    <message>
        <source>The output extension must be .flac, .wav, .rf64, .bw64, .aiff, or .aif.</source>
        <translation>出力拡張子は .flac、.wav、.rf64、.bw64、.aiff、.aif のいずれかにしてください。</translation>
    </message>
    <message>
        <source>The input and output formats must differ, except for FLAC recompression.</source>
        <translation>入力と出力には異なる形式を指定してください。FLAC は同じ形式で再圧縮できます。</translation>
    </message>
    <message>
        <source>Samples per channel in each block. Use 0 for automatic selection or enter 16–65535. The Subset adds further limits.</source>
        <translation>各ブロックの 1 チャンネルあたりのサンプル数です。0 で自動、または 16～65535 を指定します。Subset には追加の制限があります。</translation>
    </message>
    <message>
        <source>Search QLP precision</source>
        <translation>QLP 精度を探索</translation>
    </message>
    <message>
        <source>Seek interval (seconds)</source>
        <translation>シーク間隔（秒）</translation>
    </message>
    <message>
        <source>Separate functions with semicolons as in hann;tukey(0.5). The compression level sets the default. More functions use more memory and processing time.</source>
        <translation>hann;tukey(0.5) のようにセミコロンで区切ります。既定では圧縮レベルに従います。関数を増やすとメモリー使用量と処理時間が増えます。</translation>
    </message>
    <message>
        <source>Source: %1</source>
        <translation>入力: %1</translation>
    </message>
    <message>
        <source>Specify 1–64 advanced profiles.</source>
        <translation>詳細設定のプロファイルを 1～64 件指定してください。</translation>
    </message>
    <message>
        <source>The audio source must be a regular file.</source>
        <translation>入力音声には通常のファイルを指定してください。</translation>
    </message>
    <message>
        <source>The CPU or memory budget cannot accommodate one conversion. Adjust the batch limits or encoder settings.</source>
        <translation>CPU またはメモリーの割り当てが変換 1 件分に達していません。一括処理の上限またはエンコード設定を調整してください。</translation>
    </message>
    <message>
        <source>The file system cannot guarantee temporary file cleanup (Windows error %1).</source>
        <translation>ファイルシステムは一時ファイルの削除を保証できません（Windows エラー %1）。</translation>
    </message>
    <message>
        <source>The files have different total sample counts.</source>
        <translation>2 つのファイルの総サンプル数が異なります。</translation>
    </message>
    <message>
        <source>The FLAC channel-mask tag is invalid or duplicated.</source>
        <translation>FLAC のチャンネルマスクタグが無効または重複しています。</translation>
    </message>
    <message>
        <source>The FLAC encoder settings are incompatible with the audio format: %1</source>
        <translation>FLAC のエンコード設定が音声形式に対応していません: %1</translation>
    </message>
    <message>
        <source>The FLAC stream ends with bytes that cannot be decoded completely.</source>
        <translation>FLAC ストリームの末尾に完全にデコードできないデータがあります。</translation>
    </message>
    <message>
        <source>The FLAC STREAMINFO audio properties are invalid.</source>
        <translation>FLAC STREAMINFO の音声仕様が無効です。</translation>
    </message>
    <message>
        <source>The metadata preview shows at most 128 Vorbis tags.</source>
        <translation>メタデータのプレビューには Vorbis タグを最大 128 件表示します。</translation>
    </message>
    <message>
        <source>The minimum Rice partition order cannot exceed the maximum. Loose mid-side requires mid-side stereo.</source>
        <translation>Rice 分割次数の最小値は最大値以下にしてください。緩いミッドサイドにはミッドサイドステレオが必要です。</translation>
    </message>
    <message>
        <source>The operation reached its time limit.</source>
        <translation>処理が制限時間に達しました。</translation>
    </message>
    <message>
        <source>The output exceeds the RIFF WAV size limit. Choose automatic WAV, RF64, or BW64.</source>
        <translation>出力が RIFF WAV のサイズ上限を超えています。自動 WAV、RF64、BW64 のいずれかを選択してください。</translation>
    </message>
    <message>
        <source>The output name already exists or conflicts with another queued file.</source>
        <translation>同名の出力ファイルが存在するか、キュー内の別の項目と名前が重複しています。</translation>
    </message>
    <message>
        <source>The output path is invalid or already exists: %1</source>
        <translation>出力先が無効か、すでに存在します: %1</translation>
    </message>
    <message>
        <source>The profile must be a version 1 FLAC Studio JSON file.</source>
        <translation>設定プロファイルにはバージョン 1 の FLAC Studio JSON ファイルを指定してください。</translation>
    </message>
    <message>
        <source>The relative source folder name is invalid.</source>
        <translation>入力フォルダーの相対パスが無効です。</translation>
    </message>
    <message>
        <source>The RIFF/WAVE header or file length is invalid.</source>
        <translation>RIFF/WAVE ヘッダーまたはファイルの長さが無効です。</translation>
    </message>
    <message>
        <source>The seek table is limited to 65,536 points. The actual interval will be longer than requested.</source>
        <translation>シークテーブルを 65,536 ポイントに制限しました。実際の間隔は設定より長くなります。</translation>
    </message>
    <message>
        <source>The source channel-mask tag matches the FLAC default.</source>
        <translation>入力のチャンネルマスクタグは FLAC の既定値と一致します。</translation>
    </message>
    <message>
        <source>The source file was not found.</source>
        <translation>入力ファイルが見つかりません。</translation>
    </message>
    <message>
        <source>The source FLAC has no STREAMINFO MD5.</source>
        <translation>入力 FLAC に STREAMINFO の MD5 がありません。</translation>
    </message>
    <message>
        <source>The source folder contains more than 20,000 entries. Narrow the search.</source>
        <translation>入力フォルダーに 20,000 件を超える項目があります。検索範囲を絞ってください。</translation>
    </message>
    <message>
        <source>The source has no total sample count. A fixed-interval seek table was not created.</source>
        <translation>入力に総サンプル数がないため、固定間隔のシークテーブルを作成しませんでした。</translation>
    </message>
    <message>
        <source>The source is not stereo. Mid-side settings were skipped.</source>
        <translation>入力がステレオではないため、ミッドサイド設定を適用しませんでした。</translation>
    </message>
    <message>
        <source>The source seek table is invalid or exceeds 65,536 points. Rebuilding it at 10-second intervals.</source>
        <translation>入力のシークテーブルは無効か、65,536 ポイントを超えています。10 秒間隔で再作成します。</translation>
    </message>
    <message>
        <source>The source uses a custom channel layout. Disable Streamable Subset to preserve it.</source>
        <translation>入力には独自のチャンネル構成があります。保持するには Streamable Subset を無効にしてください。</translation>
    </message>
    <message>
        <source>The speaker count in the WAV channel mask differs from the channel count.</source>
        <translation>WAV チャンネルマスクのスピーカー数とチャンネル数が一致しません。</translation>
    </message>
    <message>
        <source>The total sample count in FLAC STREAMINFO differs from the decoded count.</source>
        <translation>FLAC STREAMINFO の総サンプル数がデコード結果と一致しません。</translation>
    </message>
    <message>
        <source>The WAV fmt chunk is duplicated or incomplete.</source>
        <translation>WAV の fmt チャンクが重複または不完全です。</translation>
    </message>
    <message>
        <source>The WAV has no PCM data or the data is not aligned to a sample frame.</source>
        <translation>WAV に PCM データがないか、データがサンプルフレームの境界に揃っていません。</translation>
    </message>
    <message>
        <source>The WAV LIST chunk is incomplete.</source>
        <translation>WAV の LIST チャンクが不完全です。</translation>
    </message>
    <message>
        <source>The WAV PCM format, sample rate, bit depth, or alignment is invalid.</source>
        <translation>WAV の PCM 形式、サンプリングレート、ビット深度、またはブロック境界が無効です。</translation>
    </message>
    <message>
        <source>This candidate differs in PCM SHA-256 from earlier trials.</source>
        <translation>この設定の PCM SHA-256 が前の試行と一致しません。</translation>
    </message>
    <message>
        <source>This libFLAC build cannot use the requested encoder thread count.</source>
        <translation>この libFLAC ビルドでは指定のエンコードスレッド数を使用できません。</translation>
    </message>
    <message>
        <source>Unknown block %1</source>
        <translation>不明なブロック %1</translation>
    </message>
    <message>
        <source>Unknown encoder option: %1</source>
        <translation>不明なエンコード設定です: %1</translation>
    </message>
    <message>
        <source>Unknown FLAC metadata block %1 was not retained.</source>
        <translation>不明な FLAC メタデータブロック %1 は保持されませんでした。</translation>
    </message>
    <message>
        <source>Unsupported FLAC window function: %1</source>
        <translation>対応していない FLAC 窓関数です: %1</translation>
    </message>
    <message>
        <source>Vorbis tags were retained. The encoder identification string was updated to the current libFLAC.</source>
        <translation>Vorbis タグを保持し、エンコーダー識別文字列を現在の libFLAC のものに更新しました。</translation>
    </message>
    <message>
        <source>WAV audio lists (wavl) are unsupported.</source>
        <translation>WAV の音声リスト（wavl）には対応していません。</translation>
    </message>
    <message>
        <source>WAV cannot preserve this FLAC layout with unassigned channels.</source>
        <translation>割り当てのないチャンネルを含むこの FLAC のチャンネル構成は、WAV で保持できません。</translation>
    </message>
    <message>
        <source>WAV files with more than one data chunk are unsupported.</source>
        <translation>data チャンクが複数ある WAV には対応していません。</translation>
    </message>
    <message>
        <source>Window function value is out of range: %1</source>
        <translation>窓関数の値が範囲外です: %1</translation>
    </message>
    <message>
        <source>Window functions must contain 1–2048 characters.</source>
        <translation>窓関数は 1～2048 文字で指定してください。</translation>
    </message>
    <message>
        <source>Write failed: %1</source>
        <translation>書き込みに失敗しました: %1</translation>
    </message>
    <message>
        <source>The AIFF chunk structure or file length is invalid.</source>
        <translation>AIFF のチャンク構造またはファイル長が無効です。</translation>
    </message>
    <message>
        <source>AIFF requires a known mono, stereo, or left/right/center channel layout.</source>
        <translation>AIFF には既知のモノラル、ステレオ、または左／右／中央のチャンネル配置が必要です。</translation>
    </message>
    <message>
        <source>The output exceeds the 32-bit AIFF chunk size limit.</source>
        <translation>出力が AIFF の 32 ビットチャンクサイズ上限を超えています。</translation>
    </message>
    <message>
        <source>The AIFF sample rate must be a supported positive integer in Hz.</source>
        <translation>AIFF のサンプルレートには対応範囲内の正の整数（Hz）が必要です。</translation>
    </message>
    <message>
        <source>The AIFF SSND offset exceeds its chunk.</source>
        <translation>AIFF の SSND オフセットがチャンクの範囲を超えています。</translation>
    </message>
    <message>
        <source>The AIFF-C format version is not supported.</source>
        <translation>この AIFF-C 形式バージョンには対応していません。</translation>
    </message>
    <message>
        <source>AIFF sound data length differs from its declared sample count.</source>
        <translation>AIFF の音声データ長がヘッダーのサンプル数と一致しません。</translation>
    </message>
    <message>
        <source>Some AIFF chunks or text tags have no portable mapping and will not be retained.</source>
        <translation>他の形式に対応しない一部の AIFF チャンクやテキストタグは保持されません。</translation>
    </message>
    <message>
        <source>PCM container padding in the AIFF contains nonzero bits.</source>
        <translation>AIFF の PCM コンテナーのパディングビットにゼロ以外の値があります。</translation>
    </message>
    <message>
        <source>AIFF supports integer PCM with 4 to 32 valid bits in this application.</source>
        <translation>このアプリは有効ビット数が 4～32 ビットの AIFF 整数 PCM に対応しています。</translation>
    </message>
    <message>
        <source>AIFF-C supports only NONE and sowt integer PCM (found %1).</source>
        <translation>AIFF-C は NONE または sowt の整数 PCM にのみ対応しています（検出値 %1）。</translation>
    </message>
    <message>
        <source>Supported audio formats are integer PCM WAV, RF64, BW64, AIFF, AIFF-C (NONE or sowt), native FLAC, and TAK.</source>
        <translation>整数 PCM WAV、RF64、BW64、AIFF、AIFF-C（NONE または sowt）、ネイティブ FLAC、TAK に対応しています。</translation>
    </message>
    <message>
        <source>TAK conversion supports FLAC, WAV, RF64, and BW64 output.</source>
        <translation>TAK は FLAC、WAV、RF64、BW64 に変換できます。</translation>
    </message>
    <message>
        <source>Playback supports FLAC, TAK, and integer PCM WAV, RF64 or BW64.</source>
        <translation>FLAC、TAK、整数 PCM の WAV、RF64、BW64 を再生できます。</translation>
    </message>
    <message>
        <source>The TAK APEv2 tag layout cannot be edited safely.</source>
        <translation>この TAK APEv2 タグ構造は安全に編集できません。</translation>
    </message>
    <message>
        <source>The TAK APEv2 tag layout or requested edit is unsupported.</source>
        <translation>この TAK APEv2 タグ構造または編集操作には対応していません。</translation>
    </message>
    <message>
        <source>Choose a new .tak file for the edited copy.</source>
        <translation>編集したコピーの保存先に新しい .tak ファイルを選択してください。</translation>
    </message>
    <message>
        <source>The source TAK metadata changed. Open it again before saving.</source>
        <translation>元の TAK メタデータが変更されました。保存する前に開き直してください。</translation>
    </message>
</context>
<context>
    <name>StudioWindow</name>
    <message>
        <source>Audio files (*.wav *.rf64 *.bw64 *.flac *.aif *.aiff *.aifc *.tak)</source>
        <translation>音声ファイル (*.wav *.rf64 *.bw64 *.flac *.aif *.aiff *.aifc *.tak)</translation>
    </message>
    <message>
        <source>Audio playback</source>
        <translation>音声再生</translation>
    </message>
    <message>
        <source>Drop one FLAC, WAV, RF64 or BW64 file to play.</source>
        <translation>再生する FLAC、WAV、RF64、BW64 ファイルを 1 個ドロップしてください。</translation>
    </message>
    <message>
        <source>Title</source>
        <translation>曲名</translation>
    </message>
    <message>
        <source>Artist</source>
        <translation>アーティスト</translation>
    </message>
    <message>
        <source>Album</source>
        <translation>アルバム</translation>
    </message>
    <message>
        <source>Audio format</source>
        <translation>音声形式</translation>
    </message>
    <message>
        <source>Audio output device</source>
        <translation>音声出力デバイス</translation>
    </message>
    <message>
        <source>Output mode</source>
        <translation>出力モード</translation>
    </message>
    <message>
        <source>Qt Multimedia · WASAPI shared</source>
        <translation>Qt Multimedia · WASAPI 共有モード</translation>
    </message>
    <message>
        <source>Volume</source>
        <translation>音量</translation>
    </message>
    <message>
        <source>Unknown duration</source>
        <translation>長さ不明</translation>
    </message>
    <message>
        <source>Resume playback</source>
        <translation>再生を再開</translation>
    </message>
    <message>
        <source>Play</source>
        <translation>再生</translation>
    </message>
    <message>
        <source>Opening audio…</source>
        <translation>音声を開いています…</translation>
    </message>
    <message>
        <source>Open or drop an audio file.</source>
        <translation>音声ファイルを開くかドロップしてください。</translation>
    </message>
    <message>
        <source>%1 · %2 Hz · %3-bit · %4 ch</source>
        <translation>%1 · %2 Hz · %3 ビット · %4 ch</translation>
    </message>
    <message>
        <source>No cover</source>
        <translation>カバーなし</translation>
    </message>
    <message>
        <source>Open audio for playback</source>
        <translation>再生する音声を開く</translation>
    </message>
    <message>
        <source>Playable audio (*.flac *.wav *.rf64 *.bw64)</source>
        <translation>再生可能な音声 (*.flac *.wav *.rf64 *.bw64)</translation>
    </message>
    <message>
        <source>Open audio…</source>
        <translation>音声を開く…</translation>
    </message>
    <message>
        <source>Pause</source>
        <translation>一時停止</translation>
    </message>
    <message>
        <source>Stop playback</source>
        <translation>再生を停止</translation>
    </message>
    <message>
        <source>Mute</source>
        <translation>ミュート</translation>
    </message>
    <message>
        <source>Playback position</source>
        <translation>再生位置</translation>
    </message>
    <message>
        <source>Playback status</source>
        <translation>再生状態</translation>
    </message>
    <message>
        <source>Drop one JPEG or PNG image to add a cover.</source>
        <translation>JPEG または PNG 画像を 1 枚ドロップしてカバーを追加してください。</translation>
    </message>
    <message>
        <source>Drop FLAC files to edit their tags.</source>
        <translation>タグを編集する FLAC ファイルをドロップしてください。</translation>
    </message>
    <message>
        <source>Drop local files from File Explorer.</source>
        <translation>エクスプローラーからローカルファイルをドロップしてください。</translation>
    </message>
    <message>
        <source>Drop one or two supported audio files to verify or compare.</source>
        <translation>対応する音声ファイルを 1 個ドロップして検証、または 2 個ドロップして比較してください。</translation>
    </message>
    <message>
        <source>Drop one supported audio file or a group of JSON encoder profiles.</source>
        <translation>対応する音声ファイルを 1 個、または JSON エンコーダープロファイルをまとめてドロップしてください。</translation>
    </message>
    <message>
        <source>Pending tag change</source>
        <translation>保留中のタグ変更</translation>
    </message>
    <message>
        <source>FLAC tags</source>
        <translation>FLAC タグ</translation>
    </message>
    <message>
        <source>Tag name</source>
        <translation>タグ名</translation>
    </message>
    <message>
        <source>Tag value</source>
        <translation>タグ値</translation>
    </message>
    <message>
        <source>Picture type (3 = front cover)</source>
        <translation>画像の種類（3 は表紙）</translation>
    </message>
    <message>
        <source>Picture description</source>
        <translation>画像の説明</translation>
    </message>
    <message>
        <source>Select FLAC files to edit.</source>
        <translation>編集する FLAC ファイルを選択してください。</translation>
    </message>
    <message>
        <source>Selected files: %1</source>
        <translation>選択したファイル数：%1</translation>
    </message>
    <message>
        <source>Select an embedded cover.</source>
        <translation>埋め込み画像を選択してください。</translation>
    </message>
    <message>
        <source>Preview unavailable.</source>
        <translation>プレビューできません。</translation>
    </message>
    <message>
        <source>Open FLAC files…</source>
        <translation>FLAC ファイルを開く…</translation>
    </message>
    <message>
        <source>Unsaved FLAC changes</source>
        <translation>FLAC の未保存の変更</translation>
    </message>
    <message>
        <source>Discard the pending changes and open other files?</source>
        <translation>保留中の変更を破棄して別のファイルを開きますか？</translation>
    </message>
    <message>
        <source>FLAC files (*.flac)</source>
        <translation>FLAC ファイル (*.flac)</translation>
    </message>
    <message>
        <source>Save edited copy…</source>
        <translation>編集したコピーを保存…</translation>
    </message>
    <message>
        <source>Choose output folder</source>
        <translation>出力フォルダーを選択</translation>
    </message>
    <message>
        <source>Save or reopen the files before adding more edits.</source>
        <translation>ファイルを保存するか開き直してから、編集を続けてください。</translation>
    </message>
    <message>
        <source>Set tag</source>
        <translation>タグを設定</translation>
    </message>
    <message>
        <source>Append value</source>
        <translation>値を追加</translation>
    </message>
    <message>
        <source>Remove tag</source>
        <translation>タグを削除</translation>
    </message>
    <message>
        <source>Replace selected value</source>
        <translation>選択した値を置換</translation>
    </message>
    <message>
        <source>Import cover…</source>
        <translation>画像を取り込む…</translation>
    </message>
    <message>
        <source>Cover images (*.jpg *.jpeg *.png)</source>
        <translation>カバー画像 (*.jpg *.jpeg *.png)</translation>
    </message>
    <message>
        <source>Add cover…</source>
        <translation>画像を追加…</translation>
    </message>
    <message>
        <source>Replace cover…</source>
        <translation>画像を置換…</translation>
    </message>
    <message>
        <source>Remove cover</source>
        <translation>画像を削除</translation>
    </message>
    <message>
        <source>Export cover…</source>
        <translation>画像を書き出す…</translation>
    </message>
    <message>
        <source>Cover exported.</source>
        <translation>画像を書き出しました。</translation>
    </message>
    <message>
        <source>Tags</source>
        <translation>タグ</translation>
    </message>
    <message>
        <source>Covers</source>
        <translation>カバー画像</translation>
    </message>
    <message>
        <source>Type</source>
        <translation>種類</translation>
    </message>
    <message>
        <source>Dimensions</source>
        <translation>寸法</translation>
    </message>
    <message>
        <source>Size</source>
        <translation>サイズ</translation>
    </message>
    <message>
        <source>Metadata edit results</source>
        <translation>メタデータ編集結果</translation>
    </message>
    <message>
        <source> · Canceled</source>
        <translation>・キャンセル</translation>
    </message>
    <message>
        <source> · Smallest: %1 bytes (%2)</source>
        <translation>・最小 %1 バイト（%2）</translation>
    </message>
    <message numerus="yes">
        <source>%n trial(s)</source>
        <translation>
            <numerusform>%n 回</numerusform>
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
            <numerusform>%n 件中 %1 件の設定を試しました。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Source: %1 bytes · %n trial(s) completed</source>
        <translation>
            <numerusform>入力 %1 バイト・試行 %n 件</numerusform>
        </translation>
    </message>
    <message>
        <source> · Time limit reached</source>
        <translation>・制限時間に到達</translation>
    </message>
    <message>
        <source>
Audio decoding and integrity checks passed
</source>
        <translation>
音声のデコードと整合性検証に合格しました
</translation>
    </message>
    <message>
        <source>
Metadata blocks
</source>
        <translation>
メタデータブロック
</translation>
    </message>
    <message>
        <source>
Sample-by-sample comparison passed
</source>
        <translation>
サンプル単位の照合に合格しました
</translation>
    </message>
    <message>
        <source>Unknown</source>
        <translation>不明</translation>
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
        <translation>入力合計 %1 · 検証済みの出力 %2</translation>
    </message>
    <message>
        <source> · Saved %1</source>
        <translation> · 削減 %1</translation>
    </message>
    <message>
        <source> · Added %1</source>
        <translation> · 増加 %1</translation>
    </message>
    <message>
        <source> · Size ratio %1%</source>
        <translation> · サイズ比 %1%</translation>
    </message>
    <message>
        <source>Running · </source>
        <translation>実行中 · </translation>
    </message>
    <message>
        <source>Next batch · </source>
        <translation>次のバッチ · </translation>
    </message>
    <message>
        <source> · PCM verification on</source>
        <translation> · PCM 検証オン</translation>
    </message>
    <message>
        <source>FLAC · Level %1 · Verify %2</source>
        <translation>FLAC · レベル %1 · 検証 %2</translation>
    </message>
    <message>
        <source> · Custom settings</source>
        <translation> · カスタム設定</translation>
    </message>
    <message>
        <source>Custom</source>
        <translation>カスタム</translation>
    </message>
    <message>
        <source>Basic</source>
        <translation>基本</translation>
    </message>
    <message>
        <source>Encoder Verify %1 · PCM verification on · Streamable Subset %2</source>
        <translation>Encoder Verify %1 · PCM 検証オン · Streamable Subset %2</translation>
    </message>
    <message>
        <source>FLAC · Invalid encoder settings</source>
        <translation>FLAC · エンコーダー設定が無効です</translation>
    </message>
    <message>
        <source>Waiting for file processing…</source>
        <translation>ファイル処理を待機中…</translation>
    </message>
    <message>
        <source>No file processing</source>
        <translation>処理中のファイルはありません</translation>
    </message>
    <message>
        <source>%1 · %2 · %3 active</source>
        <translation>%1 · %2 · 処理中 %3 件</translation>
    </message>
    <message>
        <source>Elapsed %1 · Speed %2</source>
        <translation>経過 %1 · 速度 %2</translation>
    </message>
    <message>
        <source> · Remaining %1</source>
        <translation> · 推定残り %1</translation>
    </message>
    <message numerus="yes">
        <source>Added %n audio file(s) · Duplicates skipped: %1</source>
        <translation>
            <numerusform>音声ファイルを %n 件追加し、重複した %1 件をスキップしました。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Added %n audio file(s).</source>
        <translation>
            <numerusform>音声ファイルを %n 件追加しました。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Removed %n file(s) from the queue.</source>
        <translation>
            <numerusform>一覧から %n 件のファイルを除外しました。</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>Starting %n file(s) with up to %1 in parallel.</source>
        <translation>
            <numerusform>%n 件の処理を開始します。同時に最大 %1 件を処理します。</numerusform>
        </translation>
    </message>
    <message>
        <source>Decoding and writing</source>
        <translation>変換中</translation>
    </message>
    <message>
        <source>Committing output</source>
        <translation>出力確定中</translation>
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
            <numerusform>%1・%2 Hz・%3 ビット・%n チャンネル
%4 サンプルフレーム・%5 バイト・チャンネルマスク 0x%6
</numerusform>
        </translation>
    </message>
    <message>
        <source>&amp;File</source>
        <translation>ファイル(&amp;F)</translation>
    </message>
    <message>
        <source>Add &amp;files…</source>
        <translation>ファイルを追加(&amp;F)…</translation>
    </message>
    <message>
        <source>Add f&amp;older…</source>
        <translation>フォルダーを追加(&amp;O)…</translation>
    </message>
    <message>
        <source>E&amp;xit</source>
        <translation>終了(&amp;X)</translation>
    </message>
    <message>
        <source>A batch supports up to 20,000 files.</source>
        <translation>一括処理は 20,000 件までです。</translation>
    </message>
    <message>
        <source>Activity log</source>
        <translation>処理ログ</translation>
    </message>
    <message>
        <source>Add a numeric suffix</source>
        <translation>番号を付ける</translation>
    </message>
    <message>
        <source>Audio files (*.wav *.rf64 *.bw64 *.flac *.aif *.aiff *.aifc)</source>
        <translation>音声ファイル (*.wav *.rf64 *.bw64 *.flac *.aif *.aiff *.aifc)</translation>
    </message>
    <message>
        <source>All files (*)</source>
        <translation>すべてのファイル (*)</translation>
    </message>
    <message>
        <source>Add files…</source>
        <translation>ファイルを追加…</translation>
    </message>
    <message>
        <source>Add folder…</source>
        <translation>フォルダーを追加…</translation>
    </message>
    <message>
        <source>Columns</source>
        <translation>表示列</translation>
    </message>
    <message>
        <source>Format</source>
        <translation>形式</translation>
    </message>
    <message>
        <source>Sample rate</source>
        <translation>サンプルレート</translation>
    </message>
    <message>
        <source>Bit depth</source>
        <translation>ビット深度</translation>
    </message>
    <message>
        <source>Channels</source>
        <translation>チャンネル</translation>
    </message>
    <message>
        <source>Duration</source>
        <translation>長さ</translation>
    </message>
    <message>
        <source>Source size</source>
        <translation>入力サイズ</translation>
    </message>
    <message>
        <source>Output size</source>
        <translation>出力サイズ</translation>
    </message>
    <message>
        <source>Size ratio</source>
        <translation>サイズ比</translation>
    </message>
    <message>
        <source>Size ratio is output file bytes divided by source file bytes for successful items. Sizes include the containers and metadata.</source>
        <translation>サイズ比は検証済み項目の出力バイト数を入力バイト数で割った値です。サイズにはコンテナーとメタデータも含まれます。</translation>
    </message>
    <message>
        <source>Required: converted files are saved in this folder</source>
        <translation>必須：変換後のファイルはこのフォルダーに保存されます</translation>
    </message>
    <message>
        <source>Edit encoder settings…</source>
        <translation>エンコーダー設定を編集…</translation>
    </message>
    <message>
        <source>Advanced encoder settings</source>
        <translation>詳細エンコード設定</translation>
    </message>
    <message>
        <source>Audio properties, metadata, and PCM verification results appear here.</source>
        <translation>音声の詳細、メタデータ、PCM 検証結果がここに表示されます。</translation>
    </message>
    <message>
        <source>Apply selected settings</source>
        <translation>選択した設定を適用</translation>
    </message>
    <message>
        <source>Audio file</source>
        <translation>音声ファイル</translation>
    </message>
    <message>
        <source>Audio information loaded.</source>
        <translation>音声情報を読み込みました。</translation>
    </message>
    <message>
        <source>Audio properties, metadata, and verification results</source>
        <translation>音声仕様、メタデータ、検証結果</translation>
    </message>
    <message>
        <source>Audio verification</source>
        <translation>音声の検証</translation>
    </message>
    <message>
        <source>Audio verified.</source>
        <translation>音声の検証が完了しました。</translation>
    </message>
    <message>
        <source>Automatic (%1)</source>
        <translation>自動（%1）</translation>
    </message>
    <message>
        <source>Batch conversion</source>
        <translation>一括変換</translation>
    </message>
    <message>
        <source>Benchmark</source>
        <translation>圧縮比較</translation>
    </message>
    <message>
        <source>Benchmark finished.</source>
        <translation>圧縮比較が終了しました。</translation>
    </message>
    <message>
        <source>Benchmark report exported.</source>
        <translation>圧縮比較の結果をエクスポートしました。</translation>
    </message>
    <message>
        <source>Benchmark results</source>
        <translation>圧縮比較の結果</translation>
    </message>
    <message>
        <source>Benchmark source</source>
        <translation>比較する音声ファイル</translation>
    </message>
    <message>
        <source>Browse…</source>
        <translation>参照…</translation>
    </message>
    <message>
        <source>Cancel current operation</source>
        <translation>処理をキャンセル</translation>
    </message>
    <message>
        <source>Canceled</source>
        <translation>キャンセル</translation>
    </message>
    <message>
        <source>Canceled.</source>
        <translation>キャンセルしました。</translation>
    </message>
    <message>
        <source>Cancellation requested.</source>
        <translation>キャンセルを要求しました。</translation>
    </message>
    <message>
        <source>Candidate</source>
        <translation>設定</translation>
    </message>
    <message>
        <source>Choose an audio file to read.</source>
        <translation>読み込む音声ファイルを選択してください。</translation>
    </message>
    <message>
        <source>Choose an audio source and any required custom profiles.</source>
        <translation>比較する音声ファイルと、必要なカスタムプロファイルを指定してください。</translation>
    </message>
    <message>
        <source>Choose an output folder first.</source>
        <translation>先に出力フォルダーを指定してください。</translation>
    </message>
    <message>
        <source>Choose audio to compare</source>
        <translation>比較する音声ファイルを選択</translation>
    </message>
    <message>
        <source>Choose audio to verify</source>
        <translation>検証する音声ファイルを選択</translation>
    </message>
    <message>
        <source>Choose FLAC Studio profiles to compare</source>
        <translation>比較する FLAC Studio プロファイルを選択</translation>
    </message>
    <message>
        <source>Choose folder…</source>
        <translation>フォルダーを選択…</translation>
    </message>
    <message>
        <source>Choose profiles…</source>
        <translation>プロファイルを選択…</translation>
    </message>
    <message>
        <source>Clear queue</source>
        <translation>一覧をクリア</translation>
    </message>
    <message>
        <source>Color theme</source>
        <translation>カラーテーマ</translation>
    </message>
    <message>
        <source>Compare with (optional)</source>
        <translation>比較対象（任意）</translation>
    </message>
    <message>
        <source>Comparison mode</source>
        <translation>比較方法</translation>
    </message>
    <message>
        <source>Compatibility mode</source>
        <translation>互換モード</translation>
    </message>
    <message>
        <source>Compression level (0–8)</source>
        <translation>圧縮レベル（0～8）</translation>
    </message>
    <message>
        <source>Conversion history</source>
        <translation>変換履歴</translation>
    </message>
    <message>
        <source>Conversion queue</source>
        <translation>変換キュー</translation>
    </message>
    <message>
        <source>Conversion results exported.</source>
        <translation>変換結果をエクスポートしました。</translation>
    </message>
    <message>
        <source>CPU thread limit</source>
        <translation>CPU スレッドの上限</translation>
    </message>
    <message>
        <source>Custom profiles</source>
        <translation>カスタムプロファイル</translation>
    </message>
    <message>
        <source>Dark</source>
        <translation>ダーク</translation>
    </message>
    <message>
        <source>Encode time</source>
        <translation>処理時間</translation>
    </message>
    <message>
        <source>Encoder settings</source>
        <translation>エンコード設定</translation>
    </message>
    <message>
        <source>Encoder settings loaded.</source>
        <translation>エンコード設定を読み込みました。</translation>
    </message>
    <message>
        <source>Encoder settings saved.</source>
        <translation>エンコード設定を保存しました。</translation>
    </message>
    <message>
        <source>Estimated memory budget</source>
        <translation>メモリーの割り当て（目安）</translation>
    </message>
    <message>
        <source>Every candidate is verified. Output sizes include metadata.</source>
        <translation>各設定の出力を検証します。出力サイズにはメタデータが含まれます。</translation>
    </message>
    <message>
        <source>Export benchmark</source>
        <translation>圧縮比較をエクスポート</translation>
    </message>
    <message>
        <source>Export conversion results</source>
        <translation>変換結果をエクスポート</translation>
    </message>
    <message>
        <source>Export JSON…</source>
        <translation>JSON をエクスポート…</translation>
    </message>
    <message>
        <source>Export last batch as JSON…</source>
        <translation>直近の一括処理を JSON に出力…</translation>
    </message>
    <message>
        <source>Failed</source>
        <translation>失敗</translation>
    </message>
    <message>
        <source>File progress</source>
        <translation>ファイルの進捗</translation>
    </message>
    <message>
        <source>Finishing cleanup before closing the window.</source>
        <translation>現在の処理を片付けてからウィンドウを閉じます。</translation>
    </message>
    <message>
        <source>FLAC-Studio-batch.json</source>
        <translation>FLAC-Studio-一括変換.json</translation>
    </message>
    <message>
        <source>FLAC-Studio-benchmark.json</source>
        <translation>FLAC-Studio-圧縮比較.json</translation>
    </message>
    <message>
        <source>Follow Windows</source>
        <translation>Windows の設定に従う</translation>
    </message>
    <message>
        <source>Include subfolders</source>
        <translation>サブフォルダーも検索</translation>
    </message>
    <message>
        <source>Keep folder structure</source>
        <translation>フォルダー構成を保持</translation>
    </message>
    <message>
        <source>Language</source>
        <translation>言語</translation>
    </message>
    <message>
        <source>Leave blank to use the compression level setting</source>
        <translation>空欄の場合は圧縮レベルの既定値を使用します</translation>
    </message>
    <message>
        <source>Light</source>
        <translation>ライト</translation>
    </message>
    <message>
        <source>Load encoder settings</source>
        <translation>エンコード設定を読み込む</translation>
    </message>
    <message>
        <source>Load profile…</source>
        <translation>プロファイルを読み込む…</translation>
    </message>
    <message>
        <source>Maximum compression</source>
        <translation>最大圧縮</translation>
    </message>
    <message>
        <source>Maximum parallel files</source>
        <translation>同時処理するファイルの上限</translation>
    </message>
    <message>
        <source>Maximum trials</source>
        <translation>最大試行回数</translation>
    </message>
    <message>
        <source>Name conflicts</source>
        <translation>同名ファイルの処理</translation>
    </message>
    <message>
        <source>No audio files to add.</source>
        <translation>追加できる音声ファイルがありません。</translation>
    </message>
    <message>
        <source>Off</source>
        <translation>オフ</translation>
    </message>
    <message>
        <source>Official compression level</source>
        <translation>公式圧縮レベル</translation>
    </message>
    <message>
        <source>Official levels 0–8</source>
        <translation>公式レベル 0～8</translation>
    </message>
    <message>
        <source>On</source>
        <translation>オン</translation>
    </message>
    <message>
        <source>Operation canceled.</source>
        <translation>処理をキャンセルしました。</translation>
    </message>
    <message>
        <source>Operation failed: %1</source>
        <translation>操作に失敗しました: %1</translation>
    </message>
    <message>
        <source>Output (bytes)</source>
        <translation>出力（バイト）</translation>
    </message>
    <message>
        <source>Output folder</source>
        <translation>出力フォルダー</translation>
    </message>
    <message>
        <source>Output format</source>
        <translation>出力形式</translation>
    </message>
    <message>
        <source>Output options</source>
        <translation>出力オプション</translation>
    </message>
    <message>
        <source>Output path</source>
        <translation>出力先</translation>
    </message>
    <message>
        <source>Output ratio</source>
        <translation>出力比</translation>
    </message>
    <message>
        <source>Overall progress</source>
        <translation>全体の進捗</translation>
    </message>
    <message>
        <source>Passed</source>
        <translation>合格</translation>
    </message>
    <message>
        <source>PCM check</source>
        <translation>PCM 検証</translation>
    </message>
    <message>
        <source>Pending</source>
        <translation>待機中</translation>
    </message>
    <message>
        <source>Preferences</source>
        <translation>環境設定</translation>
    </message>
    <message>
        <source>Preparing candidates…</source>
        <translation>比較する設定を準備しています…</translation>
    </message>
    <message>
        <source>Profiles selected: %1</source>
        <translation>プロファイルを %1 件選択しました。</translation>
    </message>
    <message>
        <source>Queued</source>
        <translation>順番待ち</translation>
    </message>
    <message>
        <source>Read audio information</source>
        <translation>音声情報を表示</translation>
    </message>
    <message>
        <source>Ready</source>
        <translation>準備完了</translation>
    </message>
    <message>
        <source>Remove selected</source>
        <translation>選択項目を除外</translation>
    </message>
    <message>
        <source>Drag WAV, RF64, BW64, FLAC, or AIFF files or folders here</source>
        <translation>WAV、RF64、BW64、FLAC、AIFF ファイルまたはフォルダーをここにドロップ</translation>
    </message>
    <message>
        <source>Report a conflict</source>
        <translation>エラーを報告</translation>
    </message>
    <message>
        <source>Reset defaults</source>
        <translation>既定値に戻す</translation>
    </message>
    <message>
        <source>Retry failed or canceled</source>
        <translation>失敗・キャンセル分を再実行</translation>
    </message>
    <message>
        <source>Save encoder settings as</source>
        <translation>エンコード設定に名前を付けて保存</translation>
    </message>
    <message>
        <source>Save profile as…</source>
        <translation>プロファイルを別名で保存…</translation>
    </message>
    <message>
        <source>Saved (bytes)</source>
        <translation>削減量（バイト）</translation>
    </message>
    <message>
        <source>Search for smaller output</source>
        <translation>最小サイズを探索</translation>
    </message>
    <message>
        <source>Select a source folder</source>
        <translation>入力フォルダーを選択</translation>
    </message>
    <message>
        <source>Select audio files</source>
        <translation>音声ファイルを選択</translation>
    </message>
    <message>
        <source>Select smallest</source>
        <translation>最小の結果を選択</translation>
    </message>
    <message>
        <source>Source file</source>
        <translation>入力ファイル</translation>
    </message>
    <message>
        <source>Speed</source>
        <translation>速度</translation>
    </message>
    <message>
        <source>Start comparison</source>
        <translation>比較を開始</translation>
    </message>
    <message>
        <source>Start conversion</source>
        <translation>変換を開始</translation>
    </message>
    <message>
        <source>Start verification</source>
        <translation>検証を開始</translation>
    </message>
    <message>
        <source>Status</source>
        <translation>状態</translation>
    </message>
    <message>
        <source>System default</source>
        <translation>システムの既定</translation>
    </message>
    <message>
        <source>Task failed: %1</source>
        <translation>処理に失敗しました: %1</translation>
    </message>
    <message>
        <source>The number of concurrent files depends on encoder threads per file and estimated buffer usage.</source>
        <translation>ファイルごとのエンコードスレッド数とバッファー使用量の見積もりに応じて、同時に処理するファイル数を調整します。</translation>
    </message>
    <message>
        <source>The queue is limited to 20,000 files.</source>
        <translation>一覧が上限の 20,000 件に達しました。</translation>
    </message>
    <message>
        <source>The selected benchmark settings were applied.</source>
        <translation>選択した比較結果の設定を適用しました。</translation>
    </message>
    <message>
        <source>Time limit</source>
        <translation>制限時間</translation>
    </message>
    <message>
        <source>Trial limits</source>
        <translation>試行の上限</translation>
    </message>
    <message>
        <source>Use default</source>
        <translation>既定値を使用</translation>
    </message>
    <message>
        <source>Verification canceled.</source>
        <translation>検証をキャンセルしました。</translation>
    </message>
    <message>
        <source>Verified</source>
        <translation>検証済み</translation>
    </message>
    <message numerus="yes">
        <source>%n file(s) · %1 waiting · %2 active · %3 verified · %4 failed · %5 canceled</source>
        <translation>
            <numerusform>全 %n ファイル · 待機 %1 · 処理中 %2 · 検証済み %3 · 失敗 %4 · キャンセル済み %5</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source> · %n source size(s) unknown</source>
        <translation>
            <numerusform> · 入力サイズ不明 %n 件</numerusform>
        </translation>
    </message>
    <message numerus="yes">
        <source>FLAC · Level %1 · %2 · %n encoder thread(s)</source>
        <translation>
            <numerusform>FLAC · レベル %1 · %2 · エンコーダー %n スレッド</numerusform>
        </translation>
    </message>
    <message>
        <source>Verified  %1</source>
        <translation>検証済み  %1</translation>
    </message>
    <message>
        <source>Verifying</source>
        <translation>検証中</translation>
    </message>
    <message numerus="yes">
        <source>Batch finished. %1 of %n file(s) verified.</source>
        <translation>
            <numerusform>一括処理が終了しました。検証済み: %n 件中 %1 件。</numerusform>
        </translation>
    </message>
    <message>
        <source>Working…</source>
        <translation>処理中…</translation>
    </message>
    <message>
        <source>&amp;Help</source>
        <translation>ヘルプ(&amp;H)</translation>
    </message>
    <message>
        <source>About FLAC Studio…</source>
        <translation>FLAC Studio について…</translation>
    </message>
    <message>
        <source>License information…</source>
        <translation>ライセンス情報…</translation>
    </message>
    <message>
        <source>About FLAC Studio</source>
        <translation>FLAC Studio について</translation>
    </message>
    <message>
        <source>Git commit: %1</source>
        <translation>Git コミット: %1</translation>
    </message>
    <message>
        <source>Unavailable</source>
        <translation>取得できません</translation>
    </message>
    <message>
        <source>Copy version information</source>
        <translation>バージョン情報をコピー</translation>
    </message>
    <message>
        <source>License information</source>
        <translation>ライセンス情報</translation>
    </message>
    <message>
        <source>Software components</source>
        <translation>ソフトウェアコンポーネント</translation>
    </message>
    <message>
        <source>Component information and license text</source>
        <translation>コンポーネント情報とライセンス本文</translation>
    </message>
    <message>
        <source>Copy full license text</source>
        <translation>ライセンス全文をコピー</translation>
    </message>
    <message>
        <source>Included with Qt %1 (no upstream version recorded)</source>
        <translation>Qt %1 に同梱（上流のバージョン記載なし）</translation>
    </message>
    <message>
        <source>Version: %1</source>
        <translation>バージョン: %1</translation>
    </message>
    <message>
        <source>License: %1</source>
        <translation>ライセンス: %1</translation>
    </message>
    <message>
        <source>Project website: %1</source>
        <translation>プロジェクトサイト: %1</translation>
    </message>
    <message>
        <source>Source code: Source ZIP supplied with this build.</source>
        <translation>ソースコード: このビルドに付属のソース ZIP。</translation>
    </message>
    <message>
        <source>Corresponding source archive: %1</source>
        <translation>対応するソースアーカイブ: %1</translation>
    </message>
    <message>
        <source>You may replace the Qt DLLs with compatible builds and reverse engineer this application to debug your modifications to the Qt libraries under the LGPL.</source>
        <translation>LGPL に基づき、Qt の DLL を互換性のあるビルドに置き換えたり、Qt ライブラリに加えた変更をデバッグするために本アプリをリバースエンジニアリングしたりできます。</translation>
    </message>
    <message>
        <source>The embedded license catalog could not be read.</source>
        <translation>内蔵のライセンス一覧を読み込めませんでした。</translation>
    </message>
    <message>
        <source>&amp;Settings</source>
        <translation>設定(&amp;S)</translation>
    </message>
    <message>
        <source>Preferences…</source>
        <translation>環境設定…</translation>
    </message>
    <message>
        <source>Audio tags</source>
        <translation>オーディオタグ</translation>
    </message>
    <message>
        <source>Playable audio (*.flac *.wav *.rf64 *.bw64 *.tak)</source>
        <translation>再生可能な音声 (*.flac *.wav *.rf64 *.bw64 *.tak)</translation>
    </message>
    <message>
        <source>Drop one FLAC, WAV, RF64, BW64 or TAK file to play.</source>
        <translation>再生する FLAC、WAV、RF64、BW64、TAK ファイルを 1 つドロップしてください。</translation>
    </message>
    <message>
        <source>Select FLAC or TAK files to edit.</source>
        <translation>編集する FLAC または TAK ファイルを選択してください。</translation>
    </message>
    <message>
        <source>Unsaved tag changes</source>
        <translation>未保存のタグ変更</translation>
    </message>
    <message>
        <source>Open audio tags…</source>
        <translation>オーディオタグを開く…</translation>
    </message>
    <message>
        <source>Audio tags (*.flac *.tak)</source>
        <translation>オーディオタグ (*.flac *.tak)</translation>
    </message>
    <message>
        <source>TAK files (*.tak)</source>
        <translation>TAK ファイル (*.tak)</translation>
    </message>
    <message>
        <source>Drop FLAC or TAK files to edit their tags.</source>
        <translation>タグを編集する FLAC または TAK ファイルをドロップしてください。</translation>
    </message>
    <message>
        <source>Read-only APEv2</source>
        <translation>読み取り専用 APEv2</translation>
    </message>
    <message>
        <source>TAK supports one front cover (3) and one back cover (4).</source>
        <translation>TAK には表カバー（3）と裏カバー（4）を各 1 枚保存できます。</translation>
    </message>
    <message>
        <source>
Audio decoding and available source hash checks passed
</source>
        <translation>
音声のデコードと利用可能なソースハッシュの検証に成功しました
</translation>
    </message>
    <message>
        <source>TAK source MD5 is absent.</source>
        <translation>元の TAK に MD5 がありません。</translation>
    </message>
    <message>
        <source>TAK source MD5 verified: %1</source>
        <translation>元の TAK の MD5 検証に成功しました（%1）。</translation>
    </message>
    <message>
        <source>Comparison TAK MD5 is absent.</source>
        <translation>比較対象の TAK に MD5 がありません。</translation>
    </message>
    <message>
        <source>Comparison TAK MD5 verified: %1</source>
        <translation>比較対象の TAK の MD5 検証に成功しました（%1）。</translation>
    </message>
</context>
<context>
    <name>PlaybackOutput</name>
    <message>
        <source>Playback failed: %1</source>
        <translation>再生に失敗しました：%1</translation>
    </message>
    <message>
        <source>The audio output device disconnected. Select an available device and play again.</source>
        <translation>音声出力デバイスが切断されました。使用可能なデバイスを選択して再生し直してください。</translation>
    </message>
    <message>
        <source>No audio output device is available.</source>
        <translation>使用可能な音声出力デバイスがありません。</translation>
    </message>
    <message>
        <source>The selected audio device does not support this PCM format.</source>
        <translation>選択した音声デバイスはこの PCM 形式に対応していません。</translation>
    </message>
    <message>
        <source>Cannot return to the beginning of the audio file.</source>
        <translation>音声ファイルの先頭に戻れません。</translation>
    </message>
    <message>
        <source>Cannot start the selected audio output device.</source>
        <translation>選択した音声出力デバイスを開始できません。</translation>
    </message>
    <message>
        <source>Audio output was interrupted. Check the selected device and play again.</source>
        <translation>音声出力が中断されました。選択したデバイスを確認して再生し直してください。</translation>
    </message>
    <message>
        <source>Writing PCM audio to the device failed.</source>
        <translation>PCM 音声をデバイスに書き込めませんでした。</translation>
    </message>
    <message>
        <source>Playback finished.</source>
        <translation>再生が終了しました。</translation>
    </message>
</context>
</TS>
