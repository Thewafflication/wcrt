[CmdletBinding()]
param([string]$TinyCc, [string]$RuntimeDirectory, [switch]$CompileOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
. (Join-Path $PSScriptRoot 'test-lib.ps1')
$TinyCc = Resolve-WcrtTinyCc $TinyCc $root
$source = Join-Path $PSScriptRoot 'gnu-crt.c'
Invoke-WcrtCompatibilityTest -TestCase TC-0107 -RepositoryRoot $root `
    -TinyCc $TinyCc -PresenceSource $source -BehaviorSource $source `
    -CompileOnly:$CompileOnly
if ($RuntimeDirectory) {
    Invoke-WcrtPackagedCompatibilityTest -TestCase TC-0107 `
        -RepositoryRoot $root -TinyCc $TinyCc -RuntimeDirectory $RuntimeDirectory `
        -BehaviorSource $source -CompileOnly:$CompileOnly
}
if (-not $CompileOnly) {
    $consumers = @(Join-Path $root 'build/tests/mscompat/tc-0107/test.exe')
    if ($RuntimeDirectory) {
        $consumers += Join-Path $RuntimeDirectory 'TC-0107-static.exe'
        $consumers += Join-Path $RuntimeDirectory 'TC-0107-dll.exe'
    }
    foreach ($consumer in $consumers) {
        $diagnostic = (& $consumer fail 2>&1) -join "`n"
        if ($LASTEXITCODE -ne 3 -or
            $diagnostic -notmatch 'Assertion failed: gnu archive, file gnu-crt.c, line 4294967295') {
            throw "TC-0107 assertion diagnostic or exit status was incorrect: $diagnostic"
        }
    }
}
