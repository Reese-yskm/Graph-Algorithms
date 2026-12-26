param(
    [ValidateSet('Release', 'Debug')]
    [string]$Mode = 'Release',
    [string]$Compiler = 'g++',
    [string]$Test = '*',
    [switch]$SkipHeaderChecks
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$include = Join-Path $root 'include'
$testDirectory = Join-Path $root 'tests'
$tests = @(Get-ChildItem -LiteralPath $testDirectory -Filter '*_test.cpp' -File |
    Where-Object { $_.BaseName -like $Test } | Sort-Object Name)
if ($tests.Count -eq 0) { throw "No test matches '$Test'" }
Get-Command $Compiler -ErrorAction Stop | Out-Null
$output = Join-Path $root (Join-Path 'build/windows' $Mode.ToLowerInvariant())
New-Item -ItemType Directory -Path $output -Force | Out-Null
$flags = @('-std=c++17', '-Wall', '-Wextra', '-Wpedantic', '-UNDEBUG', '-I', $include)
if ($Mode -eq 'Debug') {
    $flags += @('-O0', '-g', '-D_GLIBCXX_ASSERTIONS')
} else {
    $flags += '-O2'
}

function Invoke-Compiler([string[]]$Arguments) {
    & $Compiler @Arguments
    if ($LASTEXITCODE -ne 0) { throw "Compiler failed with exit code $LASTEXITCODE" }
}

if (!$SkipHeaderChecks) {
    foreach ($header in Get-ChildItem -LiteralPath $include -Filter '*.hpp' -File | Sort-Object Name) {
        Write-Host "[header] $($header.Name)"
        Invoke-Compiler ($flags + @('-x', 'c++', '-fsyntax-only', $header.FullName))
    }
}
foreach ($source in $tests) {
    Write-Host "[test] $($source.BaseName)"
    $sources = @($source.FullName)
    $support = Join-Path $testDirectory (Join-Path 'support' ($source.BaseName + '_support.cpp'))
    if (Test-Path -LiteralPath $support) { $sources += $support }
    $executable = Join-Path $output ($source.BaseName + '.exe')
    Invoke-Compiler ($flags + $sources + @('-o', $executable))
    & $executable
    if ($LASTEXITCODE -ne 0) { throw "Test failed: $($source.BaseName) ($LASTEXITCODE)" }
}
foreach ($source in Get-ChildItem -LiteralPath (Join-Path $root 'examples') -Filter '*.cpp' -File | Sort-Object Name) {
    Write-Host "[example] $($source.BaseName)"
    $executable = Join-Path $output ($source.BaseName + '.exe')
    Invoke-Compiler ($flags + @($source.FullName, '-o', $executable))
    & $executable
    if ($LASTEXITCODE -ne 0) { throw "Example failed: $($source.BaseName) ($LASTEXITCODE)" }
}
Write-Host "Passed $($tests.Count) test programs and all examples ($Mode)."
