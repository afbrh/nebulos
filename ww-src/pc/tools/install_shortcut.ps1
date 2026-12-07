# Copies the PC build to the game folder next to the repo (..\Jeu, so rebuilding never touches the
# copy being played) and creates the "The Wind Waker" desktop shortcut: fullscreen, disc image
# ..\Rom\*.iso (or orig\GZLP01\GZLP01.iso), Link icon
# (needs a save on the memory card; rerun after the first save otherwise).
# Usage: powershell -ExecutionPolicy Bypass -File pc\tools\install_shortcut.ps1
$ErrorActionPreference = 'Stop'
$repo = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$build = Join-Path $repo 'build\pc_ui'
$release = Join-Path (Split-Path $repo) 'Jeu'
$iso = Get-ChildItem (Join-Path (Split-Path $repo) 'Rom\*.iso') -ErrorAction SilentlyContinue | Select-Object -First 1
$iso = if ($iso) { $iso.FullName } else { Join-Path $repo 'orig\GZLP01\GZLP01.iso' }

if (Get-Process wwpc -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$release\*" }) {
    throw 'The game is running from the game folder: close it first.'
}
New-Item -ItemType Directory -Force $release | Out-Null
Copy-Item (Join-Path $build 'wwpc.exe'), (Join-Path $build 'wwpc.pdb') $release -Force
Copy-Item (Join-Path $build '*.dll') $release -Force

# Icon: Link's face, from the save icon on the memory card (generated here, never committed).
$icon = Join-Path $release 'wwpc.ico'
$gci = Get-ChildItem (Join-Path $env:APPDATA 'The Wind Waker\EUR\Card A\*gczelda.gci') -ErrorAction SilentlyContinue |
    Select-Object -First 1
if ($gci) {
    python (Join-Path $PSScriptRoot 'make_icon.py') $gci.FullName $icon
}

$desktop = [Environment]::GetFolderPath('Desktop')
$shell = New-Object -ComObject WScript.Shell
$lnk = $shell.CreateShortcut((Join-Path $desktop 'The Wind Waker.lnk'))
$lnk.TargetPath = Join-Path $release 'wwpc.exe'
$lnk.Arguments = "--fullscreen `"$iso`""
$lnk.WorkingDirectory = $release
if (Test-Path $icon) {
    $lnk.IconLocation = "$icon,0"
}
$lnk.Description = 'The Legend of Zelda: The Wind Waker (PC). Echap: quitter le plein ecran.'
$lnk.Save()
Write-Output "game folder: $release"
Write-Output "shortcut: $(Join-Path $desktop 'The Wind Waker.lnk')"
