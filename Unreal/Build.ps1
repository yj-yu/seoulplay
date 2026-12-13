[CmdletBinding()]
param(
    [string]$EngineRoot = "$env:ProgramFiles\Epic Games\UE_5.6",
    [switch]$Package,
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
    & $editor "$uproject" -game -windowed -ResX=1600 -ResY=900 -log
}
