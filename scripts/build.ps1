param(
    [Parameter(Mandatory)][string]$QtRoot,
    [string]$FlacSource = '',
    [string]$MetadataArchives = '',
    [string]$BuildDir = 'build/release',
    [ValidateSet('Release', 'Debug', 'RelWithDebInfo')][string]$Configuration = 'Release',
    [switch]$Analyze,
    [switch]$Asan,
    [switch]$MetadataOracles,
    [string]$PythonExecutable = '',
    [switch]$SkipTests,
    [string]$TakSdk = ''
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$revision = & git -C $projectRoot rev-parse HEAD 2>$null
$cleanAtStart = $LASTEXITCODE -eq 0 -and -not (& git -C $projectRoot status --porcelain)
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw '找不到 MSVC x64 開發工具。' }
$developerShell = Join-Path $vs 'Common7/Tools/Launch-VsDevShell.ps1'
& $developerShell -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
$env:VSLANG = '1033'
$QtRoot = (Resolve-Path -LiteralPath $QtRoot).Path
if ($FlacSource) { $FlacSource = (Resolve-Path -LiteralPath $FlacSource).Path }
if ($MetadataArchives) { $MetadataArchives = (Resolve-Path -LiteralPath $MetadataArchives).Path }
if ($TakSdk) { $TakSdk = (Resolve-Path -LiteralPath $TakSdk).Path }
if (![IO.Path]::IsPathRooted($BuildDir)) { $BuildDir = Join-Path $projectRoot $BuildDir }
$python = @()
if ($PythonExecutable) { $python += "-DPython3_EXECUTABLE=$PythonExecutable" }
& cmake -S $projectRoot -B $BuildDir -G Ninja "-DCMAKE_PREFIX_PATH=$QtRoot" "-DCMAKE_BUILD_TYPE=$Configuration" "-DSTUDIO_FLAC_SOURCE=$FlacSource" "-DSTUDIO_METADATA_ARCHIVES=$MetadataArchives" "-DSTUDIO_ANALYZE=$($Analyze.IsPresent)" "-DSTUDIO_ASAN=$($Asan.IsPresent)" "-DSTUDIO_METADATA_ORACLES=$($MetadataOracles.IsPresent)" "-DSTUDIO_TAK=$([bool]$TakSdk)" "-DSTUDIO_TAK_SDK=$TakSdk" @python
if ($LASTEXITCODE) { exit $LASTEXITCODE }
& cmake --build $BuildDir
if ($LASTEXITCODE) { exit $LASTEXITCODE }
if (!$SkipTests) {
    & ctest --test-dir $BuildDir --output-on-failure
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
}

if (!$SkipTests -and !$Analyze -and !$Asan -and $Configuration -eq 'Release' -and $cleanAtStart) {
    $current = & git -C $projectRoot rev-parse HEAD
    $dirty = & git -C $projectRoot status --porcelain
    if ($current -eq $revision -and !$dirty) {
        $digests = [ordered]@{}
        foreach ($name in 'FLACStudio.exe','flac-studio-cli.exe') {
            $digests[$name] = (Get-FileHash -LiteralPath (Join-Path $BuildDir "bin/$name") -Algorithm SHA256).Hash
        }
        $takEnabled = [bool](Get-Content -LiteralPath (Join-Path $BuildDir 'CMakeCache.txt') |
            Where-Object { $_ -match '^STUDIO_TAK:BOOL=(ON|TRUE|1)$' })
        [ordered]@{ commit = $revision; tak_enabled = $takEnabled; executables = $digests } | ConvertTo-Json |
            Set-Content -LiteralPath (Join-Path $BuildDir 'BUILD-RECEIPT.json') -Encoding utf8
    }
}
