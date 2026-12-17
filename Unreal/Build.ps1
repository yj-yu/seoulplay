[CmdletBinding()]
param(
    [string]$EngineRoot = "$env:ProgramFiles\Epic Games\UE_5.6",
    [switch]$Package,
    [switch]$Episode,
    [switch]$Play
)
$ErrorActionPreference = "Stop"
$uproject = Join-Path $PSScriptRoot "SeoulPlay.uproject"
$engine = Join-Path $EngineRoot "Engine"
$editor = Join-Path $engine "Binaries\Win64\UnrealEditor.exe"
$cmd = Join-Path $engine "Binaries\Win64\UnrealEditor-Cmd.exe"
$make = Join-Path $engine "Build\BatchFiles\Build.bat"
$uat = Join-Path $engine "Build\BatchFiles\RunUAT.bat"
foreach ($file in @($editor, $cmd, $make, $uat, (Join-Path $PSScriptRoot "..\assets\asphalt_02_Diffuse.jpg"))) {
    if (!(Test-Path -LiteralPath $file)) { throw "Missing $file. Check the full repository path and -EngineRoot." }
}
$metro = Join-Path $PSScriptRoot "Content\Seoul\Metro"
$manifest = Get-Content -Raw -Encoding UTF8 -LiteralPath (Join-Path $metro "index.json") | ConvertFrom-Json
foreach ($pack in $manifest.packs.PSObject.Properties) {
    $path = Join-Path $metro $pack.Name
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $pack.Value) {
        throw "Invalid map pack $path. Restore it from the matching SeoulPlay revision."
    }
}
$landmarks = Get-Content -Raw -Encoding UTF8 -LiteralPath (Join-Path $metro "landmarks.json") | ConvertFrom-Json
foreach ($file in @($landmarks.file) + @("trees.grid", "roadwork.bin", "navigation.bin")) {
    if (!(Test-Path -LiteralPath (Join-Path $metro $file))) { throw "Missing Seoul data $file" }
}
foreach ($file in @("Content\Seoul\Cast\Heads.bin", "Content\Seoul\Cast\Hair.bin", "Content\Seoul\Cast\Wardrobe.bin", "Content\Seoul\Cast\Equipment.bin",
                     "Content\Seoul\Cast\Expressions.bin",
                     "Art\CoachAtlas.png", "Art\Granite.png", "Art\Shoprooms.png", "Art\QuarterSigns.png", "Art\Folios.png", "Art\Cast\Portrait.png", "Art\Cast\SkinNormal.png", "Art\Cast\Epidermis.png",
                     "Art\Cast\Cloth.png", "Art\Cast\ClothNormal.png", "Art\Cast\Transit.png")) {
    if (!(Test-Path -LiteralPath (Join-Path $PSScriptRoot $file))) { throw "Missing source art $file" }
}
& $make SeoulPlayEditor Win64 Development "-Project=$uproject" -WaitMutex
if ($LASTEXITCODE) { throw "UnrealBuildTool failed with code $LASTEXITCODE" }
$script = Join-Path $PSScriptRoot "Tools\import_city.py"
$stamp = Join-Path $PSScriptRoot "Saved\CityImported.txt"
$started = [datetime]::UtcNow
& $cmd "$uproject" "-run=pythonscript" "-script=$script" "-ExecCmds=Interchange.FeatureFlags.Import.FBX 0" -unattended -nop4 -nosplash -stdout -FullStdOutLogOutput
if ($LASTEXITCODE -or !(Test-Path $stamp) -or (Get-Item $stamp).LastWriteTimeUtc -lt $started) {
    throw "Content import failed. Check Saved\Logs\SeoulPlay.log"
}
if ($Package) {
    $dest = Join-Path $PSScriptRoot "Saved\WindowsBuild"
    & $uat BuildCookRun "-project=$uproject" -nop4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive "-archivedirectory=$dest"
    if ($LASTEXITCODE) { throw "Packaging failed with code $LASTEXITCODE" }
}
if ($Play) {
    $options = @()
    if ($Episode) { $options += "-Episode" }
    & $editor "$uproject" @options -game -windowed -ResX=1600 -ResY=900 -log
}
