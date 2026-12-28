# Installs LarrysModLoader into the Horizon Forbidden West folder.
#   - copies winmm.dll (the loader) next to HorizonForbiddenWest.exe
#   - copies the real 64-bit Windows winmm.dll as winmm_orig.dll (the loader forwards to it)
#   - creates the mods folder: each mod goes in mods\<Name>\ with its <Name>.dll
param([string]$GameDir)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path

if (-not $GameDir) {
    if (Test-Path (Join-Path $here 'HorizonForbiddenWest.exe')) { $GameDir = $here }
    elseif (Test-Path (Join-Path (Split-Path $here) 'HorizonForbiddenWest.exe')) { $GameDir = Split-Path $here }
    else { throw "Game not found. Put these files in the game folder (next to HorizonForbiddenWest.exe) or run: .\install.ps1 -GameDir 'C:\path\to\game'" }
}
if (-not (Test-Path (Join-Path $GameDir 'HorizonForbiddenWest.exe'))) { throw "HorizonForbiddenWest.exe not found in $GameDir" }

function Get-PeMachine([string]$path) {
    $fs = [System.IO.File]::OpenRead($path)
    try {
        $br = New-Object System.IO.BinaryReader($fs)
        $fs.Position = 0x3C
        $pe = $br.ReadInt32()
        $fs.Position = $pe + 4
        return $br.ReadUInt16()
    } finally { $fs.Dispose() }
}

function Get-WinmmKind([string]$path) {
    $bytes = [System.IO.File]::ReadAllBytes($path)
    if ([System.Text.Encoding]::ASCII.GetString($bytes).Contains('LarrysModLoaderVersion')) { return 'loader' }
    if ([System.Text.Encoding]::Unicode.GetString($bytes).Contains('HungerMod.ini')) { return 'oldhunger' }
    return 'other'
}

$loaderDll = Join-Path $here 'winmm.dll'
if (-not (Test-Path $loaderDll)) { throw "winmm.dll (the loader) not found next to this script" }
$targetDll = Join-Path $GameDir 'winmm.dll'
$oldHunger = $false
if (Test-Path $targetDll) {
    switch (Get-WinmmKind $targetDll) {
        'other' { throw "$targetDll already exists and is not LarrysModLoader (another mod?). Remove or rename it first." }
        'oldhunger' { $oldHunger = $true }
    }
}

# Real 64-bit system winmm.dll (Sysnative when running as a 32-bit process).
$sys = if ([Environment]::Is64BitProcess) { "$env:SystemRoot\System32\winmm.dll" } else { "$env:SystemRoot\Sysnative\winmm.dll" }
$orig = Join-Path $GameDir 'winmm_orig.dll'
Copy-Item $sys $orig -Force
if ((Get-PeMachine $orig) -ne 0x8664) { Remove-Item $orig; throw "Copied winmm.dll is not 64-bit; aborting so the game keeps working." }

if ($loaderDll -ne $targetDll) { Copy-Item $loaderDll $targetDll -Force }
New-Item -ItemType Directory -Force (Join-Path $GameDir 'mods') | Out-Null

Write-Host "LarrysModLoader installed in $GameDir"
Write-Host "  Put each mod in mods\<Name>\ (its <Name>.dll inside). LarrysModLoader.log lists what was loaded."
if ($oldHunger) {
    Write-Host "  An old Horizon Hunger (winmm.dll) was replaced. Install Horizon Hunger 2.0 or newer to keep playing with it:"
    Write-Host "  its installer moves your HungerMod.ini and saved hunger into mods\HungerMod\."
}
