[CmdletBinding()]
param([string]$TinyCc, [string]$RuntimeDirectory, [switch]$CompileOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
. (Join-Path $PSScriptRoot 'test-lib.ps1')
$TinyCc = Resolve-WcrtTinyCc $TinyCc $root
$source = Join-Path $PSScriptRoot 'wide-path.c'
$fixture = Join-Path $root "build/tests/mscompat/tc-0109/fixture-$([guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory -Path $fixture -Force | Out-Null
try {
    Invoke-WcrtCompatibilityTest -TestCase TC-0109 -RepositoryRoot $root `
        -TinyCc $TinyCc -PresenceSource $source -BehaviorSource $source `
        -Arguments @($fixture) -CompileOnly:$CompileOnly
    if ($RuntimeDirectory) {
        Invoke-WcrtPackagedCompatibilityTest -TestCase TC-0109 `
            -RepositoryRoot $root -TinyCc $TinyCc -RuntimeDirectory $RuntimeDirectory `
            -BehaviorSource $source -Arguments @($fixture) -CompileOnly:$CompileOnly
    }
} finally {
    $ownedDirectory = Join-Path $fixture ('wcrt-' + [char]0x6c34)
    $ownedFile = Join-Path $ownedDirectory ('stream-' + [char]::ConvertFromUtf32(0x1f680) + '.bin')
    foreach ($path in $ownedFile, $ownedDirectory, $fixture) {
        if (Test-Path -LiteralPath $path) {
            Remove-Item -LiteralPath $path -Force
        }
    }
}
