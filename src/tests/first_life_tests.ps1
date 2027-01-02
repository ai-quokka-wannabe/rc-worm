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

# No live world or windows. The launcher gets three stand-ins, but Clu runs a small command
# file so that the exit code really does cross the native command boundary.
$ErrorActionPreference = 'Stop'
$launcher = Join-Path $PSScriptRoot '..\..\tools\first_life.ps1'
$root = Join-Path ([System.IO.Path]::GetTempPath()) ("rc worm " + [guid]::NewGuid().ToString('N'))
$grid = Join-Path $root 'TronGridLite.exe'
$world = Join-Path $root 'master-control.cmd'
$programs = Join-Path $root 'programs'
$platforms = Join-Path $programs 'platforms'
$worm = Join-Path $programs 'rc_worm.dll'
$plugin = Join-Path $platforms 'qwindows.dll'

function Test-FirstLife {
    param([int] $WorldStatus, [int] $ReplayStatus, [string] $HostStop = 'unneeded', [string] $WindowStop = 'normal',
        [switch] $Diagnostic, [switch] $MissingReplay)

    $trace = [pscustomobject]@{ Started = @(); Waited = @(); Stopped = @() }
    function Start-Process {
        param($FilePath, $ArgumentList, [switch] $PassThru)
        if ($FilePath -eq $world) {
            $name = 'world'
            $status = $WorldStatus
        } elseif ($ArgumentList -contains '--window') {
            $name = 'window'
            $status = 3
        } elseif ($ArgumentList -contains '--program') {
            $name = 'host'
            $status = 0
        } else {
            throw "Unexpected launch of $FilePath $ArgumentList"
        }
        $process = [pscustomobject]@{ Name = $name; HasExited = $false; ExitCode = $status; Id = $trace.Started.Count + 1 }
        $trace.Started += $process
        $process | Add-Member -MemberType ScriptMethod -Name WaitForExit -Value {
            $trace.Waited += $this.Name
            if ($MissingReplay -and ($this.Name -eq 'world')) { [System.IO.File]::Delete($world) }
            $this.HasExited = ($this.Name -eq 'world') -or ($HostStop -eq 'unneeded')
        }
        return $process
    }
    function Start-Sleep { param($Seconds) }
    function Stop-Process {
        param($Id, $InputObject, [switch] $Force)
        $client = if ($InputObject) { $InputObject } else { $trace.Started[$Id - 1] }
        $trace.Stopped += $client.Name
        $stop = if ($client.Name -eq 'host') { $HostStop } else { $WindowStop }
        if ($stop -eq 'failed') { throw "Cannot stop $($client.Name)." }
        $client.HasExited = $true
        if ($stop -eq 'gone') { throw "The $($client.Name) has already left." }
    }

    $name = [guid]::NewGuid().ToString('N') + '.txt'
    $calls = Join-Path $root $name
    $fixture = @('@>>"%~dp0' + $name + '" echo %*')
    if ($Diagnostic) { $fixture += '@echo Replay diagnostic 1>&2' }
    $fixture += "@exit /b $ReplayStatus"
    [System.IO.File]::WriteAllLines($world, [string[]] $fixture)
    $messages = [System.Collections.Generic.List[string]]::new()
    $failure = ''
    try {
        & $launcher -Grid $grid -MasterControl $world -Out $root 6>&1 2>&1 | ForEach-Object { $messages.Add([string] $_) }
    } catch {
        $failure = $_.Exception.Message
    } finally {
        $replayed = [System.IO.File]::Exists($calls)
        if ($replayed) {
            try {
                $arguments = [System.IO.File]::ReadAllLines($calls)
            } finally {
                [System.IO.File]::Delete($calls)
            }
            if (($arguments.Count -ne 1) -or ($arguments[0] -cne "clu `"$root\life.log`" `"$root\life.disk`"")) {
                throw "Expected one replay with the log then the Disk. Got $arguments."
            }
        }
    }
    $expectedStops = if ($HostStop -eq 'unneeded') { 'window' } else { 'host,window' }
    if ((($trace.Started.Name -join ',') -ne 'world,window,host') -or (($trace.Waited -join ',') -ne 'world,host') -or
        (($trace.Stopped -join ',') -ne $expectedStops)) {
        throw "Started $($trace.Started.Name), waited for $($trace.Waited), stopped $($trace.Stopped). $failure"
    }
    $finished = $messages -contains "The life is in $root."
    if (($HostStop -eq 'failed') -and !$failure.Contains('Cannot stop host.')) { throw "Lost host failure. $failure" }
    if (($WindowStop -eq 'failed') -and !$failure.Contains('Cannot stop window.')) { throw "Lost window failure. $failure" }
    if ($failure.Contains('already left')) { throw "A departed client was reported as a failure. $failure" }
    if ($WorldStatus -ne 0) {
        if ($replayed -or $finished -or ($messages -like 'Master Control stopped on request*') -or
            ($failure -notlike "*Master Control*exit $WorldStatus*") -or !$failure.Contains($root)) {
            throw "A failed world was not reported correctly. $failure $messages"
        }
    } elseif (($HostStop -eq 'failed') -or ($WindowStop -eq 'failed')) {
        if ($replayed -or $finished -or !$failure.Contains($root)) { throw "A client failed to close. $failure $messages" }
    } elseif ($MissingReplay) {
        if ($replayed -or $finished -or !$failure.Contains('Could not start Clu') -or !$failure.Contains($root)) {
            throw "A missing replay command was not reported correctly. $failure $messages"
        }
    } elseif ($ReplayStatus -ne 0) {
        if (!$replayed -or $finished -or ($failure -notlike "*Clu*exit $ReplayStatus*") -or !$failure.Contains($root)) {
            throw "A failed replay was not reported correctly. $failure $messages"
        }
    } elseif (!$replayed -or !$finished -or $failure) {
        throw "A successful life was not reported correctly. $failure $messages"
    }
    if ($Diagnostic -and !($messages -match 'Replay diagnostic')) { throw 'Clu lost its diagnostic.' }
    Write-Output "Passed with world exit $WorldStatus, replay exit $ReplayStatus, host '$HostStop' and window '$WindowStop'."
}

try {
    [System.IO.Directory]::CreateDirectory($platforms) | Out-Null
    foreach ($file in @($grid, $worm, $plugin)) { [System.IO.File]::WriteAllText($file, '') }
    $failures = @()
    $cases = @(
        @{ WorldStatus = 0; ReplayStatus = 0 }
        @{ WorldStatus = 7; ReplayStatus = 0 }
        @{ WorldStatus = 0; ReplayStatus = 9 }
        @{ WorldStatus = 7; ReplayStatus = 0; HostStop = 'gone' }
        @{ WorldStatus = 7; ReplayStatus = 0; WindowStop = 'gone' }
        @{ WorldStatus = 0; ReplayStatus = 0; HostStop = 'gone'; WindowStop = 'gone' }
        @{ WorldStatus = 7; ReplayStatus = 0; HostStop = 'failed'; WindowStop = 'failed' }
        @{ WorldStatus = 0; ReplayStatus = 0; HostStop = 'failed' }
        @{ WorldStatus = 0; ReplayStatus = 0; Diagnostic = $true }
        @{ WorldStatus = 0; ReplayStatus = 9; Diagnostic = $true }
        @{ WorldStatus = 0; ReplayStatus = 0; MissingReplay = $true }
    )
    foreach ($case in $cases) {
        try {
            Test-FirstLife @case
        } catch {
            $failures += $_.Exception.Message
        }
    }
    if ($failures.Count) { throw ($failures -join [Environment]::NewLine) }
} finally {
    foreach ($file in @($world, $grid, $worm, $plugin)) { [System.IO.File]::Delete($file) }
    foreach ($directory in @($platforms, $programs, $root)) { [System.IO.Directory]::Delete($directory) }
}
