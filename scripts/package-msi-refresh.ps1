param(
    [Parameter(Mandatory)][string]$FromCandidate,
    [Parameter(Mandatory)][string]$OutputDir,
    [string]$WixSourceArchive = 'out/third-party-source/wix-7.0.0-source.zip'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (![IO.Path]::IsPathRooted($FromCandidate)) { $FromCandidate = Join-Path $root $FromCandidate }
if (![IO.Path]::IsPathRooted($OutputDir)) { $OutputDir = Join-Path $root $OutputDir }
if (![IO.Path]::IsPathRooted($WixSourceArchive)) { $WixSourceArchive = Join-Path $root $WixSourceArchive }
$FromCandidate = (Resolve-Path -LiteralPath $FromCandidate).Path
if (Test-Path -LiteralPath $OutputDir) { throw '請指定全新的封裝輸出資料夾。' }

$revision = & git -C $root rev-parse HEAD
if ($LASTEXITCODE -or !$revision) { throw '找不到 Git 提交。' }
$dirty = & git -C $root status --porcelain
if ($LASTEXITCODE -or $dirty) { throw '封裝須對應乾淨的 Git 工作樹。' }

$checksums = @{}
foreach ($line in (Get-Content -LiteralPath (Join-Path $FromCandidate 'SHA256SUMS.txt'))) {
    if ($line -match '^([a-fA-F0-9]{64})  ([^/\\]+)$') { $checksums.Add($Matches[2], $Matches[1]) }
}
$portableNames = @(Get-ChildItem -LiteralPath $FromCandidate -File -Filter 'FLAC-Studio-*-Windows-x64-Portable.zip')
if ($portableNames.Count -ne 1 -or $portableNames[0].Name -notmatch '^FLAC-Studio-(\d+\.\d+\.\d+)-Windows-x64-Portable\.zip$') {
    throw '舊候選版應包含一份可辨識版本的 Portable ZIP。'
}
$version = $Matches[1]
$portable = $portableNames[0].Name
$reused = @($portable, 'qtbase-everywhere-src-6.12.1.tar.xz', 'qttranslations-everywhere-src-6.12.1.tar.xz')
foreach ($name in $reused) {
    if ((Get-FileHash -LiteralPath (Join-Path $FromCandidate $name) -Algorithm SHA256).Hash -ne $checksums[$name]) {
        throw "舊候選版的 SHA-256 不符：$name"
    }
}
$output = (New-Item -ItemType Directory -Path $OutputDir).FullName
$payload = Join-Path $output 'payload'
Expand-Archive -LiteralPath (Join-Path $FromCandidate $portable) -DestinationPath $payload
$manifest = Get-Content -Raw -LiteralPath (Join-Path $payload 'BUILD-MANIFEST.json') | ConvertFrom-Json -AsHashtable
if ($manifest.version -ne $version -or $manifest.commit -notmatch '^[a-fA-F0-9]{40}$') {
    throw 'Portable ZIP 的版本或提交資訊無效。'
}
& git -C $root merge-base --is-ancestor $manifest.commit $revision
if ($LASTEXITCODE) { throw 'Portable ZIP 的提交須為目前提交的祖先。' }
$ignoredSource = @(':(exclude)packaging/**', ':(exclude)README.md', ':(exclude)CHANGELOG.md',
    ':(exclude)VERIFICATION.md', ':(exclude).gitattributes', ':(exclude)scripts/*msi*.ps1',
    ':(exclude)scripts/package.ps1', ':(exclude)scripts/render-installer-assets.ps1')
& git -C $root diff --quiet $manifest.commit $revision -- . @ignoredSource
if ($LASTEXITCODE) { throw '應用程式來源已有變更，請使用完整封裝流程。' }
$project = Get-Content -Raw -LiteralPath (Join-Path $root 'CMakeLists.txt')
if ($project -notmatch ('(?m)^project\(FLACStudio VERSION ' + [regex]::Escape($version) + ' LANGUAGES ')) {
    throw 'Portable ZIP 版本與目前 CMake 專案不同。'
}
$files = @(Get-ChildItem -LiteralPath $payload -Recurse -File -Force)
if ($files.Count -ne $manifest.files.Count + 1) { throw 'Portable ZIP 檔案數量與清單不同。' }
$remaining = [Collections.Generic.Dictionary[string, IO.FileInfo]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($item in $files) {
    $relative = [IO.Path]::GetRelativePath($payload, $item.FullName).Replace('\', '/')
    if ($relative -ne 'BUILD-MANIFEST.json') {
        $remaining.Add($relative, $item)
    }
}
foreach ($file in $manifest.files) {
    $item = $null
    if (!$remaining.Remove([string]$file.file, [ref]$item) -or
        $item.Length -ne $file.bytes -or
        (Get-FileHash -LiteralPath $item.FullName -Algorithm SHA256).Hash -ne $file.sha256) {
        throw "Portable ZIP 有效載荷與原始建置清單不同：$($file.file)"
    }
}
$catalog = Get-Content -Raw -LiteralPath (Join-Path $payload 'licenses/catalog.json') | ConvertFrom-Json
foreach ($component in $catalog) {
    if ($component.name -in 'TagLib', 'utfcpp') {
        $name = $component.source
        if ($name -notmatch '^(taglib|utfcpp)-[0-9.]+\.tar\.gz$' -or
            (Get-FileHash -LiteralPath (Join-Path $FromCandidate $name) -Algorithm SHA256).Hash -ne $checksums[$name]) {
            throw "舊候選版的對應原始碼或 SHA-256 不符：$name"
        }
        $reused += $name
    }
}
if ($remaining.Count) { throw 'Portable ZIP 包含未列入原始建置清單的檔案。' }

$source = "FLAC-Studio-$version-Source.zip"
& git -C $root archive --format=zip "--prefix=FLAC-Studio-$version/" "--output=$(Join-Path $output $source)" $revision
if ($LASTEXITCODE) { throw '原始碼封存失敗。' }
$msiName = "FLAC-Studio-$version-Windows-x64.msi"
& (Join-Path $PSScriptRoot 'build-msi.ps1') -Version $version -Payload $payload -OutputFile (Join-Path $output $msiName) -WixSourceArchive $WixSourceArchive
foreach ($name in $reused) {
    Copy-Item -LiteralPath (Join-Path $FromCandidate $name) -Destination $output
}
@($reused + @($source, $msiName, 'wix-7.0.0-source.zip')) | ForEach-Object {
    $digest = (Get-FileHash -LiteralPath (Join-Path $output $_) -Algorithm SHA256).Hash.ToLowerInvariant()
    "$digest  $_"
} | Set-Content -LiteralPath (Join-Path $output 'SHA256SUMS.txt') -Encoding ascii
Write-Output "安裝程式封裝完成：$output"
Write-Output "應用程式有效載荷提交：$($manifest.commit)"
Write-Output "安裝程式來源提交：$revision"
