[CmdletBinding()]
param([string]$TinyCc, [string]$RuntimeDirectory, [switch]$CompileOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
. (Join-Path $PSScriptRoot 'test-lib.ps1')
$TinyCc = Resolve-WcrtTinyCc $TinyCc $root
$source = Join-Path $PSScriptRoot 'ms-math-exception-x86.c'
Invoke-WcrtCompatibilityTest -TestCase TC-0147 -RepositoryRoot $root `
    -TinyCc $TinyCc -PresenceSource $source -BehaviorSource $source -CompileOnly:$CompileOnly
if ($RuntimeDirectory) {
    Invoke-WcrtPackagedCompatibilityTest -TestCase TC-0147 `
        -RepositoryRoot $root -TinyCc $TinyCc -RuntimeDirectory $RuntimeDirectory `
        -BehaviorSource $source -CompileOnly:$CompileOnly
}
