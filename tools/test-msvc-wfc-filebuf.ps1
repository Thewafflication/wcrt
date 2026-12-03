[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('x86', 'x64', 'arm64')][string]$Architecture,
    [Parameter(Mandatory)][string]$RuntimeDirectory,
    [switch]$CompileOnly
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$runtimeDll = (Resolve-Path (Join-Path $RuntimeDirectory 'wcrt.dll')).Path
$source = Join-Path $repoRoot 'tests/cpp/msvc-filebuf.cpp'
$stage = Join-Path $repoRoot "output/msvc-filebuf/$Architecture"
New-Item -ItemType Directory -Path $stage -Force | Out-Null
Copy-Item -LiteralPath $runtimeDll -Destination $stage -Force

# The C runtime runs the MSVC host process. The listed stream operations
# and the Microsoft buffer query must all use WCRT's FILE implementation.
$exports = @(
    '_fseeki64', '_get_stream_buffer_pointers', '_lock_file', '_unlock_file',
    'fclose', 'fflush', 'fgetc', 'fgetpos', 'fopen', 'fputc', 'fread', 'fsetpos',
    'fwrite', 'remove', 'setvbuf', 'tmpnam', 'ungetc'
)
Push-Location $stage
try {
    @('LIBRARY wcrt.dll', 'EXPORTS') + $exports |
        Set-Content -LiteralPath 'probe.def' -Encoding ascii
    & lib.exe /nologo "/machine:$Architecture" /def:probe.def /out:probe.lib
    if ($LASTEXITCODE -ne 0) { throw 'MSVC probe import library generation failed.' }
    & cl.exe /nologo /std:c++17 /EHsc /MD /W4 $source probe.lib /Fe:probe.exe
    if ($LASTEXITCODE -ne 0) { throw 'MSVC filebuf probe build failed.' }

    $imports = & dumpbin.exe /nologo /imports:wcrt.dll probe.exe
    if ($LASTEXITCODE -ne 0) { throw 'Unable to inspect the WCRT import table.' }
    foreach ($symbol in $exports) {
        if (!($imports -match "\s$([regex]::Escape($symbol))$")) {
            throw "The MSVC filebuf probe does not import $symbol from WCRT."
        }
    }
    if (!$CompileOnly) {
        & ./probe.exe
        if ($LASTEXITCODE -ne 0) { throw "MSVC filebuf failed with exit code $LASTEXITCODE." }
    }
    [PSCustomObject]@{
        Architecture = $Architecture
        Imports = $exports.Count
        Status = if ($CompileOnly) { 'LinkPass' } else { 'RuntimePass' }
    }
} finally {
    Pop-Location
}
