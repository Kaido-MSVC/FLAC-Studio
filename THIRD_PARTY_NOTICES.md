# FLAC Studio 1.1.0 第三方元件與授權

安裝版與免安裝版均附 `licenses/catalog.json`、授權原文及 Qt 原廠 SPDX 清冊。GUI 的「說明 → 授權資訊」內嵌同一份清冊與授權原文。完整的下游元件名稱、版本、原始著作權聲明、專案網址及授權檔路徑，見 [元件清冊](licenses/catalog.json)。

| 元件 | 版本、授權與連結方式 |
| --- | --- |
| FLAC Studio 及原創圖示 | 2026 Kaido-MSVC。MIT License，見 [LICENSE](LICENSE) 及 [圖示來源](assets/README.md)。 |
| TAK 解碼 DLL | Thomas Becker，TAK 2.3.3 x64，執行時動態載入。依原廠非商業條款使用，與 FLAC Studio 的 MIT 授權各自適用。啟用 TAK 的封裝附 `licenses/TAK-Decoder-2.3.3.txt`。 [原廠授權](packaging/TAK-Decoder-2.3.3.txt) |
| libFLAC | 1.5.0，提交 `1507800de4b70e21be71f38caa0d9079d0bc6e45`，靜態連結，BSD-3-Clause。保留 Josh Coalson 和 Xiph.Org Foundation 原廠的 `COPYING.Xiph`。 [官方原始碼](https://github.com/xiph/flac/tree/1.5.0) |
| TagLib | 2.3.2，提交 `deadc2990767dfbda0701e0ab35fdeea653db08f`，靜態連結，採上游雙授權提供的 MPL-1.1。用於 ID3 框架讀寫，未修改上游原始碼。 [對應原始碼](https://codeload.github.com/taglib/taglib/tar.gz/deadc2990767dfbda0701e0ab35fdeea653db08f) [MPL-1.1](licenses/MPL-1.1.txt) |
| utfcpp | 4.2.0，提交 `2d8e20b22dcb3e9b3c4f52103182ebda949c6089`，TagLib 2.3.2 所固定的標頭依賴，採 BSL-1.0。 [對應原始碼](https://codeload.github.com/nemtrif/utfcpp/tar.gz/2d8e20b22dcb3e9b3c4f52103182ebda949c6089) [BSL-1.0](licenses/BSL-1.0.txt) |
| Qt Base | 6.12.1，官方 MSVC x64 發行，提交 `5af1a37e31a869cd6eb8a73d82e2c71a450e6634`。Qt Core、Gui、Widgets、Network、Windows 平台及現代樣式外掛程式以 DLL 提供，採 LGPL-3.0-only。 |
| Qt Multimedia 與 Qt Network | 6.12.1，原廠 `Qt6Multimedia.dll` 與其 Qt Base 依賴 `Qt6Network.dll`，動態連結，採 LGPL-3.0-only。Qt Multimedia DLL 內含官方清冊所列的 DR Libs 0.14.6（David Reid，Unlicense 或 MIT-0）。[DR Libs 原廠授權](licenses/qt/dr_libs/LICENSE) |
| Qt Entry Point | 6.12.1，Windows GUI EXE 靜態連結，BSD-3-Clause。 |
| Qt JPEG image plugin | Qt Base 6.12.1 的官方 `qjpeg.dll`，以 LGPL-3.0-only 提供，內含 LibJPEG-turbo 3.2.1，依 Qt SPDX 清冊採 IJG 與 BSD-3-Clause。對應原始碼已包含在 Qt Base 封存，原廠授權及著作權檔隨附。 [授權及著作權](licenses/qt/libjpeg) |
| Qt Translations | 6.12.1，提交 `201bdab42f65751f1392b38a5f64ecccc9a0657d`。Qt Base 的繁體中文與日文翻譯內嵌於應用程式翻譯資源，依官方 SPDX 清冊採 BSD-3-Clause。 |
| Qt Base 內含第三方元件 | 依官方 SPDX 清冊的 Qt Core、Qt Gui、Qt Widgets、Windows 平台及樣式外掛程式所列依賴與歸屬聲明收錄。包含 FreeType Project、HarfBuzz、PCRE2、libpng、zlib、Unicode 資料及其餘詳細項目。FreeType 採 FreeType Project License。 |

Qt Base 對應原始碼包含原廠下游元件、著作權聲明及授權檔。Qt 原始碼封存檔與本機候選套件共置，同目錄的 `SHA256SUMS.txt` 提供 SHA-256。

This software is based in part on the work of the Independent JPEG Group.

- `qtbase-everywhere-src-6.12.1.tar.xz`，SHA-256 `cd837bb9fd631e20439a04eaa0c2f252f19ad92fdf5adf10229d0fbc2fab2d53`。 [Qt Base 原始碼](https://download.qt.io/archive/qt/6.12/6.12.1/submodules/qtbase-everywhere-src-6.12.1.tar.xz)
- `qttranslations-everywhere-src-6.12.1.tar.xz`，SHA-256 `5d537a0b849df9a0586fb20435ce232bc3e21e95025134f6ea8f5cc19622158a`。 [Qt Translations 原始碼](https://download.qt.io/archive/qt/6.12/6.12.1/submodules/qttranslations-everywhere-src-6.12.1.tar.xz)
- `qtmultimedia-everywhere-src-6.12.1.tar.xz`，SHA-256 `5a125bc2bede8c6512296e0f3204a9922741fd144fcae7d4a66b3c007bb125e3`。 [Qt Multimedia 原始碼](https://download.qt.io/archive/qt/6.12/6.12.1/submodules/qtmultimedia-everywhere-src-6.12.1.tar.xz)
- `taglib-2.3.2.tar.gz`，SHA-256 `98956c96c1c52df4747f619a4c4a3760d162e53dd0335dd09e6d59bf82a5dfba`。TagLib 的來源可依 MPL-1.1 取得，本機候選套件另附同一份對應原始碼。 [MPL-1.1 條文](https://www.mozilla.org/en-US/MPL/1.1/)
- `utfcpp-4.2.0.tar.gz`，SHA-256 `406eaa9369a9050027763a7a0e0683d8e5fa28105738ae4622f2e7387c2a2684`。候選套件附對應原始碼及各檔案的上游著作權聲明。

可依 LGPL 第 3 版以相容版本取代 Qt DLL 與外掛程式，並為了除錯自行修改的 Qt 程式庫，對本程式進行必要的逆向工程。Portable 版解壓縮後的 DLL 可以個別替換。套件內附 LGPL 與 GPL 原文，對應 Qt 原始碼可從附件或以上官方位置取得。 [Qt LGPL 第 4 節](https://doc.qt.io/qt-6.12/lgpl.html)

播放使用 Qt Multimedia 內建的 Windows 音訊後端，呼叫作業系統提供的 WASAPI 共享模式。Windows Core Audio 及所需的系統元件由使用者的 Windows 安裝提供。播放部署清單限於程式使用的 Qt DLL 與原有外掛程式，排除 FFmpeg 和 Windows Media Foundation 媒體外掛程式。 [Qt Multimedia 文件](https://doc.qt.io/qt-6.12/qtmultimedia-index.html) [Microsoft WASAPI 文件](https://learn.microsoft.com/en-us/windows/win32/coreaudio/wasapi)

Windows 執行緒介接在 `cmake/win32-flac`。建置時會在 libFLAC 編碼器的建置副本加入執行緒建立失敗判斷。官方檢出內容維持原樣。本次建置未啟用 libFLAC++、FLAC 的 GPL 命令列工具及 Ogg 後端。

執行所需的 Microsoft Visual C++ v14 x64 Runtime 由 Microsoft 提供，請個別取得。Windows SDK 用於建置，WASAPI、COM 與 Media Foundation 等執行元件來自 Windows。封裝檔案清單涵蓋應用程式、Qt DLL 與外掛及授權文件，排除 Windows SDK、Windows 系統 DLL、MSVC Runtime 二進位檔與 Runtime 安裝程式。 [Microsoft 可轉散發套件](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist) [Microsoft Visual C++ 再散布條款說明](https://learn.microsoft.com/cpp/windows/redistributing-visual-cpp-files) [WiX 使用條款](https://docs.firegiant.com/wix/osmf/)

MSI 內嵌 WiX Toolset 7.0.0 的 UI 資源及 Util 啟動動作。兩者由 .NET Foundation 與貢獻者提供，採 Microsoft Reciprocal License。MSI 授權畫面附授權全文，本機候選套件附 `wix-7.0.0-source.zip`。 [WiX 授權](packaging/MS-RL.txt) [對應原始碼](https://github.com/wixtoolset/wix/tree/b8977d6f88e7b68e000bac226a2814f236770570)

## TAK 2.3.3

`TAK_2.3.3` 原廠封存的 `Sdk/Readme.html` 與 `Deco_Lib/Readme.html` 允許將未修改的 DLL，以原始檔名及獨立檔案形式，隨已編譯的非商業應用程式散布。商業應用須取得 Thomas Becker 事前書面同意。x64 `tak_deco_lib.dll` SHA-256 為 `8f0e97949187adccac9a469c64a0534c6bb296d5d73ac19f6c6e2902585f2a1f`，安裝時由 MSI 將它還原為同名獨立檔案。原廠授權原文同時附於啟用 TAK 的英文 MSI 授權頁及有效載荷。

FLAC Studio 的 MIT 授權適用於本專案程式碼。TAK 授權對象為原廠解碼 DLL。原始碼封存的 TAK 整合程式由本專案撰寫，建置者自行取得外部原廠 SDK。原始碼封存排除 SDK 標頭、原廠部分原始碼、DLL 及編碼器。可透過 `-DSTUDIO_TAK=OFF` 建置純開源相依套件版本。 [原廠入口](https://www.thbeck.de/Tak/Tak.html) [外部 SDK 建置](README.md#使用外部-tak-sdk)
