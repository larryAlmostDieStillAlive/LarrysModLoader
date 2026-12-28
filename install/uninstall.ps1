# Removes LarrysModLoader from the game folder. The mods folder and every mod in
# it are kept; without the loader they are simply not loaded.
param([string]$GameDir)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $GameDir) {
    if (Test-Path (Join-Path $here 'HorizonForbiddenWest.exe')) { $GameDir = $here } else { $GameDir = Split-Path $here }
}
if (-not (Test-Path (Join-Path $GameDir 'HorizonForbiddenWest.exe'))) { throw "HorizonForbiddenWest.exe not found in $GameDir" }

$dll = Join-Path $GameDir 'winmm.dll'
if (Test-Path $dll) {
    $text = [System.Text.Encoding]::ASCII.GetString([System.IO.File]::ReadAllBytes($dll))
    if (-not $text.Contains('LarrysModLoaderVersion')) { throw "$dll is not LarrysModLoader; not touching it." }
    Remove-Item $dll
}
Remove-Item (Join-Path $GameDir 'winmm_orig.dll') -ErrorAction SilentlyContinue
Remove-Item (Join-Path $GameDir 'LarrysModLoader.log') -ErrorAction SilentlyContinue
Write-Host "LarrysModLoader removed from $GameDir (the mods folder was kept)"
