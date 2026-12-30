# Starts several copies of the game on this computer and joins them together, over a deliberately bad line.
#   Scripts\play.ps1 2             two players, 100 ms round trip, 2% loss
#   Scripts\play.ps1 6 150 3       six players, 150 ms, 3%
#   Scripts\play.ps1 3 -Late 60    the last player joins a minute after the others
# Logs: Saved\Logs\bc_player_<n>.log. Close the first window to stop all of them.
param([ValidateRange(1, 6)][int]$Players = 2, [int]$RoundTrip = 100, [int]$Loss = 2, [int]$Late = 0)
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$Root = (Get-Location).Path
$Project = Join-Path $Root 'BonnieClyde.uproject'
# The real map once it has been built, else the test map.
$Map = if (Test-Path 'Content\Generated\World\BC_World.umap') { '/Game/Generated/World/BC_World' } else { '/Game/Generated/Sandbox/L_Sandbox' }
# The test map names the stand-in's game mode, so ours is asked for.
$Rules = if ($Map -like '*L_Sandbox*') { '?game=/Script/BCOnline.BCOnlineGameMode' } else { '' }
$Port = 7777
$places = @($env:UE_ROOT)
$key = 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.8'
if (Test-Path $key) { $places += (Get-ItemProperty $key).InstalledDirectory }
$places += 'C:\Program Files\Epic Games\UE_5.8', 'D:\Epic Games\UE_5.8', 'D:\UE_5.8'
$Editor = $places | Where-Object { $_ } | ForEach-Object { Join-Path $_ 'Engine\Binaries\Win64\UnrealEditor.exe' } | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $Editor) { throw 'Unreal Engine 5.8 was not found. Set UE_ROOT to its folder.' }
New-Item -ItemType Directory -Force (Join-Path $Root 'Saved\Logs') | Out-Null
$Cast = 'clyde', 'bonnie', 'buck', 'blanche', 'dillinger', 'floyd'
$Processes = @()

function Start-Player([int]$Number, [string]$Address) {
	$x = (($Number - 1) % 3) * 810 + 10
	$y = [math]::Floor(($Number - 1) / 3) * 500 + 40
	$log = Join-Path $Root "Saved\Logs\bc_player_$Number.log"
	# Every machine delays what it sends by half the round trip. Smaller windows and low quality, so that several fit on one graphics card.
	$list = @("`"$Project`"", $Address, '-game', '-windowed', '-ResX=800', '-ResY=450', "-WinX=$x", "-WinY=$y", "-PktLag=$([int]($RoundTrip / 2))", "-PktLoss=$Loss", "-port=$Port", '-nosplash', '-bcplay', "-abslog=`"$log`"", '-ExecCmds="BC.Graphics 0,r.SetRes 800x450w,stat net"')
	Write-Host "player ${Number}: $($Cast[$Number - 1])"
	Start-Process $Editor -ArgumentList $list -PassThru
}
$HostLog = Join-Path $Root 'Saved\Logs\bc_player_1.log'
if (Test-Path $HostLog) { Remove-Item $HostLog }
try {
	$HostProcess = Start-Player 1 "$Map`?listen$Rules`?Cast=$($Cast[0])"
	$Processes += $HostProcess
	if ($Players -gt 1) {
		Write-Host 'Waiting for the host to open the map'
		for ($i = 0; $i -lt 600; $i++) {
			if ($HostProcess.HasExited) { throw 'The host stopped. See Saved\Logs\bc_player_1.log' }
			if ((Test-Path $HostLog) -and (Select-String -Path $HostLog -Pattern 'listening on port' -Quiet)) { break }
			Start-Sleep 1
		}
		for ($n = 2; $n -le $Players; $n++) {
			if ($n -eq $Players -and $Late -gt 0) { Write-Host "The last player joins in $Late seconds"; Start-Sleep $Late }
			$Processes += Start-Player $n "127.0.0.1:$Port`?Cast=$($Cast[$n - 1])"
			Start-Sleep 4
		}
	}
	$HostProcess.WaitForExit()
} finally {
	foreach ($p in $Processes) { if ($p -and -not $p.HasExited) { Stop-Process -Id $p.Id -ErrorAction SilentlyContinue } }
}
