[CmdletBinding()]
param([Parameter(Mandatory)][string]$Package)

$ErrorActionPreference = 'Stop'
$packagePath = (Resolve-Path -LiteralPath $Package).Path
$record = Get-Content (Join-Path $packagePath 'result.json') -Raw |
    ConvertFrom-Json
$architecture = [Runtime.InteropServices.RuntimeInformation]::OSArchitecture
if ($architecture -ne [Runtime.InteropServices.Architecture]::Arm64 -or
    ![Runtime.InteropServices.RuntimeInformation]::IsOSPlatform(
        [Runtime.InteropServices.OSPlatform]::Windows)) {
    throw 'This test requires native Windows ARM64.'
}
if ($record.status -ne 'LinkPass' -or $record.architecture -ne 'arm64') {
    throw 'The WFC probe package lacks successful ARM64 link evidence.'
}

$binary = Join-Path $packagePath 'wfc-arm64-compiler.exe'
$runtime = Join-Path $packagePath 'wcrt.dll'
if ((Get-FileHash -LiteralPath $binary).Hash -ne $record.executableSha256 -or
    (Get-FileHash -LiteralPath $runtime).Hash -ne $record.wcrtSha256) {
    throw 'The staged executable or WCRT DLL differs from the link evidence.'
}
$output = & $binary 2>&1
if ($LASTEXITCODE -ne 0 -or ($output -join "`n") -ne 'WFC ARM64 compiler probe passed') {
    throw "The WFC compiler probe failed with exit code $LASTEXITCODE. $output"
}

$result = [PSCustomObject]@{
    TestCase = 'TC-0132'
    Status = 'RuntimePass'
    Architecture = $architecture.ToString()
    WfcRevision = $record.wfcRevision
    ExecutableSha256 = $record.executableSha256
    WcrtSha256 = $record.wcrtSha256
    Output = $output -join "`n"
}
$result | ConvertTo-Json |
    Set-Content -LiteralPath (Join-Path $packagePath 'runtime-result.json') -Encoding utf8NoBOM
$result
