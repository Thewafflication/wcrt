[CmdletBinding()]
param([string]$TinyCc)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$buildDirectory = Join-Path $repoRoot 'build\tests\c89\tc-0012'
$executable = Join-Path $buildDirectory 'stdio-test.exe'
$stdinExecutable = Join-Path $buildDirectory 'stdio-stdin-test.exe'
$bulkExecutable = Join-Path $buildDirectory 'stdio-bulk-test.exe'
if ([string]::IsNullOrWhiteSpace($TinyCc)) {
    $TinyCc = Join-Path (Split-Path -Parent $repoRoot) `
        'tcc_package\out\build\x64-debug\package\tcc.exe'
}
New-Item -ItemType Directory -Force -Path $buildDirectory | Out-Null
$sources = @(
    'src\ctype.c', 'src\errno.c', 'src\string.c', 'src\stdlib.c',
    'src\stdio.c', 'src\stdio_format.c', 'src\stdio_scan.c',
    'src\locale.c', 'src\time.c', 'src\wchar_convert.c',
    'src\wchar_format.c', 'src\wchar_io.c', 'src\wchar_scan.c',
    'src\wchar_string.c', 'src\wchar_time.c', 'src\wctype.c',
    'src\platform\windows\clock.c',
    'src\platform\windows\heap.c', 'src\platform\windows\process.c',
    'src\platform\windows\lock.c',
    'src\platform\windows\file.c', 'src\ms_umask.c', 'src\ms_fmode.c',
    'tests\c89\stdio.c'
) | ForEach-Object { Join-Path $repoRoot $_ }
$arguments = @('-std=c89', '-Wall', '-Werror', '-I',
    (Join-Path $repoRoot 'include')) + $sources + @('-o', $executable)
$output = & $TinyCc @arguments 2>&1
if ($LASTEXITCODE -ne 0) {
    throw "TC-0012 build failed:`n$($output | Out-String)"
}
$stdinSources = @(
    'src\errno.c', 'src\string.c', 'src\stdio.c',
    'src\platform\windows\lock.c',
    'src\platform\windows\file.c', 'src\ms_umask.c', 'src\ms_fmode.c',
    'tests\c89\stdio_stdin.c'
) | ForEach-Object { Join-Path $repoRoot $_ }
$bulkSources = @($sources | Select-Object -SkipLast 1) +
    @(Join-Path $repoRoot 'tests\c89\stdio_bulk.c')
$bulkArguments = @('-std=c89', '-Wall', '-Werror', '-I',
    (Join-Path $repoRoot 'include')) + $bulkSources + @('-o', $bulkExecutable)
$bulkOutput = & $TinyCc @bulkArguments 2>&1
if ($LASTEXITCODE -ne 0) {
    throw "TC-0012 bulk I/O build failed:`n$($bulkOutput | Out-String)"
}
$stdinArguments = @('-std=c89', '-Wall', '-Werror', '-I',
    (Join-Path $repoRoot 'include')) + $stdinSources + @('-o', $stdinExecutable)
$stdinOutput = & $TinyCc @stdinArguments 2>&1
if ($LASTEXITCODE -ne 0) {
    throw "TC-0012 standard-input build failed:`n$($stdinOutput | Out-String)"
}
Push-Location $buildDirectory
try {
    $absoluteFirst = Join-Path $buildDirectory 'wcrt-tc-0012-a.tmp'
    $absoluteSecond = Join-Path $buildDirectory 'wcrt-tc-0012-b.tmp'
    & $executable $absoluteFirst $absoluteSecond
    $exitCode = $LASTEXITCODE
    & $bulkExecutable
    if ($LASTEXITCODE -ne 0) {
        throw "TC-0012 bulk I/O regression failed with code $LASTEXITCODE."
    }
} finally {
    Pop-Location
}
if ($exitCode -ne 0) {
    throw "TC-0012 behavior failed with code $exitCode."
}
function Invoke-RedirectedInputCase([string]$Answer) {
    $inputPath = Join-Path $buildDirectory "stdin-$Answer.txt"
    [IO.File]::WriteAllBytes($inputPath,
        [Text.Encoding]::ASCII.GetBytes("$Answer`r`n"))
    $process = Start-Process -FilePath $stdinExecutable `
        -ArgumentList @('redirected', $Answer) `
        -RedirectStandardInput $inputPath -NoNewWindow -Wait -PassThru
    if ($process.ExitCode -ne 0) {
        throw "TC-0012 native redirected stdin '$Answer' failed with " +
            "code $($process.ExitCode)."
    }
}
Invoke-RedirectedInputCase 'n'
Invoke-RedirectedInputCase 'y'
& $stdinExecutable console
if ($LASTEXITCODE -ne 0) {
    throw "TC-0012 console standard input failed with code $LASTEXITCODE."
}
[PSCustomObject]@{
    TestCase = 'TC-0012'
    Requirement = 'REQ-0012'
    Compiler = (& $TinyCc -v 2>&1 | Select-Object -First 1).ToString()
    FunctionsCovered = 41
    FilesAndTemporaryFiles = 'Pass'
    RelativeAndDriveQualifiedPaths = 'Pass'
    CharacterAndDirectIo = 'Pass'
    BulkBinaryReadOperationsAndState = 'Pass'
    BulkBinaryWriteOperationsAndState = 'Pass'
    PositionAndIndicators = 'Pass'
    FormattedOutput = 'Pass'
    FormattedInput = 'Pass'
    TextTranslation = 'Pass'
    RedirectedStandardInputNo = 'Pass'
    RedirectedStandardInputYes = 'Pass'
    RedirectedEndOfFile = 'Pass'
    ConsoleStandardInput = 'Pass'
    ExitCode = 0
}
