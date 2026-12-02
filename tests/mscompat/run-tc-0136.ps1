[CmdletBinding()]
param([string]$TinyCc, [string]$RuntimeDirectory, [switch]$CompileOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
. (Join-Path $PSScriptRoot 'test-lib.ps1')
$TinyCc = Resolve-WcrtTinyCc $TinyCc $root
$source = Join-Path $PSScriptRoot 'ms-failure.c'
$cases = [ordered]@{ filter = 0 }
if (-not $CompileOnly) {
    $cases['fatal'] = Get-WcrtFastFailureStatus -FallbackStatus 0xc0000417
}
foreach ($mode in $cases.Keys) {
    Invoke-WcrtCompatibilityTest -TestCase TC-0136 -RepositoryRoot $root `
        -TinyCc $TinyCc -PresenceSource $source -BehaviorSource $source `
        -Arguments $mode -ExpectedExitCode $cases[$mode] -CompileOnly:$CompileOnly
    if ($RuntimeDirectory) {
        Invoke-WcrtPackagedCompatibilityTest -TestCase TC-0136 `
            -RepositoryRoot $root -TinyCc $TinyCc -RuntimeDirectory $RuntimeDirectory `
            -BehaviorSource $source -Arguments $mode `
            -ExpectedExitCode $cases[$mode] -CompileOnly:$CompileOnly
    }
}
