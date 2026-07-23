[CmdletBinding()]
param(
    [ValidateSet('Debug')]
    [string]$Target = 'Debug'
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $PSScriptRoot
$configPath = Join-Path $PSScriptRoot 'config/local.ps1'
$hexPath = Join-Path $repoRoot "build/$Target/MSPM0G3507.hex"
$targetConfig = Join-Path $repoRoot 'mspm0l.cfg'

if (-not (Test-Path -LiteralPath $configPath -PathType Leaf)) {
    throw 'Local tool configuration is missing. Copy Tools/config/local.ps1.example to local.ps1 and set the paths.'
}

# Always build first; never program a HEX left by an earlier failed build.
& (Join-Path $PSScriptRoot 'build.ps1') -Target $Target
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$localConfig = & $configPath
foreach ($name in 'OpenOcdPath', 'OpenOcdScripts') {
    if (-not $localConfig.ContainsKey($name) -or -not $localConfig[$name]) {
        throw "Tools/config/local.ps1 must define $name."
    }
}
foreach ($path in @($localConfig.OpenOcdPath, $localConfig.OpenOcdScripts, $targetConfig, $hexPath)) {
    if (-not (Test-Path -LiteralPath $path)) {
        throw "Required flash path does not exist: $path"
    }
}

$openOcdHexPath = $hexPath.Replace('\', '/')
$openOcdTargetConfig = $targetConfig.Replace('\', '/')

# OpenOCD uses stderr for normal status messages; inspect its exit code and
# required program/verify/reset confirmations instead of treating stderr as failure.
$hadNativeErrorPreference = Test-Path -LiteralPath 'Variable:PSNativeCommandUseErrorActionPreference'
$previousErrorActionPreference = $ErrorActionPreference
$ErrorActionPreference = 'Continue'
if ($hadNativeErrorPreference) {
    $previousNativeErrorPreference = $PSNativeCommandUseErrorActionPreference
    $PSNativeCommandUseErrorActionPreference = $false
}
try {
    $openOcdOutput = & $localConfig.OpenOcdPath `
        -s $localConfig.OpenOcdScripts `
        -f 'interface/cmsis-dap.cfg' `
        -f $openOcdTargetConfig `
        -c "program `"$openOcdHexPath`" verify reset exit" 2>&1
    $openOcdExitCode = $LASTEXITCODE
}
finally {
    $ErrorActionPreference = $previousErrorActionPreference
    if ($hadNativeErrorPreference) {
        $PSNativeCommandUseErrorActionPreference = $previousNativeErrorPreference
    }
}
$openOcdOutput | ForEach-Object { Write-Host $_ }

if ($openOcdExitCode -ne 0) { exit $openOcdExitCode }
$outputText = $openOcdOutput | Out-String
foreach ($pattern in 'Programming Finished', 'Verified', 'Resetting Target') {
    if ($outputText -notmatch $pattern) {
        throw "OpenOCD exited successfully but did not report '$pattern'; do not treat this as a completed flash."
    }
}

Write-Host "Flash completed and verified: $hexPath"
