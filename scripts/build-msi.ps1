param(
    [Parameter(Mandatory)][string]$Version,
    [Parameter(Mandatory)][string]$Payload,
    [Parameter(Mandatory)][string]$OutputFile,
    [Parameter(Mandatory)][string]$WixSourceArchive
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$package = Join-Path $root 'packaging'
$Payload = (Resolve-Path -LiteralPath $Payload).Path
$OutputFile = [IO.Path]::GetFullPath($OutputFile)
if (Test-Path -LiteralPath $OutputFile) { throw '請指定尚未存在的 MSI 路徑。' }
$WixSourceArchive = (Resolve-Path -LiteralPath $WixSourceArchive).Path
if ((Get-FileHash -LiteralPath $WixSourceArchive -Algorithm SHA256).Hash -ne
    '7383D9B68F9AD31188566D0E6CB0B0D59B0056E55B8959E736CD83BC38EB548F') {
    throw 'WiX Toolset 7.0.0 對應原始碼的 SHA-256 不符。'
}

function ConvertTo-LicenseRtf([string]$Text) {
    $rtf = [Text.StringBuilder]::new('{\rtf1\ansi\ansicpg1252\uc1\deff0{\fonttbl{\f0 Segoe UI;}}\viewkind4\f0\fs18 ')
    foreach ($ch in $Text.Replace([string][char]13, '').ToCharArray()) {
        switch ([int]$ch) {
            10 { [void]$rtf.Append('\par '); break }
            92 { [void]$rtf.Append('\\'); break }
            123 { [void]$rtf.Append('\{'); break }
            125 { [void]$rtf.Append('\}'); break }
            default {
                $code = [int]$ch
                if ($code -gt 127) {
                    if ($code -gt 32767) { $code -= 65536 }
                    [void]$rtf.Append('\u').Append($code).Append('?')
                } else {
                    [void]$rtf.Append($ch)
                }
            }
        }
    }
    [void]$rtf.Append('}')
    $rtf.ToString()
}

$work = New-Item -ItemType Directory -Path (Join-Path ([IO.Path]::GetTempPath()) ('FLAC-Studio-Wix-' + [guid]::NewGuid()))
try {
    $productCode = [guid]::NewGuid().ToString('B').ToUpperInvariant()
    $studioLicense = Get-Content -Raw -LiteralPath (Join-Path $root 'LICENSE')
    $wixLicense = Get-Content -Raw -LiteralPath (Join-Path $package 'MS-RL.txt')
    $newline = [string][char]10
    $wixNotice = @(
        'WiX Toolset UI and Util extensions 7.0.0'
        'Copyright (c) .NET Foundation and contributors.'
        'Corresponding source: wix-7.0.0-source.zip'
        'https://github.com/wixtoolset/wix/tree/b8977d6f88e7b68e000bac226a2814f236770570'
        ''
        $wixLicense
    ) -join $newline
    $common = @('build', (Join-Path $package 'FLACStudio.wxs'), '-arch', 'x64',
        '-ext', 'WixToolset.UI.wixext/7.0.0', '-pdbtype', 'none',
        '-ext', 'WixToolset.Util.wixext/7.0.0',
        '-cc', (Join-Path $work 'cabinets'),
        '-d', "StudioVersion=$Version", '-d', "StudioProductCode=$productCode",
        '-d', "StudioIcon=$(Join-Path $root 'assets/studio.ico')",
        '-d', "StudioBanner=$(Join-Path $package 'banner.png')",
        '-d', "StudioWelcome=$(Join-Path $package 'welcome.png')",
        '-b', "studio=$Payload")
    $cultures = [ordered]@{'en-us' = '1033'; 'zh-tw' = '1028'; 'ja-jp' = '1041'}
    $base = Join-Path $work 'en-us.msi'
    foreach ($culture in $cultures.Keys) {
        $license = Join-Path $work "$culture.rtf"
        $notice = Get-Content -Raw -LiteralPath (Join-Path $package "license-notice.$culture.txt")
        $licenseText = @($studioLicense.TrimEnd([char]13, [char]10), $notice.TrimEnd(), $wixNotice) -join ($newline * 2)
        [IO.File]::WriteAllText($license, (ConvertTo-LicenseRtf $licenseText), [Text.Encoding]::ASCII)
        $localized = Join-Path $work "$culture.msi"
        & wix @common -culture $culture -loc (Join-Path $package "FLACStudio.$culture.wxl") -d "StudioLicenseRtf=$license" -out $localized
        if ($LASTEXITCODE) { throw "WiX 無法建置 $culture 安裝介面。" }
        & wix msi validate $localized
        if ($LASTEXITCODE) { throw "$culture MSI 未通過 Windows Installer ICE 檢查。" }
        if ($culture -ne 'en-us') {
            $transform = Join-Path $work "$culture.mst"
            & wix msi transform -t language -serr f $base $localized -out $transform
            if ($LASTEXITCODE) { throw "WiX 無法建立 $culture 語言轉換。" }
        }
    }

    Add-Type -Path (Join-Path $package 'EmbedLanguageTransforms.cs')
    [EmbedLanguageTransforms]::Add($base, @('1028', '1041'),
        @((Join-Path $work 'zh-tw.mst'), (Join-Path $work 'ja-jp.mst')))
    & wix msi validate $base
    if ($LASTEXITCODE) { throw '內嵌語言轉換後的 MSI 未通過 Windows Installer ICE 檢查。' }
    Copy-Item -LiteralPath $base -Destination $OutputFile
    $wixSourceCopy = Join-Path (Split-Path -Parent $OutputFile) 'wix-7.0.0-source.zip'
    Copy-Item -LiteralPath $WixSourceArchive -Destination $wixSourceCopy
    Write-Output "MSI ProductCode $productCode"
} finally {
    $temp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd('\')
    if ($work.Parent.FullName.TrimEnd('\') -eq $temp -and $work.Name -match '^FLAC-Studio-Wix-[0-9a-f-]{36}$') {
        Remove-Item -LiteralPath $work.FullName -Recurse -Force
    }
}
