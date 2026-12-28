# Packs a release zip: dist\LarrysModLoader-v<version>.zip. Run build.ps1 first.
# Shipped documents are plain .txt; packing fails if a development note slips in.
param([string]$Version = '1.0.0')
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $dll = 'build\Release\winmm.dll'
    if (-not (Test-Path $dll)) { throw 'Build first: .\build.ps1' }
    $stage = "dist\LarrysModLoader-v$Version"
    Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $stage | Out-Null
    Copy-Item $dll, install\install.bat, install\install.ps1, install\uninstall.bat, install\uninstall.ps1, LICENSE, NOTICE $stage
    $readme = [IO.File]::ReadAllText((Resolve-Path README.md))
    $readme = [regex]::Replace($readme, '(?ms)^## Building\r?\n.*?(?=^## )', '')
    [IO.File]::WriteAllText((Join-Path (Resolve-Path $stage) 'README.txt'), $readme)
    Rename-Item (Join-Path $stage 'LICENSE') 'LICENSE.txt'
    Rename-Item (Join-Path $stage 'NOTICE') 'NOTICE.txt'
    $forbidden = 'claude|anthropic|\bAI\b|odd/|engram|D:\\Mods'
    $hits = @(Get-ChildItem $stage -File -Include *.txt, *.ps1, *.bat | Select-String -Pattern $forbidden)
    if ($hits) { $hits | % { Write-Host "$($_.Filename):$($_.LineNumber): $($_.Line)" }; throw 'Development notes found in the package' }
    $zip = "dist\LarrysModLoader-v$Version.zip"
    Remove-Item $zip -ErrorAction SilentlyContinue
    # One top folder, so extracting next to other mods' zips never mixes their files.
    Compress-Archive -Path $stage -DestinationPath $zip
    Write-Host "Packed $zip"
} finally { Pop-Location }
