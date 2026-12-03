[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('x86', 'x64', 'arm64')]
    [string]$Architecture,

    [Parameter(Mandatory = $true)]
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration,

    [Parameter(Mandatory = $true)]
    [string]$TinyCc,

    [string]$Version,

    [string]$ResourceCompiler,

    [string]$OutputRoot = 'output/build'
)

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$tinyCcPath = (Resolve-Path -LiteralPath $TinyCc).Path
$outputDirectory = Join-Path $repoRoot "$OutputRoot/$Architecture/$Configuration"
New-Item -ItemType Directory -Force -Path $outputDirectory | Out-Null
. (Join-Path $PSScriptRoot 'wcrt-version.ps1')
$versionInfo = Get-WcrtVersion -RepositoryRoot $repoRoot -SourceVersion $Version

$resourceTemplate = Get-Content -LiteralPath (Join-Path $repoRoot `
    'src/platform/windows/wcrt.rc.in') -Raw
$fileFlags = if ($Configuration -eq 'Debug') { 'VS_FF_DEBUG' } else { '0x0L' }
$resource = $resourceTemplate.
    Replace('@FILE_VERSION@', "$($versionInfo.Major),$($versionInfo.Minor),$($versionInfo.Patch),$($versionInfo.Build)").
    Replace('@FILE_FLAGS@', $fileFlags).
    Replace('@PACKAGE_VERSION@', $versionInfo.PackageVersion).
    Replace('@ARCHITECTURE@', $Architecture).
    Replace('@CONFIGURATION@', $Configuration).
    Replace('@GIT_HASH@', $versionInfo.GitHash)
$resourcePath = Join-Path $outputDirectory 'wcrt.rc'
Set-Content -LiteralPath $resourcePath -Value $resource -Encoding ascii
$compiledResource = Join-Path $outputDirectory 'wcrt.res'

if ([string]::IsNullOrWhiteSpace($ResourceCompiler)) {
    $resourceCommand = Get-Command rc.exe -ErrorAction SilentlyContinue |
        Select-Object -First 1 -ExpandProperty Source
    if ($resourceCommand) {
        $ResourceCompiler = $resourceCommand
    } else {
        $kitRoot = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits/10/bin'
        $hostArchitecture = if ($env:PROCESSOR_ARCHITECTURE -eq 'ARM64') {
            'arm64'
        } else {
            'x64'
        }
        $ResourceCompiler = Get-ChildItem -LiteralPath $kitRoot -Filter rc.exe `
            -Recurse -ErrorAction SilentlyContinue |
            Where-Object { $_.Directory.Name -eq $hostArchitecture } |
            Sort-Object { [version]$_.Directory.Parent.Name } -Descending |
            Select-Object -First 1 -ExpandProperty FullName
    }
}
if (-not $ResourceCompiler -or
    -not (Test-Path -LiteralPath $ResourceCompiler -PathType Leaf)) {
    throw 'The Windows SDK resource compiler (rc.exe) was not found.'
}
& $ResourceCompiler /nologo "/fo$compiledResource" $resourcePath
if ($LASTEXITCODE -ne 0 -or
    -not (Test-Path -LiteralPath $compiledResource -PathType Leaf)) {
    throw 'The Windows VERSIONINFO resource could not be compiled.'
}

$compilerDescription = (& $tinyCcPath -v 2>&1 | Select-Object -First 1).ToString()
$expectedTarget = @{
    x86 = 'i386 Windows'
    x64 = 'x86_64 Windows'
    arm64 = 'AArch64 Windows'
}[$Architecture]
if ($compilerDescription -notmatch [regex]::Escape($expectedTarget)) {
    throw "TinyCC target mismatch. Expected '$expectedTarget', got '$compilerDescription'."
}

