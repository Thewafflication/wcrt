[CmdletBinding()]
param([string]$TinyCc, [string]$RuntimeDirectory, [switch]$CompileOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
. (Join-Path $PSScriptRoot 'test-lib.ps1')
$TinyCc = Resolve-WcrtTinyCc $TinyCc $root
$source = Join-Path $PSScriptRoot 'ms-failure.c'
$cases = [ordered]@{ filter = 0 }
if (-not $CompileOnly) {
    if (-not ('WcrtTests.FastFailPlatform' -as [type])) {
        Add-Type -MemberDefinition @'
        [System.Runtime.InteropServices.DllImport("kernel32.dll")]
        public static extern bool IsProcessorFeaturePresent(uint feature);
'@ -Name FastFailPlatform -Namespace WcrtTests
    }
    $cases['fatal'] = if ([WcrtTests.FastFailPlatform]::IsProcessorFeaturePresent(23)) {
        0xc0000409
    } else {
        0xc0000417
    }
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
