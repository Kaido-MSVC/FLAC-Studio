param([string]$Magick = 'magick')

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$icon = Join-Path $root 'assets/studio-256.png'
$art = Join-Path $root 'packaging'
& $Magick -background white (Join-Path $art 'banner.svg') '(' $icon -resize '40x40' ')' -geometry '+428+9' -composite (Join-Path $art 'banner.png')
if ($LASTEXITCODE) { exit $LASTEXITCODE }
& $Magick -background white (Join-Path $art 'welcome.svg') '(' $icon -resize '104x104' ')' -geometry '+31+74' -composite (Join-Path $art 'welcome.png')
exit $LASTEXITCODE
