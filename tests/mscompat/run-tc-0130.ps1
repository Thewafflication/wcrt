[CmdletBinding()]
param([string]$TinyCc, [string]$RuntimeDirectory, [switch]$CompileOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
. (Join-Path $PSScriptRoot 'test-lib.ps1')
$TinyCc = Resolve-WcrtTinyCc $TinyCc $root
$source = Join-Path $PSScriptRoot 'process-exit.c'
$cases = [ordered]@{ normal = 23; quick = 37; 'quick-status' = 29 }
foreach ($mode in $cases.Keys) {
    Invoke-WcrtCompatibilityTest -TestCase TC-0130 -RepositoryRoot $root `
        -TinyCc $TinyCc -PresenceSource $source -BehaviorSource $source `
        -LanguageMode c11 -Arguments $mode -ExpectedExitCode $cases[$mode] `
        -CompileOnly:$CompileOnly
    if ($RuntimeDirectory) {
        Invoke-WcrtPackagedCompatibilityTest -TestCase TC-0130 `
            -RepositoryRoot $root -TinyCc $TinyCc -RuntimeDirectory $RuntimeDirectory `
            -BehaviorSource $source -LanguageMode c11 -Arguments $mode `
            -ExpectedExitCode $cases[$mode] -CompileOnly:$CompileOnly
    }
    if ($CompileOnly) { break }
}
