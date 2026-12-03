[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [ValidateSet('x86', 'x64', 'arm64')]
    [string]$Architecture,

    [Parameter(Mandatory)]
    [string]$TinyCc
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
. (Join-Path $repoRoot 'tests\test-logging.ps1')
. (Join-Path $repoRoot 'tests\native-test-diagnostics.ps1')
$diagnosticTinyCc = Get-WcrtDiagnosticTinyCc -TinyCc $TinyCc `
    -RepositoryRoot $repoRoot
$outputDirectory = Join-Path $repoRoot `
    "output\test-results\$Architecture"
$tests = @(
    @('TC-0147', 'REQ-0147', 'Microsoft compatibility', 'x86 floating-point exceptions',
        'tests\\mscompat\\run-tc-0147.ps1', 'x86'),
    @('TC-0146', 'REQ-0146', 'Microsoft compatibility', 'x86 register math and floating-point control',
        'tests\\mscompat\\run-tc-0146.ps1', 'x86'),
    @('TC-0145', 'REQ-0145', 'Microsoft compatibility', 'Microsoft debug heap',
        'tests\\mscompat\\run-tc-0145.ps1'),
    @('TC-0144', 'REQ-0144', 'Microsoft compatibility', 'Microsoft debug reports',
        'tests\\mscompat\\run-tc-0144.ps1'),
    @('TC-0143', 'REQ-0143', 'Microsoft compatibility', 'C++ stream buffer pointers',
        'tests\\mscompat\\run-tc-0143.ps1'),
    @('TC-0142', 'REQ-0142', 'Microsoft compatibility', 'Stream commit mode',
        'tests\\mscompat\\run-tc-0142.ps1'),
    @('TC-0141', 'REQ-0141', 'Microsoft compatibility', 'Math error callback',
        'tests\\mscompat\\run-tc-0141.ps1'),
    @('TC-0140', 'REQ-0140', 'Microsoft compatibility', 'Executable exception filter',
        'tests\\mscompat\\run-tc-0140.ps1'),
    @('TC-0139', 'REQ-0139', 'Microsoft compatibility', 'Startup and termination entry points',
        'tests\\mscompat\\run-tc-0139.ps1'),
    @('TC-0138', 'REQ-0138', 'Microsoft compatibility', 'Microsoft formatted output',
        'tests\\mscompat\\run-tc-0138.ps1'),
    @('TC-0137', 'REQ-0137', 'Microsoft compatibility', 'Thread locale and invalid parameter handlers',
        'tests\\mscompat\\run-tc-0137.ps1'),
    @('TC-0136', 'REQ-0136', 'Microsoft compatibility', 'Runtime failure entry points',
        'tests\\mscompat\\run-tc-0136.ps1'),
    @('TC-0131', 'REQ-0131', 'Microsoft compatibility', 'Narrow process argument modes',
        'tests\\mscompat\\run-tc-0131.ps1'),
    @('TC-0130', 'REQ-0130', 'Microsoft compatibility', 'Process exit callbacks',
        'tests\\mscompat\\run-tc-0130.ps1'),
    @('TC-0129', 'REQ-0129', 'Microsoft compatibility', 'Recursive stream locks',
        'tests\mscompat\run-tc-0129.ps1'),
    @('TC-0128', 'REQ-0128', 'Microsoft compatibility', 'Allocation failure handler',
        'tests\mscompat\run-tc-0128.ps1'),
    @('TC-0127', 'REQ-0127', 'Microsoft compatibility', 'Allocation size query',
        'tests\mscompat\run-tc-0127.ps1'),
    @('TC-0124', 'REQ-0124', 'Microsoft compatibility', 'Floating-point classification helpers',
        'tests\mscompat\run-tc-0124.ps1'),
    @('TC-0123', 'REQ-0123', 'Microsoft compatibility', 'Module initializer and exit tables',
        'tests\mscompat\run-tc-0123.ps1'),
    @('TC-0121', 'REQ-0121', 'Microsoft compatibility', 'Bounded UTF-16 path components',
        'tests\mscompat\run-tc-0121.ps1'),
    @('TC-0118', 'REQ-0118', 'Microsoft compatibility', 'WFC CRT startup and utility helpers',
        'tests\mscompat\run-tc-0118.ps1'),
    @('TC-0115', 'REQ-0115', 'Microsoft compatibility', 'Narrow process environment vector',
        'tests\mscompat\run-tc-0115.ps1'),
    @('TC-0114', 'REQ-0114', 'Microsoft compatibility', 'Bounded wide-string operations',
        'tests\mscompat\run-tc-0114.ps1'),
    @('TC-0112', 'REQ-0112', 'Microsoft compatibility', 'Caller-owned local calendar',
        'tests\mscompat\run-tc-0112.ps1'),
    @('TC-0111', 'REQ-0111', 'Microsoft compatibility', 'Owned environment copies',
        'tests\mscompat\run-tc-0111.ps1'),
    @('TC-0109', 'REQ-0109', 'Microsoft compatibility', 'Native UTF-16 paths',
        'tests\mscompat\run-tc-0109.ps1'),
    @('TC-0107', 'REQ-0107', 'Microsoft compatibility', 'GNU archive stdio and assertion adapters',
        'tests\mscompat\run-tc-0107.ps1'),
    @('TC-0106', 'REQ-0106', 'Microsoft compatibility', 'Native thread startup and exit',
        'tests\mscompat\run-tc-0106.ps1'),
    @('TC-0104', 'REQ-0104', 'Microsoft compatibility', 'Secure random integer',
        'tests\mscompat\run-tc-0104.ps1'),
    @('TC-0019', 'REQ-0019', 'C99', 'Bounded formatted output',
        'tests\c99\run-tc-0019.ps1'),
    @('TC-0021', 'REQ-0021', 'C99', 'Boolean type and values',
        'tests\c99\run-tc-0021.ps1'),
    @('TC-0022', 'REQ-0022', 'C99', 'Fixed-width integer interface',
        'tests\c99\run-tc-0022.ps1'),
    @('TC-0023', 'REQ-0023', 'C99', 'Long-long limits',
        'tests\c99\run-tc-0023.ps1'),
    @('TC-0024', 'REQ-0024', 'C99', 'Floating-point characteristics',
        'tests\c99\run-tc-0024.ps1'),
    @('TC-0025', 'REQ-0025', 'C99',
        'Variable arguments and restrict contracts',
        'tests\c99\run-tc-0025.ps1'),
    @('TC-0026', 'REQ-0026', 'C99', 'Alternative operator spellings',
        'tests\c99\run-tc-0026.ps1'),
    @('TC-0027', 'REQ-0027', 'C99', 'Greatest-width integer interfaces',
        'tests\c99\run-tc-0027.ps1'),
    @('TC-0028', 'REQ-0028', 'C99', 'C99 general utilities',
        'tests\c99\run-tc-0028.ps1'),
    @('TC-0029', 'REQ-0029', 'C99', 'C99 narrow formatted output',
        'tests\c99\run-tc-0029.ps1'),
    @('TC-0030', 'REQ-0030', 'C99', 'C99 narrow formatted input',
        'tests\c99\run-tc-0030.ps1'),
    @('TC-0033', 'REQ-0033', 'C99',
        'Windows UTF-16 and wide-character ABI',
        'tests\c99\run-tc-0033.ps1'),
    @('TC-0031', 'REQ-0031', 'C99', 'C99 wide-character utilities',
        'tests\c99\run-tc-0031.ps1'),
    @('TC-0032', 'REQ-0032', 'C99',
        'C99 wide-character classification',
        'tests\c99\run-tc-0032.ps1'),
    @('TC-0035', 'REQ-0035', 'C99',
        'Real mathematics and classification',
        'tests\c99\run-tc-0035.ps1'),
    @('TC-0036', 'REQ-0036', 'C99',
        'Floating-point environment',
        'tests\c99\run-tc-0036.ps1'),
    @('TC-0037', 'REQ-0037', 'C99',
        'Complex arithmetic',
        'tests\c99\run-tc-0037.ps1'),
    @('TC-0038', 'REQ-0038', 'C99',
        'Type-generic mathematics',
        'tests\c99\run-tc-0038.ps1'),
    @('TC-0039', 'REQ-0039', 'C99', 'Narrow numeric text interchange',
        'tests\c99\run-tc-0039.ps1'),
    @('TC-0040', 'REQ-0040', 'C99',
        'Existing-header C99 integration audit',
        'tests\c99\run-tc-0040.ps1'),
    @('TC-0041', 'REQ-0041', 'C99', 'C99 conformance profile',
        'tests\c99\run-tc-0041.ps1'),
    @('TC-0042', 'REQ-0042', 'C99',
        'C99 compatibility and target validation',
        'tests\c99\run-tc-0042.ps1'),
    @('TC-0020', 'REQ-0020', 'Microsoft compatibility',
        'Legacy bounded formatted output',
        'tests\mscompat\run-tc-0020.ps1'),
    @('TC-0043', 'REQ-0043', 'Microsoft compatibility',
        'Low-level I/O header baseline',
        'tests\mscompat\run-tc-0043.ps1'),
    @('TC-0044', 'REQ-0044', 'Microsoft compatibility',
        'Stream file descriptor',
        'tests\mscompat\run-tc-0044.ps1'),
    @('TC-0045', 'REQ-0045', 'Microsoft compatibility',
        'Case-insensitive strings',
        'tests\mscompat\run-tc-0045.ps1'),
    @('TC-0046', 'REQ-0046', 'Microsoft compatibility',
        'Secure narrow stdio',
        'tests\mscompat\run-tc-0046.ps1'),
    @('TC-0047', 'REQ-0047', 'Microsoft compatibility',
        'Secure narrow string operations',
        'tests\mscompat\run-tc-0047.ps1'),
    @('TC-0048', 'REQ-0048', 'Microsoft compatibility',
        'Explicit-width file-time update',
        'tests\mscompat\run-tc-0048.ps1'),
    @('TC-0049', 'REQ-0049', 'Microsoft compatibility',
        '64-bit file status and x86 alias',
        'tests\mscompat\run-tc-0049.ps1'),
    @('TC-0050', 'REQ-0050', 'POSIX compatibility',
        'Compatibility selection and error names',
        'tests\posix\run-tc-0050.ps1'),
    @('TC-0051', 'REQ-0051', 'POSIX compatibility',
        'File status and timestamp adapters',
        'tests\posix\run-tc-0051.ps1'),
    @('TC-0052', 'REQ-0052', 'POSIX compatibility',
        'Directory stream adapters',
        'tests\posix\run-tc-0052.ps1'),
    @('TC-0053', 'REQ-0053', 'Microsoft compatibility',
        'In-place string transformations',
        'tests\mscompat\run-tc-0053.ps1'),
    @('TC-0054', 'REQ-0054', 'Microsoft compatibility',
        'Allocated string duplication',
        'tests\mscompat\run-tc-0054.ps1'),
    @('TC-0055', 'REQ-0055', 'Microsoft compatibility',
        'In-place string character replacement',
        'tests\mscompat\run-tc-0055.ps1'),
    @('TC-0056', 'REQ-0056', 'Microsoft compatibility',
        'Integer-to-string conversions',
        'tests\mscompat\run-tc-0056.ps1'),
    @('TC-0057', 'REQ-0057', 'Microsoft compatibility',
        'Case-insensitive memory comparison',
        'tests\mscompat\run-tc-0057.ps1'),
    @('TC-0058', 'REQ-0058', 'POSIX compatibility',
        'Case-insensitive string comparison',
        'tests\posix\run-tc-0058.ps1'),
    @('TC-0059', 'REQ-0059', 'POSIX compatibility',
        'Allocated string duplication',
        'tests\posix\run-tc-0059.ps1'),
    @('TC-0060', 'REQ-0060', 'POSIX compatibility',
        'Process identification',
        'tests\posix\run-tc-0060.ps1'),
    @('TC-0061', 'REQ-0061', 'POSIX compatibility',
        'Filesystem-name removal',
        'tests\posix\run-tc-0061.ps1'),
    @('TC-0062', 'REQ-0062', 'Microsoft compatibility',
        'Filesystem-name removal',
        'tests\mscompat\run-tc-0062.ps1'),
    @('TC-0063', 'REQ-0063', 'Microsoft compatibility',
        'Path accessibility',
        'tests\mscompat\run-tc-0063.ps1'),
    @('TC-0064', 'REQ-0064', 'Microsoft compatibility',
        'Directory creation',
        'tests\mscompat\run-tc-0064.ps1'),
    @('TC-0065', 'REQ-0065', 'POSIX compatibility',
        'Path access and directory creation',
        'tests\posix\run-tc-0065.ps1'),
    @('TC-0066', 'REQ-0066', 'POSIX compatibility',
        'Microsecond wall-clock time',
        'tests\posix\run-tc-0066.ps1'),
    @('TC-0067', 'REQ-0067', 'POSIX compatibility',
        'Shared descriptor input and output',
        'tests\posix\run-tc-0067.ps1'),
    @('TC-0068', 'REQ-0068', 'POSIX compatibility',
        'Filename pattern matching',
        'tests\posix\run-tc-0068.ps1'),
    @('TC-0069', 'REQ-0069', 'POSIX compatibility',
        'Command-line option parsing',
        'tests\posix\run-tc-0069.ps1'),
    @('TC-0070', 'REQ-0070', 'POSIX compatibility',
        'Shell command streams',
        'tests\posix\run-tc-0070.ps1'),
    @('TC-0071', 'REQ-0071', 'POSIX compatibility',
        'Selected POSIX threads',
        'tests\posix\run-tc-0071.ps1'),
    @('TC-0072', 'REQ-0072', 'POSIX compatibility',
        'Read-only file mapping',
        'tests\posix\run-tc-0072.ps1'),
    @('TC-0073', 'REQ-0073', 'WCRT extensions',
        'Worker thread pool',
        'tests\posix\run-tc-0073.ps1'),
    @('TC-0074', 'REQ-0074', 'WCRT extensions',
        'Thread-safe stream allocation',
        'tests\posix\run-tc-0074.ps1'),
    @('TC-0075', 'REQ-0075', 'WCRT extensions',
        'Processor capabilities and counts',
        'tests\wcrt\run-tc-0075.ps1'),
    @('TC-0076', 'REQ-0076', 'Microsoft compatibility',
        'Narrow path construction and decomposition',
        'tests\mscompat\run-tc-0076.ps1'),
    @('TC-0077', 'REQ-0077', 'Microsoft compatibility',
        'I64 integer formatted input and output',
        'tests\mscompat\run-tc-0077.ps1'),
    @('TC-0078', 'REQ-0078', 'Microsoft compatibility',
        'Narrow 64-bit integer conversions',
        'tests\mscompat\run-tc-0078.ps1'),
    @('TC-0079', 'REQ-0079', 'Microsoft compatibility',
        'VC6 consumer header foundation',
        'tests\mscompat\run-tc-0079.ps1'),
    @('TC-0080', 'REQ-0080', 'Microsoft compatibility',
        'Narrow directory change and removal',
        'tests\mscompat\run-tc-0080.ps1'),
    @('TC-0082', 'REQ-0082', 'Microsoft compatibility',
        'Descriptor translation mode', 'tests\mscompat\run-tc-0082.ps1'),
    @('TC-0083', 'REQ-0083', 'Microsoft compatibility',
        'Shared descriptor opening', 'tests\mscompat\run-tc-0083.ps1'),
    @('TC-0084', 'REQ-0084', 'Microsoft compatibility',
        'Drive queries', 'tests\mscompat\run-tc-0084.ps1'),
    @('TC-0085', 'REQ-0085', 'Microsoft compatibility',
        'Drive directory adapters', 'tests\mscompat\run-tc-0085.ps1'),
    @('TC-0095', 'REQ-0095', 'Microsoft compatibility',
        'Explicit calendar-time32 source route', 'tests\mscompat\run-tc-0095.ps1'),
    @('TC-0096', 'REQ-0096', 'Microsoft compatibility',
        'Explicit narrow filename enumeration', 'tests\mscompat\run-tc-0096.ps1'),
    @('TC-0097', 'REQ-0097', 'Microsoft compatibility',
        'Byte-pair copying', 'tests\mscompat\run-tc-0097.ps1'),
    @('TC-0098', 'REQ-0098', 'Microsoft compatibility',
        'Descriptor range locking', 'tests\mscompat\run-tc-0098.ps1'),
    @('TC-0099', 'REQ-0099', 'Microsoft compatibility',
        'Descriptor create/truncate', 'tests\mscompat\run-tc-0099.ps1'),
    @('TC-0100', 'REQ-0100', 'Microsoft compatibility',
        'Narrow-time wide-size enumeration', 'tests\mscompat\run-tc-0100.ps1'),
    @('TC-0101', 'REQ-0101', 'Microsoft compatibility',
        'Process creation mask', 'tests\mscompat\run-tc-0101.ps1'),
    @('TC-0102', 'REQ-0102', 'Microsoft compatibility',
        'Default translation-mode data', 'tests\mscompat\run-tc-0102.ps1'),
    @('TC-0103', 'REQ-0103', 'Microsoft compatibility',
        'Bounded sentinel copying', 'tests\mscompat\run-tc-0103.ps1'),
    @('TC-0094', 'REQ-0094', 'Microsoft compatibility',
        'Descriptor resize', 'tests\mscompat\run-tc-0094.ps1'),
    @('TC-0093', 'REQ-0093', 'Microsoft compatibility',
        'Descriptor file-time updates', 'tests\mscompat\run-tc-0093.ps1'),
    @('TC-0092', 'REQ-0092', 'Microsoft compatibility',
        'Selected Microsoft error names', 'tests\mscompat\run-tc-0092.ps1'),
    @('TC-0091', 'REQ-0091', 'Microsoft compatibility',
        'Explicit utime32 source route', 'tests\mscompat\run-tc-0091.ps1'),
    @('TC-0090', 'REQ-0090', 'Microsoft compatibility',
        'Native handle adoption', 'tests\mscompat\run-tc-0090.ps1'),
    @('TC-0089', 'REQ-0089', 'Microsoft compatibility',
        'Physical descriptor EOF', 'tests\mscompat\run-tc-0089.ps1'),
    @('TC-0088', 'REQ-0088', 'Microsoft compatibility',
        'Descriptor sizes and wide positions',
        'tests\mscompat\run-tc-0088.ps1'),
    @('TC-0087', 'REQ-0087', 'Microsoft compatibility',
        'Microsoft system-type spellings',
        'tests\mscompat\run-tc-0087.ps1'),
    @('TC-0086', 'REQ-0086', 'Microsoft compatibility',
        'Explicit stat32 source route', 'tests\mscompat\run-tc-0086.ps1'),
    @('TC-0081', 'REQ-0081', 'Microsoft compatibility',
        'Shared stream opening',
        'tests\mscompat\run-tc-0081.ps1')
)

$manifest = Join-Path $repoRoot 'tests\c99\manifest.md'
$duplicates = @($tests | Group-Object { $_[0] } |
    Where-Object Count -ne 1)
if ($duplicates.Count -ne 0) {
    throw ('Duplicate aggregate cases: ' + ($duplicates.Name -join ', '))
}
$msManifest = Join-Path $repoRoot 'tests\mscompat\manifest.md'
$controlledMicrosoft = @(
    Select-String -LiteralPath $msManifest -Pattern '\[TC-(\d{4})\]' `
        -AllMatches |
        ForEach-Object { $_.Matches } |
        ForEach-Object { "TC-$($_.Groups[1].Value)" } | Sort-Object -Unique
)
$aggregateMicrosoft = @(
    $tests | Where-Object {
        $_[2] -eq 'Microsoft compatibility' -or $_[0] -in $controlledMicrosoft
    } | ForEach-Object { $_[0] } | Sort-Object -Unique
)
$msDifference = @(Compare-Object $controlledMicrosoft $aggregateMicrosoft)
if ($msDifference.Count -ne 0) {
    throw ('Aggregate Microsoft inventory differs from the manifest: ' +
        (($msDifference | ForEach-Object {
            "$($_.InputObject) $($_.SideIndicator)"
        }) -join ', '))
}
$controlledC99 = @(
    Select-String -LiteralPath $manifest -Pattern '\[TC-(\d{4})\]' -AllMatches |
        ForEach-Object { $_.Matches } |
        ForEach-Object { "TC-$($_.Groups[1].Value)" } |
        Sort-Object -Unique
)
$aggregateC99 = @(
    $tests | Where-Object { $_[2] -eq 'C99' } |
        ForEach-Object { $_[0] } | Sort-Object -Unique
)
$inventoryDifference = @(Compare-Object $controlledC99 $aggregateC99)
if ($inventoryDifference.Count -ne 0) {
    $detail = $inventoryDifference | ForEach-Object {
        "$($_.InputObject) $($_.SideIndicator)"
    }
    throw "Aggregate C99 inventory differs from the controlled manifest: " +
        ($detail -join ', ')
}
$posixManifest = Join-Path $repoRoot 'tests\posix\manifest.md'
$controlledPosix = @(
    Select-String -LiteralPath $posixManifest -Pattern '\[TC-(\d{4})\]' `
        -AllMatches |
        ForEach-Object { $_.Matches } |
        ForEach-Object { "TC-$($_.Groups[1].Value)" } |
        Sort-Object -Unique
)
$aggregatePosix = @(
    $tests | Where-Object { $_[2] -eq 'POSIX compatibility' } |
        ForEach-Object { $_[0] } | Sort-Object -Unique
)
$posixDifference = @(Compare-Object $controlledPosix $aggregatePosix)
if ($posixDifference.Count -ne 0) {
    $detail = $posixDifference | ForEach-Object {
        "$($_.InputObject) $($_.SideIndicator)"
    }
    throw "Aggregate POSIX inventory differs from the controlled manifest: " +
        ($detail -join ', ')
}
$wcrtManifest = Join-Path $repoRoot 'tests\wcrt\manifest.md'
$controlledWcrt = @(
    Select-String -LiteralPath $wcrtManifest -Pattern '\[TC-(\d{4})\]' `
        -AllMatches |
        ForEach-Object { $_.Matches } |
        ForEach-Object { "TC-$($_.Groups[1].Value)" } |
        Sort-Object -Unique
)
$aggregateWcrt = @(
    $tests | Where-Object { $_[2] -eq 'WCRT extensions' } |
        ForEach-Object { $_[0] } | Sort-Object -Unique
)
$wcrtDifference = @(Compare-Object $controlledWcrt $aggregateWcrt)
if ($wcrtDifference.Count -ne 0) {
    $detail = $wcrtDifference | ForEach-Object {
        "$($_.InputObject) $($_.SideIndicator)"
    }
    throw "Aggregate WCRT inventory differs from the controlled manifest: " +
        ($detail -join ', ')
}

$results = foreach ($test in $tests) {
    if ($test.Count -gt 5 -and $test[5] -ne $Architecture) { continue }
    Write-WspInfo "Running $($test[0]) ($($test[3])) on $Architecture."
    $invocation = Invoke-WcrtTestRunnerWithDiagnostics `
        -TestCase $test[0] -Suite $test[2] -Architecture $Architecture `
        -RepositoryRoot $repoRoot -Runner (Join-Path $repoRoot $test[4]) `
        -TinyCc $diagnosticTinyCc
    if ($invocation.Succeeded) {
        try {
            $testOutput = @($invocation.RunnerOutput)
            $reported = @($testOutput | Where-Object {
                $_ -is [PSCustomObject] -and $_.PSObject.Properties['Status']
            } | Select-Object -Last 1)
            $reportedStatus = if ($reported.Count -eq 1) {
                [string]$reported[0].Status
            } else { 'Pass' }
            if ($reportedStatus -notin 'Pass', 'ExpectedFail') {
                throw "$($test[0]) runner reported $reportedStatus."
            }
            $result = [PSCustomObject]@{
                TestCase = $test[0]
                Requirement = $test[1]
                Suite = $test[2]
                Description = $test[3]
                Status = $reportedStatus
                Output = if ($reportedStatus -eq 'ExpectedFail') {
                    [string]$reported[0].Output
                } else { '' }
                Diagnostics = $null
            }
        } catch {
            $result = [PSCustomObject]@{
                TestCase = $test[0]
                Requirement = $test[1]
                Suite = $test[2]
                Description = $test[3]
                Status = 'Fail'
                Output = $_.Exception.Message
                Diagnostics = $null
            }
        }
    } else {
        $result = [PSCustomObject]@{
            TestCase = $test[0]
            Requirement = $test[1]
            Suite = $test[2]
            Description = $test[3]
            Status = 'Fail'
            Output = $invocation.FailureReport
            Diagnostics = $invocation.Diagnostics
        }
    }
    Write-WcrtTestResult -Status $result.Status `
        -Message "$($test[0]) ($($test[3])) on $Architecture."
    $result
}
New-Item -ItemType Directory -Force $outputDirectory | Out-Null
$results | ConvertTo-Json -Depth 4 |
    Set-Content (Join-Path $outputDirectory 'extension-test-results.json') `
        -Encoding utf8NoBOM
$results | Format-Table TestCase, Requirement, Suite, Description, Status
if (@($results | Where-Object Status -notin 'Pass', 'ExpectedFail').Count `
    -ne 0) {
    Write-WspError "Extension test suite failed on $Architecture."
    exit 1
}
$expectedFailures = @($results | Where-Object Status -eq 'ExpectedFail').Count
if ($expectedFailures -ne 0) {
    Write-WspWarning ("Extension test suite completed on $Architecture " +
        "with $expectedFailures expected compiler failure(s).")
} else {
    Write-WspPass "Extension test suite passed on $Architecture."
}
