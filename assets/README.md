# FLAC Studio 圖示

`studio.svg` 為 Kaido-MSVC 專案原創的向量檔，採用專案根目錄的 MIT 授權。青色波形與兩側收束線表示無損音訊與壓縮，深藍底板和描邊讓輪廓在 Windows 淺色及深色背景都可辨識。

`studio.ico` 包含 16、24、32、48、64、128、256 px 七種尺寸。Qt 使用相同來源的 16、32、256 px PNG，由 qrc 嵌入 GUI。以 ImageMagick 7 和 Python 重新產生資源。

```powershell
python ./scripts/render_icon.py --magick magick
```
