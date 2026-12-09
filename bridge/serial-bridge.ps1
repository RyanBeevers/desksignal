# Windows PowerShell 5.1 or PowerShell 7; status only.
param(
    [Parameter(Mandatory=$true)][ValidatePattern('^COM[1-9][0-9]*$')][string]$Port,
    [ValidateSet('Demo','Live')][string]$Mode = 'Demo'
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'status.ps1')
$endpoint = 'http://localhost:8765/api/local-status'
$serial = $null
[uint32]$seq = 0
$demoClock = [Diagnostics.Stopwatch]::StartNew()
function Get-DemoSample {
    $index = [int]([Math]::Floor($demoClock.Elapsed.TotalSeconds / 5) % 5)
    $presence = @('Available','Busy','Busy','Away','Available')
    $meeting = @($false,$true,$true,$null,$null)
    $mute = @($null,$true,$false,$null,$null)
    return [pscustomobject]@{
        readerOk = ($index -ne 4); sampledAt = [DateTimeOffset]::UtcNow
        availability = $presence[$index]; isInMeeting = $meeting[$index]; isMuted = $mute[$index]
        availabilityConfidence = 'visible'; meetingConfidence = 'visible'; muteConfidence = 'visible'
    }
}
Write-Host "DeskSignal $Mode mode on $Port. Ctrl+C to stop."
if ($Mode -eq 'Demo') { Write-Warning 'Synthetic status only. Do not use for real calls.' }
try {
    while ($true) {
        $cycle = [Diagnostics.Stopwatch]::StartNew()
        try {
            if ($null -eq $serial -or -not $serial.IsOpen) {
                if ($null -ne $serial) { $serial.Dispose() }
                $serial = New-Object System.IO.Ports.SerialPort($Port,115200,[System.IO.Ports.Parity]::None,8,[System.IO.Ports.StopBits]::One)
                $serial.Handshake = [System.IO.Ports.Handshake]::None
                $serial.Encoding = New-Object System.Text.UTF8Encoding($false)
                $serial.NewLine = "`n"
                $serial.WriteTimeout = 500
                $serial.DtrEnable = $true
                $serial.Open()
                $seq = 0
                Write-Host "Connected to $Port"
            }
            $sample = $null
            if ($Mode -eq 'Demo') { $sample = Get-DemoSample }
            else {
                try {
                    # Disable redirects; do not forward API content outside the machine.
                    $sample = Invoke-RestMethod -Uri $endpoint -Method Get -TimeoutSec 1 -MaximumRedirection 0 -ErrorAction Stop
                } catch { $sample = $null }
            }
            $snapshot = ConvertTo-DeskSignalSnapshot -Sample $sample -Sequence $seq
            $json = ConvertTo-Json -InputObject $snapshot -Compress
            $serial.WriteLine($json)
            if ($seq -eq [uint32]::MaxValue) { $seq = 0 } else { $seq++ }
        } catch {
            if ($null -ne $serial) { try { $serial.Dispose() } catch {} }
            $serial = $null
            Write-Warning "Selected port unavailable; retrying $Port. If the COM name changed, restart with the new name."
            Start-Sleep -Seconds 2
            continue
        }
        $remaining = 1000 - [int]$cycle.ElapsedMilliseconds
        if ($remaining -gt 0) { Start-Sleep -Milliseconds $remaining }
    }
} finally {
    if ($null -ne $serial) { $serial.Dispose() }
}
