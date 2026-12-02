[CmdletBinding()]
param([string]$TinyCc, [string]$RuntimeDirectory, [switch]$CompileOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
. (Join-Path $PSScriptRoot 'test-lib.ps1')
$TinyCc = Resolve-WcrtTinyCc $TinyCc $root
$source = Join-Path $PSScriptRoot 'ms-thread-settings.c'
Invoke-WcrtCompatibilityTest -TestCase TC-0137 -RepositoryRoot $root `
    -TinyCc $TinyCc -PresenceSource $source -BehaviorSource $source -CompileOnly:$CompileOnly
if ($RuntimeDirectory) {
    Invoke-WcrtPackagedCompatibilityTest -TestCase TC-0137 `
        -RepositoryRoot $root -TinyCc $TinyCc -RuntimeDirectory $RuntimeDirectory `
        -BehaviorSource $source -CompileOnly:$CompileOnly
    if (-not $CompileOnly) {
        $dll = (Resolve-Path -LiteralPath (Join-Path $RuntimeDirectory 'wcrt.dll')).Path
        $probe = Join-Path $root 'build/tests/mscompat/tc-0137/test.exe'
        & $probe $dll
        if ($LASTEXITCODE -ne 0) { throw "TC-0137 DLL reload failed with code $LASTEXITCODE." }
    }
}
