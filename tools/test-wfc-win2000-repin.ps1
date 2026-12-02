[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$TinyCc,
    [Parameter(Mandatory)][string]$WfcSource,
    [Parameter(Mandatory)][string]$WcrtBuild,
    [Parameter(Mandatory)][string]$WfcCliDirectory,
    [string]$OutputRoot = 'output/wfc-win2000-repin'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$compiler = (Resolve-Path -LiteralPath $TinyCc).Path
$toolchain = Split-Path -Parent $compiler
$wfc = (Resolve-Path -LiteralPath $WfcSource).Path
$wcrt = (Resolve-Path -LiteralPath $WcrtBuild).Path
$cli = (Resolve-Path -LiteralPath $WfcCliDirectory).Path
$output = [IO.Path]::GetFullPath($OutputRoot, $root)
$rootPrefix = $root + [IO.Path]::DirectorySeparatorChar
if (-not $output.StartsWith($rootPrefix, [StringComparison]::OrdinalIgnoreCase) -or
    $output -in @($wfc, $wcrt, $cli)) {
    throw 'Choose an output directory inside WCRT and separate from the inputs.'
}
New-Item -ItemType Directory -Force -Path $output | Out-Null
$output = (Resolve-Path -LiteralPath $output).Path
$temp = Join-Path $output ('assessment-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $temp | Out-Null
$temp = (Resolve-Path -LiteralPath $temp).Path
if (-not $temp.StartsWith($rootPrefix, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Resolved test directory is outside the WCRT checkout.'
}

$binary = Join-Path $temp 'wfcw2k.exe'
$arguments = @(
    '-Wall', '-nostdlib', '-Wl,-nostdlib', '-Wl,-subsystem=console',
    '-I', (Join-Path $wcrt 'include'),
    (Join-Path $wcrt 'wcrt-startup-console.o'),
    (Join-Path $wfc 'src/win2000/wfcw2k.c'),
    (Join-Path $wcrt 'libwcrt.a'),
    (Join-Path $toolchain 'lib/i386-win32-libtcc1.a'),
    (Join-Path $toolchain 'lib/kernel32.def'),
    '-o', $binary
)
& $compiler @arguments
if ($LASTEXITCODE -ne 0) { throw 'Linking wfcw2k.exe failed.' }

$testDirectory = Join-Path $wfc 'tests/win2000'
$wfcPolicy = Get-Content -LiteralPath (Join-Path $testDirectory 'windows-2000-x86-imports.json') -Raw |
    ConvertFrom-Json
$wcrtPolicy = Get-Content -LiteralPath (Join-Path $root 'tests/windows-2000-x86-imports.json') -Raw |
    ConvertFrom-Json
$wfcImports = @($wfcPolicy.modules.'kernel32.dll')
$combined = (@($wfcImports) + @($wcrtPolicy.modules.'kernel32.dll')) | Sort-Object -Unique
$allowlist = Join-Path $temp 'windows-2000-x86-imports.json'
@{
    minimumTarget = 'Windows 2000'
    architecture = 'x86'
    modules = @{ 'kernel32.dll' = @($combined) }
} | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $allowlist -Encoding utf8NoBOM
$auditParameters = @{
    Binary = $binary
    Allowlist = [IO.Path]::GetRelativePath($root, $allowlist)
    OutputRoot = [IO.Path]::GetRelativePath($root, $temp)
}
$audit = & (Join-Path $PSScriptRoot 'test-windows-2000-imports.ps1') @auditParameters

Copy-Item -LiteralPath (Join-Path $cli 'wfc.exe') -Destination $temp
Copy-Item -LiteralPath (Join-Path $wcrt 'wcrt.dll') -Destination $temp
foreach ($name in 'mscomctl.ocx', 'mscomct2.ocx', 'comdlg32.ocx', 'mswinsck.ocx') {
    $control = Join-Path $cli $name
    if (Test-Path -LiteralPath $control -PathType Leaf) {
        Copy-Item -LiteralPath $control -Destination $temp
    }
}
$driver = Join-Path $temp 'wfc.exe'
$wfcVersion = & $driver --version
if ($LASTEXITCODE -ne 0 -or $wfcVersion -notmatch '^wfc \d+\.\d+\.\d+') {
    throw 'The staged WFC CLI failed its version check.'
}
$checks = [ordered]@{}
Push-Location $temp
try {
    foreach ($name in 'win2000', 'default', 'refusal') {
        $testPath = Join-Path $testDirectory ('run_' + $name + '_test.cmake')
        $work = Join-Path $temp $name
        $cmakeArguments = @(
            "-DWFC=$driver", "-DWORK=$work", "-DPROGRAMS=$(Join-Path $wfc 'tests/native')",
            '-DMINIMUM=32', '-P', $testPath
        )
        $transcript = & cmake @cmakeArguments 2>&1
        $status = $LASTEXITCODE
        $transcriptPath = Join-Path $temp "$name.log"
        $transcript | Set-Content -LiteralPath $transcriptPath -Encoding utf8NoBOM
        if ($status -ne 0) {
            $preview = ($transcript | Select-Object -First 8) -join [Environment]::NewLine
            throw "WFC $name check exited with $status. See $transcriptPath. $preview"
        }
        $checks[$name] = ($transcript | Out-String).Trim()
    }
} finally {
    Pop-Location
}
$report = [ordered]@{
    Status = 'Pass'
    WfcRevision = (& git -C $wfc rev-parse HEAD)
    WfcVersion = $wfcVersion
    Compiler = (& $compiler -v 2>&1 | Select-Object -First 1).ToString()
    Sha256 = $audit.Sha256
    CliSha256 = (Get-FileHash -LiteralPath $driver -Algorithm SHA256).Hash
    WcrtDllSha256 = (Get-FileHash -LiteralPath (Join-Path $wcrt 'wcrt.dll') -Algorithm SHA256).Hash
    StaticLibrarySha256 = (Get-FileHash -LiteralPath (Join-Path $wcrt 'libwcrt.a') -Algorithm SHA256).Hash
    Imports = @($audit.Imports)
    AdditionsToWfcAllowlist = @($audit.Imports | Where-Object { $_.Name -notin $wfcImports } |
        Select-Object -ExpandProperty Name)
    Checks = $checks
}
$report | ConvertTo-Json -Depth 7 |
    Set-Content -LiteralPath (Join-Path $output 'result.json') -Encoding utf8NoBOM
[PSCustomObject]$report
