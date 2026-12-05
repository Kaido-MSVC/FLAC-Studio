param(
    [Parameter(Mandatory)][string]$QtRoot,
    [Parameter(Mandatory)][string]$QtSourceArchive,
    [Parameter(Mandatory)][string]$QtTranslationsSourceArchive,
    [string]$QtMultimediaSourceArchive = 'out/third-party-source/qtmultimedia-everywhere-src-6.12.1.tar.xz',
    [string]$WixSourceArchive = 'out/third-party-source/wix-7.0.0-source.zip',
    [string]$MetadataArchives = '',
    [string]$BuildDir = 'build/release',
    [string]$OutputDir = 'out/release-candidate',
    [switch]$PortableOnly
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (![IO.Path]::IsPathRooted($BuildDir)) { $BuildDir = Join-Path $root $BuildDir }
if (![IO.Path]::IsPathRooted($OutputDir)) { $OutputDir = Join-Path $root $OutputDir }
$BuildDir = (Resolve-Path -LiteralPath $BuildDir).Path
$QtRoot = (Resolve-Path -LiteralPath $QtRoot).Path
$QtSourceArchive = (Resolve-Path -LiteralPath $QtSourceArchive).Path
$QtTranslationsSourceArchive = (Resolve-Path -LiteralPath $QtTranslationsSourceArchive).Path
if (![IO.Path]::IsPathRooted($QtMultimediaSourceArchive)) {
    $QtMultimediaSourceArchive = Join-Path $root $QtMultimediaSourceArchive
}
$QtMultimediaSourceArchive = (Resolve-Path -LiteralPath $QtMultimediaSourceArchive).Path
$revision = & git -C $root rev-parse HEAD
if ($LASTEXITCODE -or !$revision) { throw '找不到 Git 提交。' }
$dirty = & git -C $root status --porcelain
if ($LASTEXITCODE -or $dirty) { throw '封裝須對應乾淨的 Git 工作樹。' }
$cache = Get-Content -LiteralPath (Join-Path $BuildDir 'CMakeCache.txt')
if ($cache -notcontains 'CMAKE_BUILD_TYPE:STRING=Release' -or
    !($cache -match '^STUDIO_ASAN:BOOL=(OFF|FALSE|0)$') -or
    !($cache -match '^STUDIO_ANALYZE:BOOL=(OFF|FALSE|0)$')) { throw '封裝需要一般 Release 版本。' }
$receipt = Get-Content -Raw -LiteralPath (Join-Path $BuildDir 'BUILD-RECEIPT.json') | ConvertFrom-Json -AsHashtable
if ($receipt.commit -ne $revision) { throw '建置驗收紀錄與目前提交不同。' }
$takEnabled = [bool]($cache -match '^STUDIO_TAK:BOOL=(ON|TRUE|1)$')
if ($receipt.tak_enabled -isnot [bool] -or $receipt.tak_enabled -ne $takEnabled) {
    throw '建置驗收紀錄的 TAK 組態與目前快取不符。'
}
foreach ($name in 'FLACStudio.exe','flac-studio-cli.exe') {
    if ((Get-FileHash -LiteralPath (Join-Path $BuildDir "bin/$name") -Algorithm SHA256).Hash -ne $receipt.executables[$name]) {
        throw "執行檔與測試時的雜湊不符：$name"
    }
}
$qtVersion = & (Join-Path $QtRoot 'bin/qmake.exe') -query QT_VERSION
if ($LASTEXITCODE -or $qtVersion -ne '6.12.1') { throw '封裝需要 Qt 6.12.1 MSVC x64。' }
$entry = $cache | Where-Object { $_ -match '^CMAKE_PROJECT_VERSION:STATIC=' }
$version = ($entry -split '=', 2)[1]
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'CMake 版本號無效。' }
if ((Get-FileHash -LiteralPath $QtSourceArchive -Algorithm SHA256).Hash -ne
    'CD837BB9FD631E20439A04EAA0C2F252F19AD92FDF5ADF10229D0FBC2FAB2D53') {
    throw 'Qt Base 6.12.1 對應原始碼的 SHA-256 不符。'
}
if ((Get-FileHash -LiteralPath $QtTranslationsSourceArchive -Algorithm SHA256).Hash -ne
    '5D537A0B849DF9A0586FB20435CE232BC3E21E95025134F6EA8F5CC19622158A') {
    throw 'Qt Translations 6.12.1 對應原始碼的 SHA-256 不符。'
}
if ((Get-FileHash -LiteralPath $QtMultimediaSourceArchive -Algorithm SHA256).Hash -ne
    '5A125BC2BEDE8C6512296E0F3204A9922741FD144FCAE7D4A66B3C007BB125E3') {
    throw 'Qt Multimedia 6.12.1 對應原始碼的 SHA-256 不符。'
}
$metadataHashes = [ordered]@{
    'taglib-2.3.2.tar.gz' = '98956C96C1C52DF4747F619A4C4A3760D162E53DD0335DD09E6D59BF82A5DFBA'
    'utfcpp-4.2.0.tar.gz' = '406EAA9369A9050027763A7A0E0683D8E5FA28105738AE4622F2E7387C2A2684'
}
if (!$MetadataArchives) {
    $entry = $cache | Where-Object { $_ -match '^STUDIO_METADATA_ARCHIVES:PATH=' }
    $MetadataArchives = ($entry -split '=', 2)[1]
}
if (!$MetadataArchives) { throw '請指定 TagLib 與 utfcpp 的對應原始碼資料夾。' }
foreach ($name in $metadataHashes.Keys) {
    $path = Join-Path $MetadataArchives $name
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $metadataHashes[$name]) {
        throw "$name 對應原始碼的 SHA-256 不符。"
    }
}
$takDll = $null
if ($takEnabled) {
    $takSdk = (($cache | Where-Object { $_ -match '^STUDIO_TAK_SDK:(PATH|UNINITIALIZED)=' }) -split '=', 2)[1]
    if (!$takSdk -or ![IO.Path]::IsPathFullyQualified($takSdk)) { throw '缺少建置所用的外部 TAK SDK 路徑。' }
    $takDll = Join-Path $takSdk 'Deco_Lib/x64/tak_deco_lib.dll'
    if ((Get-FileHash -LiteralPath $takDll -Algorithm SHA256).Hash -ne
        '8F0E97949187ADCCAC9A469C64A0534C6BB296D5D73AC19F6C6E2902585F2A1F') {
        throw 'TAK 解碼 DLL 的 SHA-256 與原廠 2.3.3 x64 版本不符。'
    }
}
if (Test-Path -LiteralPath $OutputDir) { throw '請指定全新的封裝輸出資料夾。' }
$output = (New-Item -ItemType Directory -Path $OutputDir).FullName
$payload = (New-Item -ItemType Directory -Path (Join-Path $output 'payload')).FullName
$licenseDir = (New-Item -ItemType Directory -Path (Join-Path $payload 'licenses')).FullName
$bin = Join-Path $BuildDir 'bin'
Copy-Item -LiteralPath (Join-Path $bin 'FLACStudio.exe'), (Join-Path $bin 'flac-studio-cli.exe') -Destination $payload
$deploy = Join-Path $QtRoot 'bin/windeployqt.exe'
$deployOptions = @('--release','--no-compiler-runtime','--no-translations','--no-opengl-sw','--no-ffmpeg',
    '--no-system-d3d-compiler','--no-system-dxc-compiler','--skip-plugin-types',
    'generic,imageformats,iconengines,networkinformation,tls,multimedia',(Join-Path $payload 'FLACStudio.exe'))
