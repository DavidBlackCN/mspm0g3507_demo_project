[CmdletBinding()]
param(
    [ValidateSet('Debug')]
    [string]$Target = 'Debug'
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $PSScriptRoot
$configPath = Join-Path $PSScriptRoot 'config/local.ps1'
$examplePath = Join-Path $PSScriptRoot 'config/local.ps1.example'
$paramsPath = Join-Path $repoRoot "build/$Target/builder.params"
$hexPath = Join-Path $repoRoot "build/$Target/MSPM0G3507.hex"

if (-not (Test-Path -LiteralPath $configPath -PathType Leaf)) {
    throw "Local tool configuration is missing: $configPath. Copy $examplePath to local.ps1 and set the paths."
}

$localConfig = & $configPath
if (-not $localConfig.ContainsKey('EideBuilderPath') -or -not $localConfig.EideBuilderPath) {
    throw 'Tools/config/local.ps1 must define EideBuilderPath.'
}
if (-not (Test-Path -LiteralPath $localConfig.EideBuilderPath -PathType Leaf)) {
    throw "Configured EIDE builder does not exist: $($localConfig.EideBuilderPath)"
}
if (-not (Test-Path -LiteralPath $paramsPath -PathType Leaf)) {
    throw "EIDE build parameters were not found: $paramsPath"
}

Push-Location -LiteralPath $repoRoot
try {
    & $localConfig.EideBuilderPath -p "build/$Target/builder.params" --no-color
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
finally {
    Pop-Location
}

# EIDE may report its optional Windows Copy ELF post-task separately. The HEX
# image is the programming artifact and must exist after a successful build.
if (-not (Test-Path -LiteralPath $hexPath -PathType Leaf)) {
    throw "Build returned success but did not produce the programming image: $hexPath"
}

Write-Host "Build completed: $hexPath"
