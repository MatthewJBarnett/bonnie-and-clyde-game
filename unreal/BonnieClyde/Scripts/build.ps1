# Builds the game on Windows. In PowerShell:
#   Scripts\build.ps1              build the editor and make every generated asset
#   Scripts\build.ps1 code         only compile
#   Scripts\build.ps1 assets       only run Content\Python\build_all.py
#   Scripts\build.ps1 editor       compile, then open the editor
#   Scripts\build.ps1 package      make the finished game in Saved\Package
# Set $env:UE_ROOT if Unreal is not in the usual place. If scripts are blocked: powershell -ExecutionPolicy Bypass -File Scripts\build.ps1
param([ValidateSet('all', 'code', 'assets', 'editor', 'package')][string]$Step = 'all')
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$Root = (Get-Location).Path
$Project = Join-Path $Root 'BonnieClyde.uproject'

function Find-Unreal {
	$places = @($env:UE_ROOT)
	$key = 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.8'
	if (Test-Path $key) { $places += (Get-ItemProperty $key).InstalledDirectory }
	$places += 'C:\Program Files\Epic Games\UE_5.8', 'D:\Epic Games\UE_5.8', 'D:\UE_5.8'
	foreach ($place in $places) { if ($place -and (Test-Path (Join-Path $place 'Engine\Build\BatchFiles\Build.bat'))) { return $place } }
	throw 'Unreal Engine 5.8 was not found. Install it in the Epic Games Launcher, or set UE_ROOT to its folder.'
}
$UE = Find-Unreal
$EditorCmd = Join-Path $UE 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$Editor = Join-Path $UE 'Engine\Binaries\Win64\UnrealEditor.exe'
New-Item -ItemType Directory -Force (Join-Path $Root 'Saved\Logs') | Out-Null

$model = Get-ChildItem SourceArt -Recurse -Filter *.glb -ErrorAction SilentlyContinue | Where-Object { $_.Length -lt 200 } | Select-Object -First 1
if ($model) { throw 'The models have not been downloaded. Run: git lfs install; git lfs pull' }
if (-not (Select-String -Path $Project -Pattern '"Name": "Iris"' -Quiet)) { Write-Warning 'BonnieClyde.uproject does not enable the Iris plugin, but Config\DefaultEngine.ini turns Iris on. See docs/unreal/core.md.' }

function Invoke-Compile {
	Write-Host "`n== Compiling the editor. The first time takes 10 to 40 minutes"
	& (Join-Path $UE 'Engine\Build\BatchFiles\Build.bat') BonnieClydeEditor Win64 Development "-Project=$Project" -WaitMutex | Tee-Object (Join-Path $Root 'Saved\Logs\bc_build.log')
	if ($LASTEXITCODE -ne 0) { throw 'Compiling failed. The whole text is in Saved\Logs\bc_build.log' }
}
function Invoke-Assets {
	Write-Host "`n== Making the generated assets. The first time takes hours; later only what changed is made again"
	$result = Join-Path $Root 'Saved\BCImport\result.txt'
	if (Test-Path $result) { Remove-Item $result }
	& $EditorCmd $Project -run=pythonscript "-script=$Root\Content\Python\build_all.py" -unattended -nosplash -stdout -AllowCommandletRendering "-abslog=$Root\Saved\Logs\bc_assets.log"
	if (-not (Test-Path $result)) { throw 'The asset build stopped early. See Saved\Logs\bc_assets.log' }
	Get-Content $result
	if (-not (Select-String -Path $result -Pattern '^failed: none' -Quiet)) { throw 'Some steps failed. See Saved\Logs\bc_assets.log' }
}
function Invoke-Package {
	Write-Host "`n== Packaging. This takes a while"
	& (Join-Path $UE 'Engine\Build\BatchFiles\RunUAT.bat') BuildCookRun "-project=$Project" -platform=Win64 -clientconfig=Development -build -cook -stage -pak -iostore -compressed -archive "-archivedirectory=$Root\Saved\Package" -unattended -nop4 -utf8output
	if ($LASTEXITCODE -ne 0) { throw 'Packaging failed.' }
	Write-Host "The game is in $Root\Saved\Package"
}
switch ($Step) {
	'all' { Invoke-Compile; Invoke-Assets }
	'code' { Invoke-Compile }
	'assets' { Invoke-Assets }
	'editor' { Invoke-Compile; Start-Process $Editor "`"$Project`"" }
	'package' { Invoke-Compile; Invoke-Package }
}