& $deploy @deployOptions
if ($LASTEXITCODE) { throw 'Qt 部署失敗。' }

$imagePlugins = (New-Item -ItemType Directory -Path (Join-Path $payload 'imageformats')).FullName
Copy-Item -LiteralPath (Join-Path $QtRoot 'plugins/imageformats/qjpeg.dll') -Destination $imagePlugins
$expected = @('FLACStudio.exe', 'flac-studio-cli.exe', 'Qt6Core.dll', 'Qt6Gui.dll', 'Qt6Widgets.dll',
    'Qt6Multimedia.dll', 'Qt6Network.dll',
    'platforms/qwindows.dll', 'styles/qmodernwindowsstyle.dll', 'imageformats/qjpeg.dll')
if ($takDll) {
    Copy-Item -LiteralPath $takDll -Destination $payload
    if ((Get-FileHash -LiteralPath (Join-Path $payload 'tak_deco_lib.dll') -Algorithm SHA256).Hash -ne
        '8F0E97949187ADCCAC9A469C64A0534C6BB296D5D73AC19F6C6E2902585F2A1F') {
        throw '封裝中的 TAK 解碼 DLL 與預期 SHA-256 不符。'
    }
    $expected += 'tak_deco_lib.dll'
}
$expected = $expected | Sort-Object
$actual = Get-ChildItem -LiteralPath $payload -Recurse -File | ForEach-Object {
    [IO.Path]::GetRelativePath($payload, $_.FullName).Replace('\', '/')
} | Sort-Object
if (Compare-Object $expected $actual) {
    throw "部署的執行檔與 DLL 清單不符：$($actual -join ', ')"
}
if ($takDll) {
    Copy-Item -LiteralPath (Join-Path $root 'packaging/TAK-Decoder-2.3.3.txt') -Destination $licenseDir
}
@('[Paths]','Prefix = .','Plugins = .') | Set-Content -LiteralPath (Join-Path $payload 'qt.conf') -Encoding ascii
Copy-Item -LiteralPath (Join-Path $root 'LICENSE'), (Join-Path $root 'README.md'), (Join-Path $root 'README.en.md'),
    (Join-Path $root 'THIRD_PARTY_NOTICES.md') -Destination $payload
$docDir = (New-Item -ItemType Directory -Path (Join-Path $payload 'docs')).FullName
Copy-Item -LiteralPath (Join-Path $root "docs/RELEASE-NOTES-$version.md") -Destination $docDir
Get-ChildItem -LiteralPath (Join-Path $root 'licenses') |
    Copy-Item -Destination $licenseDir -Recurse
Copy-Item -LiteralPath (Join-Path $BuildDir 'licenses/libFLAC.txt'),
    (Join-Path $BuildDir 'licenses/FLAC-Studio.txt'),
    (Join-Path $QtRoot 'sbom/qtbase-6.12.1.spdx.json'),
    (Join-Path $QtRoot 'sbom/qtmultimedia-6.12.1.spdx.json'),
    (Join-Path $QtRoot 'sbom/qttranslations-6.12.1.spdx.json') -Destination $licenseDir
$licenseCatalog = Get-Content -Raw -LiteralPath (Join-Path $licenseDir 'catalog.json') | ConvertFrom-Json
foreach ($component in $licenseCatalog) {
    foreach ($file in $component.files) {
        if (!(Test-Path -LiteralPath (Join-Path $licenseDir $file) -PathType Leaf)) {
            throw "找不到 $($component.name) 的授權檔：$file"
        }
    }
}

$qtNotices = (New-Item -ItemType Directory -Path (Join-Path $licenseDir 'QtBase')).FullName
& tar -xf $QtSourceArchive -C $qtNotices --strip-components 1 'qtbase-everywhere-src-6.12.1/LICENSES'
if ($LASTEXITCODE -or !(Test-Path -LiteralPath (Join-Path $qtNotices 'LICENSES/LGPL-3.0-only.txt'))) {
    throw '無法取得 Qt Base 原廠授權檔。'
}

$artifacts = [Collections.Generic.List[string]]::new()
$qtCopy = Join-Path $output 'qtbase-everywhere-src-6.12.1.tar.xz'
Copy-Item -LiteralPath $QtSourceArchive -Destination $qtCopy
$artifacts.Add($qtCopy)
$translationsCopy = Join-Path $output 'qttranslations-everywhere-src-6.12.1.tar.xz'
Copy-Item -LiteralPath $QtTranslationsSourceArchive -Destination $translationsCopy
$artifacts.Add($translationsCopy)
$multimediaCopy = Join-Path $output 'qtmultimedia-everywhere-src-6.12.1.tar.xz'
Copy-Item -LiteralPath $QtMultimediaSourceArchive -Destination $multimediaCopy
$artifacts.Add($multimediaCopy)
foreach ($name in $metadataHashes.Keys) {
    $copy = Join-Path $output $name
    Copy-Item -LiteralPath (Join-Path $MetadataArchives $name) -Destination $copy
    $artifacts.Add($copy)
}
$manifest = Get-ChildItem -LiteralPath $payload -Recurse -File | ForEach-Object {
    [ordered]@{
        file = [IO.Path]::GetRelativePath($payload, $_.FullName).Replace('\', '/')
        bytes = $_.Length
        sha256 = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    }
} | Sort-Object { $_.file }
[ordered]@{ version = $version; commit = $revision; files = @($manifest) } |
    ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $payload 'BUILD-MANIFEST.json') -Encoding utf8

$zip = Join-Path $output "FLAC-Studio-$version-x64-Portable.zip"
Compress-Archive -Path (Join-Path $payload '*') -DestinationPath $zip -CompressionLevel Optimal
$artifacts.Add($zip)
$source = Join-Path $output "FLAC-Studio-$version-Source.zip"
& git -C $root archive --format=zip "--prefix=FLAC-Studio-$version/" "--output=$source" $revision
if ($LASTEXITCODE) { throw '原始碼封存失敗。' }
$artifacts.Add($source)

if (!$PortableOnly) {
    $msi = Join-Path $output "FLAC-Studio-$version-x64.msi"
    if (![IO.Path]::IsPathRooted($WixSourceArchive)) { $WixSourceArchive = Join-Path $root $WixSourceArchive }
    & (Join-Path $PSScriptRoot 'build-msi.ps1') -Version $version -Payload $payload -OutputFile $msi -WixSourceArchive $WixSourceArchive
    $artifacts.Add($msi)
    $artifacts.Add((Join-Path $output 'wix-7.0.0-source.zip'))
}
$artifacts | ForEach-Object {
    $digest = (Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash.ToLowerInvariant()
    "$digest  $([IO.Path]::GetFileName($_))"
} | Set-Content -LiteralPath (Join-Path $output 'SHA256SUMS.txt') -Encoding ascii
Write-Output "封裝完成：$output"
