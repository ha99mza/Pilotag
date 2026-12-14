param(
    [string]$QtRoot = 'C:\Qt\6.11.2\mingw_64',
    [string]$MingwBin = 'C:\Qt\Tools\mingw1310_64\bin'
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$outputDir = Join-Path $projectRoot 'dist\PilotageGPT'
$env:PATH = "$MingwBin;$QtRoot\bin;$env:PATH"
New-Item -ItemType Directory -Path $outputDir -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $projectRoot 'build\pilotage.exe') -Destination $outputDir
& "$QtRoot\bin\windeployqt.exe" --release --verbose 0 --qmldir "$projectRoot\qml" --translations fr "$outputDir\pilotage.exe"
if ($LASTEXITCODE -ne 0) { throw 'Déploiement Qt en échec.' }
Copy-Item -LiteralPath (Join-Path $projectRoot 'README.md') -Destination $outputDir
Copy-Item -LiteralPath (Join-Path $projectRoot 'docs') -Destination $outputDir -Recurse -Force
New-Item -ItemType Directory -Path "$outputDir\licenses" -Force | Out-Null
$qtLicenses = Join-Path $QtRoot '..\..\Licenses'
if (Test-Path -LiteralPath $qtLicenses) { Copy-Item -Path "$qtLicenses\*" -Destination "$outputDir\licenses" -Recurse -Force }
Write-Output "Application prête : $outputDir\pilotage.exe"
