param(
    [string]$QtRoot = 'C:\Qt\6.11.2\mingw_64',
    [string]$MingwBin = 'C:\Qt\Tools\mingw1310_64\bin',
    [switch]$Package
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$env:PATH = "$MingwBin;$QtRoot\bin;$env:PATH"
Push-Location -LiteralPath $projectRoot
try {
    & cmake -S . -B build -G Ninja "-DCMAKE_PREFIX_PATH=$QtRoot" "-DCMAKE_CXX_COMPILER=$MingwBin/g++.exe" -DCMAKE_BUILD_TYPE=Release
    if ($LASTEXITCODE -ne 0) { throw 'Configuration CMake en échec.' }
    & cmake --build build --parallel 6
    if ($LASTEXITCODE -ne 0) { throw 'Compilation en échec.' }
    $env:QT_QUICK_BACKEND = 'software'
    & ctest --test-dir build --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw 'Tests en échec.' }
    if ($Package) {
        & "$PSScriptRoot\package-windows.ps1" -QtRoot $QtRoot -MingwBin $MingwBin
    }
} finally { Pop-Location }
