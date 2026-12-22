# Opens Workbench on the dev project (test world, do not publish) with the addon next to it.
# Workbench finds a dependency only in its addon folders, so the addon's folder is passed with
# -addonsDir; the Steam and workshop addon folders stay listed so vanilla and downloaded mods load.
param(
    [string]$Workbench = "E:\SteamLibrary\steamapps\common\Arma Reforger Tools\Workbench\ArmaReforgerWorkbenchSteamDiag.exe",
    [string]$GameAddons = "E:/SteamLibrary/steamapps/common/Arma Reforger/addons",
    [string]$WorkshopAddons = "$env:USERPROFILE/Documents/My Games/ArmaReforger/addons"
)

$root = (Resolve-Path "$PSScriptRoot/..").Path -replace '\\', '/'
$addonsDir = "$root/addon,$GameAddons,$($WorkshopAddons -replace '\\', '/')"
Start-Process -FilePath $Workbench -WorkingDirectory (Split-Path $Workbench) `
    -ArgumentList "-gproj `"$root/dev/dev.gproj`" -addonsDir `"$addonsDir`""
