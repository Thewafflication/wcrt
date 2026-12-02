[CmdletBinding()]
param([string]$TinyCc, [string]$RuntimeDirectory, [switch]$CompileOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
. (Join-Path $PSScriptRoot 'test-lib.ps1')
$TinyCc = Resolve-WcrtTinyCc $TinyCc $root
$source = Join-Path $PSScriptRoot 'narrow-argv.c'
$fixture = Join-Path $root ('build/tests/mscompat/tc-0131/argv-' + [Guid]::NewGuid())
New-Item -ItemType Directory $fixture -Force | Out-Null
$first = Join-Path $fixture 'A.txt'
$second = Join-Path $fixture 'b.txt'
$ignored = Join-Path $fixture 'ignore.bin'
foreach ($path in $first, $second, $ignored) { [IO.File]::WriteAllText($path, '') }
$argsForProbe = @('argument with spaces', (Join-Path $fixture '*.txt'),
    (Join-Path $fixture '*.missing'))
try {
    Invoke-WcrtCompatibilityTest -TestCase TC-0131 -RepositoryRoot $root `
        -TinyCc $TinyCc -PresenceSource $source -BehaviorSource $source `
        -Arguments $argsForProbe -CompileOnly:$CompileOnly
    if ($RuntimeDirectory) {
        Invoke-WcrtPackagedCompatibilityTest -TestCase TC-0131 `
            -RepositoryRoot $root -TinyCc $TinyCc -RuntimeDirectory $RuntimeDirectory `
            -BehaviorSource $source -Arguments $argsForProbe -CompileOnly:$CompileOnly
    }
} finally {
    Remove-Item -LiteralPath $first, $second, $ignored -Force
    Remove-Item -LiteralPath $fixture
}
