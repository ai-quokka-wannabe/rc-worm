<#
    Copyright (C) 2026 The AiQuokkaWannabe Authors https://github.com/ai-quokka-wannabe/rc-worm

    This program is free software: you can redistribute it and/or modify it under the terms of
    the GNU General Public License as published by the Free Software Foundation, either version
    3 of the License, or (at your option) any later version.

    This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
    without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
    See the GNU General Public License for more details.

    You should have received a copy of the GNU General Public License along with this program.
    If not, see https://www.gnu.org/licenses/.
#>

<#
.SYNOPSIS
    A life on the Grid: Master Control recording to a Disk and a log, the Grid's window to watch
    it in, the Grid hosting rc-worm with its panel - and you at the keys. Ctrl+C in Master
    Control's window (or closing it) stops the world on request - the log ends, the Disk
    closes - the host leaves, and Clu re-simulates the log and says whether the Disk is the
    world it describes.

.DESCRIPTION
    Three processes in three console windows, so every log is readable as it happens:
      1. master-control <port> --disk <out>/life.disk --log <out>/life.log
      2. TronGridLite 127.0.0.1:<port> --window            (WASD to fly, mouse to look, Tab to capture the cursor)
      3. TronGridLite 127.0.0.1:<port> --program rc_worm   (the panel opens from inside it; W/S A/D Space X)
    The Grid's programs/ directory must hold the deployed worm - `cmake --install <build> --prefix <where>`
    and copy <where>/programs/* there (docs/PANEL.md § Deployment). No Qt on the PATH is needed.

.PARAMETER Grid
    Path to TronGridLite.exe.
.PARAMETER MasterControl
    Path to master-control.exe.
.PARAMETER Out
    Directory for the Disk and the log (created). Default: .\life-<timestamp>.
.PARAMETER Port
    The port Master Control listens on. Default 47000.

.EXAMPLE
    .\tools\first_life.ps1 -Grid ..\tron-grid-lite\build\windows-msvc\src\Release\TronGridLite.exe -MasterControl ..\master-control\target\release\master-control.exe
#>
param(
    [Parameter(Mandatory = $true)] [string] $Grid,
    [Parameter(Mandatory = $true)] [string] $MasterControl,
    [string] $Out = "",
    [int] $Port = 47000
)

$ErrorActionPreference = 'Stop'

function Stop-GridClient {
    param($Client, [switch] $Wait)

    if ($Wait) { $Client.WaitForExit(15000) | Out-Null }
    if ($Client.HasExited) { return }
    try {
        Stop-Process -InputObject $Client -Force
    } catch {
        # A client can leave between the check and the stop. Any other failure matters.
        if (-not $Client.HasExited) { throw }
    }
}

$Grid = (Resolve-Path $Grid).Path
$MasterControl = (Resolve-Path $MasterControl).Path
if ($Out -eq "") { $Out = Join-Path (Get-Location) ("life-" + (Get-Date -Format 'yyyyMMdd-HHmmss')) }
New-Item -ItemType Directory -Force -Path $Out | Out-Null
$Out = (Resolve-Path $Out).Path
$disk = Join-Path $Out 'life.disk'
$log = Join-Path $Out 'life.log'

$programs = Join-Path (Split-Path $Grid) 'programs'
if (-not (Test-Path (Join-Path $programs 'rc_worm.dll'))) {
    throw "No rc_worm.dll in $programs - deploy the worm there first (docs/PANEL.md § Deployment)."
}
if (-not (Test-Path (Join-Path $programs 'platforms\qwindows.dll'))) {
    throw "No platforms\qwindows.dll beside the worm in $programs - the panel would refuse to start (windeployqt at install puts it there)."
}

Write-Host "Recording to $disk, logging to $log."
$mc = Start-Process -FilePath $MasterControl -ArgumentList @("$Port", '--disk', "`"$disk`"", '--log', "`"$log`"") -PassThru
Start-Sleep -Seconds 1
if ($mc.HasExited) { throw "Master Control exited at once (exit $($mc.ExitCode)) - is port $Port free?" }

$window = Start-Process -FilePath $Grid -ArgumentList @("127.0.0.1:$Port", '--window') -PassThru
Start-Sleep -Seconds 2
$host1 = Start-Process -FilePath $Grid -ArgumentList @("127.0.0.1:$Port", '--program', 'rc_worm') -PassThru

Write-Host ""
Write-Host "The Grid's window: WASD to fly, mouse to look, Tab captures the cursor."
Write-Host "The panel (from the host): W/S forward, A/D turn, Space call, X brake; sliders hold a course."
Write-Host "Ctrl+C in Master Control's window (or close it) ends the life properly: the log ends, the Disk closes."
Write-Host ""

$mc.WaitForExit()
$worldExit = $mc.ExitCode
$failures = @()
if ($worldExit -ne 0) {
    $failures += "Master Control failed (exit $worldExit). The recording may be incomplete."
}
try {
    Stop-GridClient -Client $host1 -Wait
} catch {
    $failures += "Could not close the host. $($_.Exception.Message)"
}
try {
    Stop-GridClient -Client $window
} catch {
    $failures += "Could not close the window. $($_.Exception.Message)"
}
if ($failures.Count) {
    throw "$($failures -join ' ') Clu was not run. Keep the recording in $Out."
}
Write-Host "Master Control stopped on request."
Write-Host ""
Write-Host "Clu:"
# Windows PowerShell can turn redirected standard error into an error record.
# Keep the diagnostic and judge the replay by the native command's own exit.
$preference = $ErrorActionPreference
try {
    $ErrorActionPreference = 'Continue'
    $global:LASTEXITCODE = $null
    & $MasterControl clu "$log" "$disk"
    $replayExit = $global:LASTEXITCODE
} catch {
    throw "Could not start Clu. Keep the recording in $Out. $($_.Exception.Message)"
} finally {
    $ErrorActionPreference = $preference
}
if ($null -eq $replayExit) {
    throw "Could not start Clu. Keep the recording in $Out."
}
if ($replayExit -ne 0) {
    throw "Clu failed (exit $replayExit). Check the log and Disk in $Out."
}
Write-Host ""
Write-Host "The life is in $Out."
