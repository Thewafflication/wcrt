[CmdletBinding()]
param([string]$TinyCc, [string]$RuntimeDirectory, [switch]$CompileOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
. (Join-Path $PSScriptRoot 'test-lib.ps1')
$TinyCc = Resolve-WcrtTinyCc $TinyCc $root
$source = Join-Path $PSScriptRoot 'ms-termination.c'
$cases = [ordered]@{ state = 0 }
if (-not $CompileOnly) {
    $cases['default'] = Get-WcrtFastFailureStatus -FallbackStatus 3
    $cases['custom'] = 42
    $cases['duplicate'] = 42
    $cases['quick'] = 31
}
foreach ($mode in $cases.Keys) {
    $sourceArgs = if ($mode -eq 'state') { @('state', 'unknown') } else { @($mode) }
    Invoke-WcrtCompatibilityTest -TestCase TC-0139 -RepositoryRoot $root `
        -TinyCc $TinyCc -PresenceSource $source -BehaviorSource $source `
        -LanguageMode c11 -Arguments $sourceArgs -ExpectedExitCode $cases[$mode] `
        -CompileOnly:$CompileOnly
    if ($RuntimeDirectory) {
        $packageArgs = if ($mode -eq 'state') { @('state', 'console') } else { @($mode) }
        Invoke-WcrtPackagedCompatibilityTest -TestCase TC-0139 `
            -RepositoryRoot $root -TinyCc $TinyCc -RuntimeDirectory $RuntimeDirectory `
            -BehaviorSource $source -LanguageMode c11 -Arguments $packageArgs `
            -ExpectedExitCode $cases[$mode] -CompileOnly:$CompileOnly
    }
}
