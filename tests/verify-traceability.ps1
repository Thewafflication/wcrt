[CmdletBinding()]
param(
    [string]$RepositoryRoot = (Split-Path -Parent $PSScriptRoot)
)

$ErrorActionPreference = 'Stop'
$tool = Join-Path $RepositoryRoot 'wsp/tools/Test-Traceability.ps1'

# WSP recognizes PowerShell implementations named with their test ID. WCRT
# also records the GNU runners in its C++ manifest because one runner can
# implement several test cases or use Python.
$testDirectory = Join-Path $RepositoryRoot 'tests'
$cppManifest = Join-Path $testDirectory 'cpp/manifest.md'
$implementations = @{}
Get-ChildItem -LiteralPath $testDirectory -Recurse -File -Filter '*.ps1' |
    ForEach-Object {
        if ($_.BaseName -match '^(?:run-)?tc-(\d{4})(?:-.*)?$') {
            $implementations[$Matches[1]] = $_.FullName
        }
    }
Get-Content -LiteralPath $cppManifest | ForEach-Object {
    if ($_ -match '\[TC-(\d{4})\]\(') {
        $id = $Matches[1]
        $runner = [regex]::Match($_, '\.\./\.\./tools/[^\s\x60|]+\.(?:py|ps1)')
        if (-not $runner.Success) { throw "TC-$id has no C++ test runner." }
        $path = Join-Path (Split-Path -Parent $cppManifest) $runner.Value
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
            throw "TC-$id runner does not exist at $path."
        }
        $implementations[$id] = $path
    }
}
$specifications = Get-ChildItem -LiteralPath (Join-Path $RepositoryRoot 'docs') -Recurse -File -Filter 'tc-*.tex'
$specifications | ForEach-Object {
    if ($_.BaseName -match '^tc-(\d{4})(?:-|$)' -and
        -not $implementations.ContainsKey($Matches[1])) {
        throw "TC-$($Matches[1]) has no automated implementation."
    }
}

# Run in a fresh process so successful validation cannot inherit a prior
# native command's nonzero exit status from the calling test suite.
$escapedTool = $tool.Replace("'", "''")
$escapedRoot = $RepositoryRoot.Replace("'", "''")
$validation = @"
& '$escapedTool' -RepositoryRoot '$escapedRoot' -RequirementsPath 'docs' -TestSpecificationsPath 'docs' -TestImplementationsPath 'tests' -TraceabilityPath 'tests/c89/manifest.md','tests/c99/manifest.md','tests/mscompat/manifest.md','tests/posix/manifest.md','tests/wcrt/manifest.md','tests/cpp/manifest.md' -AllowManualTests
"@
& (Get-Process -Id $PID).Path -NoProfile -Command $validation

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}