$complexProbe = & (Join-Path $repoRoot `
    'tests/c99/Test-TinyCcComplexCapability.ps1') -TinyCc $tinyCcPath `
    -BuildDirectory (Join-Path $outputDirectory 'complex-capability')
$complexSupported = [bool]$complexProbe.Supported
$complexExpectedFailure = [bool]$complexProbe.ExpectedFailure
if (-not $complexSupported -and -not $complexExpectedFailure) {
    throw "Unexpected TinyCC complex capability failure:`n" +
        $complexProbe.Diagnostic
}
$compilerPackage = if ($tinyCcPath -match
    '[\\/]TinyCC[\\/]([^\\/]+)[\\/](?:i386-win32-|x86_64-win32-|' +
    'arm64-win32-)?tcc\.exe$') {
    $Matches[1]
} else {
    'local-package'
}
$complexCapability = [PSCustomObject]@{
    Architecture = $Architecture
    Compiler = $compilerDescription
    CompilerPackage = $compilerPackage
    Status = if ($complexSupported) { 'Supported' } else { 'ExpectedFail' }
    RuntimeIncluded = $complexSupported
    Diagnostic = $complexProbe.Diagnostic
    Probes = @($complexProbe.Probes)
}
$complexCapability | ConvertTo-Json -Depth 4 |
    Set-Content -LiteralPath (Join-Path $outputDirectory `
        'c99-complex-capability.json') -Encoding utf8NoBOM

$sources = @(
    'src/assert.c', 'src/ctype.c', 'src/errno.c', 'src/fenv.c', 'src/locale.c',
    'src/math.c', 'src/ms_creat.c', 'src/ms_eof.c', 'src/ms_find32.c',
    'src/ms_handle.c', 'src/ms_fmode.c',
    'src/ms_locking.c', 'src/ms_path.c', 'src/ms_umask.c',
    'src/ms_stat32.c', 'src/ms_startup.c', 'src/ms_stdio.c', 'src/ms_termination.c',
    'src/popen.c',
    'src/setjmp.c',
    'src/signal.c', 'src/stdio.c',
    'src/stdio_format.c', 'src/stdio_scan.c', 'src/stdlib.c',
    'src/thread_pool.c',
    'src/string.c', 'src/time.c', 'src/wchar_convert.c',
    'src/wchar_format.c', 'src/wchar_io.c', 'src/wchar_scan.c',
    'src/wchar_string.c', 'src/wchar_time.c', 'src/wctype.c',
    'src/platform/windows/argv.c', 'src/platform/windows/beginthreadex.c',
    'src/platform/windows/clock.c',
    'src/platform/windows/cpu.c',
    'src/platform/windows/debug_heap.c',
    'src/platform/windows/debug_report.c',
    'src/platform/windows/directory.c',
    'src/platform/windows/dirent.c',
    'src/platform/windows/environment.c',
    'src/platform/windows/file.c', 'src/platform/windows/heap.c',
    'src/platform/windows/lock.c',
    'src/platform/windows/mman.c',
    'src/platform/windows/ms_failure.c',
    'src/platform/windows/ms_thread.c',
    'src/platform/windows/popen.c', 'src/platform/windows/posix_files.c',
    'src/platform/windows/process.c', 'src/platform/windows/pthread.c',
    'src/platform/windows/rand_s.c',
    'src/platform/windows/setjmp.S',
    'src/platform/windows/signal.c', 'src/platform/windows/stat.c',
    'src/platform/windows/utime.c', 'src/platform/windows/wdirent.c'
) | ForEach-Object { Join-Path $repoRoot $_ }
if ($Architecture -eq 'x86') {
    $sources += @('src/platform/windows/ms_controlfp_x86.c', 'src/platform/windows/ms_except_x86.c',
        'src/platform/windows/ms_libm_x86.S') | ForEach-Object { Join-Path $repoRoot $_ }
}

$dllPath = Join-Path $outputDirectory 'wcrt.dll'
$definitionPath = Join-Path $outputDirectory 'wcrt.def'
$staticLibrary = Join-Path $outputDirectory 'libwcrt.a'
$consoleStartup = Join-Path $outputDirectory 'wcrt-startup-console.o'
$guiStartup = Join-Path $outputDirectory 'wcrt-startup-gui.o'
$staticObjectDirectory = Join-Path $outputDirectory 'static-objects'
$includeOutput = Join-Path $outputDirectory 'include'
$complexInputs = @()
if ($complexSupported) {
    $complexSources = @(
        [PSCustomObject]@{
            Source = 'src/complex.c'
            Object = 'complex-runtime.o'
        }
    )
    foreach ($complexSource in $complexSources) {
        $complexObject = Join-Path $outputDirectory $complexSource.Object
        $complexArguments = @('-std=c99', '-Wall', '-Werror', '-c', '-I',
            (Join-Path $repoRoot 'include'))
        if ($Configuration -eq 'Debug') {
            $complexArguments += '-g'
        } else {
            $complexArguments += '-O2'
        }
        $complexArguments += @(
            (Join-Path $repoRoot $complexSource.Source), '-o', $complexObject)
        & $tinyCcPath @complexArguments
        if ($LASTEXITCODE -ne 0 -or
            -not (Test-Path -LiteralPath $complexObject -PathType Leaf)) {
            throw "TinyCC failed to build $($complexSource.Source)."
        }
        $complexInputs += $complexObject
    }
}
$arguments = @('-std=c89', '-Wall', '-Werror', '-shared', '-DWCRT_DLL_ENTRY=1',
    '-Wl,-export-all-symbols', '-I',
    (Join-Path $repoRoot 'include'))
if ($Configuration -eq 'Debug') {
    # TinyCC invokes cv2pdb.exe from PATH for this option.
    $arguments += '-g.pdb'
} else {
    $arguments += '-O2'
}
$arguments += $sources
$arguments += $complexInputs
$arguments += @('-o', $dllPath)

& $tinyCcPath @arguments
if ($LASTEXITCODE -ne 0) {
    throw "TinyCC failed to build the $Architecture $Configuration DLL."
}
if (-not (Test-Path -LiteralPath $dllPath -PathType Leaf)) {
    throw "TinyCC did not produce $dllPath."
}
if (-not (Test-Path -LiteralPath $definitionPath -PathType Leaf)) {
    throw "TinyCC did not produce the import definition $definitionPath."
}
$definitionText = Get-Content -LiteralPath $definitionPath -Raw
$posixExportNames = @(
    'closedir', 'opendir', 'readdir', 'rewinddir', 'stat', 'utime'
)
$missingPosixExports = @($posixExportNames | Where-Object {
    $definitionText -notmatch ('(?m)^' + [regex]::Escape($_) + '\r?$')
})
if ($missingPosixExports.Count -ne 0) {
    throw ('The DLL is missing required POSIX compatibility exports: ' +
        ($missingPosixExports -join ', '))
}
$complexBaseNames = @(
    'cacos', 'casin', 'catan', 'ccos', 'csin', 'ctan',
    'cacosh', 'casinh', 'catanh', 'ccosh', 'csinh', 'ctanh',
    'cexp', 'clog', 'cpow', 'csqrt', 'cabs', 'carg', 'cimag',
    'conj', 'cproj', 'creal'
)
$complexExportNames = @($complexBaseNames | ForEach-Object {
    $_
    "${_}f"
    "${_}l"
})
$presentComplexExports = @($complexExportNames | Where-Object {
    $definitionText -match ('(?m)^' + [regex]::Escape($_) + '\r?$')
})
if ($complexSupported -and
    $presentComplexExports.Count -ne $complexExportNames.Count) {
    $missing = @($complexExportNames | Where-Object {
        $_ -notin $presentComplexExports
    }) -join ', '
    throw "The complex-capable DLL is missing required exports: $missing"
}
if (-not $complexSupported -and $presentComplexExports.Count -ne 0) {
    throw ('The compiler-blocked DLL unexpectedly contains complex exports: ' +
        ($presentComplexExports -join ', '))
}
& (Join-Path $PSScriptRoot 'add-win32-resources.ps1') -Binary $dllPath `
    -CompiledResource $compiledResource
if ($Configuration -eq 'Debug') {
    $pdbPath = [IO.Path]::ChangeExtension($dllPath, '.pdb')
    if (-not (Test-Path -LiteralPath $pdbPath -PathType Leaf)) {
        throw "TinyCC did not produce $pdbPath. Ensure cv2pdb.exe is in PATH."
    }
}

New-Item -ItemType Directory -Force -Path $staticObjectDirectory | Out-Null
$staticObjects = foreach ($source in $sources) {
    $relativeSource = [IO.Path]::GetRelativePath($repoRoot, $source)
    $objectName = ($relativeSource -replace '[\\/.]', '_') + '.o'
    $object = Join-Path $staticObjectDirectory $objectName
    $staticArguments = @('-std=c89', '-Wall', '-Werror', '-c', '-I',
        (Join-Path $repoRoot 'include'))
    if ($Configuration -eq 'Debug') {
        $staticArguments += '-g'
    } else {
        $staticArguments += '-O2'
    }
    $staticArguments += @($source, '-o', $object)
    & $tinyCcPath @staticArguments
    if ($LASTEXITCODE -ne 0) {
        throw "TinyCC failed to compile static-library source $relativeSource."
    }
    $object
}
$staticObjects += $complexInputs
if (Test-Path -LiteralPath $staticLibrary) {
    Remove-Item -LiteralPath $staticLibrary -Force
}
& $tinyCcPath -ar rcs $staticLibrary @staticObjects
if ($LASTEXITCODE -ne 0 -or
    -not (Test-Path -LiteralPath $staticLibrary -PathType Leaf)) {
    throw "TinyCC failed to create $staticLibrary."
}

$startupSources = @{
    $consoleStartup = Join-Path $repoRoot `
        'src/platform/windows/startup_console.c'
    $guiStartup = Join-Path $repoRoot 'src/platform/windows/startup_gui.c'
}
foreach ($startup in $startupSources.GetEnumerator()) {
    $startupArguments = @('-std=c89', '-Wall', '-Werror', '-c', '-I',
        (Join-Path $repoRoot 'include'))
    if ($Configuration -eq 'Debug') {
        $startupArguments += '-g'
    } else {
        $startupArguments += '-O2'
    }
    $startupArguments += @($startup.Value, '-o', $startup.Key)
    & $tinyCcPath @startupArguments
    if ($LASTEXITCODE -ne 0 -or
        -not (Test-Path -LiteralPath $startup.Key -PathType Leaf)) {
        throw "TinyCC failed to create $($startup.Key)."
    }
}

New-Item -ItemType Directory -Force -Path $includeOutput | Out-Null
Copy-Item -Path (Join-Path $repoRoot 'include/*') -Destination $includeOutput `
    -Recurse -Force

[PSCustomObject]@{
    Architecture = $Architecture
    Configuration = $Configuration
    Compiler = $compilerDescription
    Version = $versionInfo.PackageVersion
    Dll = $dllPath
    Pdb = if ($Configuration -eq 'Debug') { $pdbPath } else { $null }
    ImportDefinition = $definitionPath
    StaticLibrary = $staticLibrary
    ConsoleStartup = $consoleStartup
    GuiStartup = $guiStartup
    IncludeDirectory = $includeOutput
    ComplexRuntime = if ($complexSupported) { 'Included' } else {
        'ExpectedFail'
    }
}
