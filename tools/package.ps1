param(
    [string]$QtRoot = "$PSScriptRoot\..\output\eclipse\sdk\6.8.3\msvc2022_64",
    [string]$BuildDir = "$PSScriptRoot\..\build-rift",
    [string]$Destination = "$PSScriptRoot\..\dist\MapWar-Rift-win64"
)
$ErrorActionPreference = 'Stop'
$QtRoot = (Resolve-Path $QtRoot).Path
$app = (Resolve-Path (Join-Path $BuildDir 'MapWar.exe')).Path
$deploy = Join-Path $QtRoot 'bin\windeployqt.exe'
$pkg = (New-Item -ItemType Directory -Force -Path $Destination).FullName
$src = (Resolve-Path "$PSScriptRoot\..\src\view").Path
Copy-Item -LiteralPath $app -Destination $pkg -Force
& $deploy --release --no-translations --qmldir $src --dir $pkg $app
if ($LASTEXITCODE) { throw "Qt deployment failed ($LASTEXITCODE)" }
if ($env:VCToolsRedistDir) {
    $crt = Join-Path $env:VCToolsRedistDir 'x64\Microsoft.VC143.CRT'
    if (Test-Path $crt) { Get-ChildItem -LiteralPath $crt -Filter '*.dll' | Copy-Item -Destination $pkg -Force }
}
Copy-Item -LiteralPath "$PSScriptRoot\..\docs\play.txt" -Destination $pkg -Force
Compress-Archive -Path $pkg -DestinationPath ($pkg + '.zip') -Force
