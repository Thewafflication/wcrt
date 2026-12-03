[CmdletBinding()]
param([string]$TinyCc, [string]$RuntimeDirectory, [switch]$CompileOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
. (Join-Path $PSScriptRoot 'test-lib.ps1')
$TinyCc = Resolve-WcrtTinyCc $TinyCc $root
$source = Join-Path $PSScriptRoot 'ms-libm-x86.c'
$intrinsics = Join-Path $root 'src/platform/windows/ms_libm_x86.S'
Invoke-WcrtCompatibilityTest -TestCase TC-0146 -RepositoryRoot $root `
    -TinyCc $TinyCc -PresenceSource $source -BehaviorSource $source `
    -AdditionalSources $intrinsics -CompileOnly:$CompileOnly
if ($RuntimeDirectory) {
    Invoke-WcrtPackagedCompatibilityTest -TestCase TC-0146 `
        -RepositoryRoot $root -TinyCc $TinyCc -RuntimeDirectory $RuntimeDirectory `
        -BehaviorSource $source -CompileOnly:$CompileOnly
}
