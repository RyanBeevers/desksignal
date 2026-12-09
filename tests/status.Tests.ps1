$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '../bridge/status.ps1')
$now = [DateTimeOffset]::UtcNow
function Assert($condition, $message) { if (-not $condition) { throw $message } }
function Sample {
    [pscustomobject]@{ readerOk=$true; sampledAt=$now.ToString('o'); availability='Busy'; availabilityConfidence='visible'; isInMeeting=$true; meetingConfidence='visible'; isMuted=$false; muteConfidence='visible' }
}
$s = Sample
$r = ConvertTo-DeskSignalSnapshot $s 42 $now
Assert ($r.readerOk -and $r.availability -ceq 'Busy' -and $r.inMeeting -eq $true -and $r.muted -eq $false -and $r.seq -eq 42) 'Valid visible snapshot'
$s.muteConfidence = 'background'
$r = ConvertTo-DeskSignalSnapshot $s 43 $now
Assert ($null -eq $r.muted) 'Background must be unknown'
$s = Sample
$s.sampledAt = $now.AddSeconds(-11).ToString('o')
$r = ConvertTo-DeskSignalSnapshot $s 44 $now
Assert (-not $r.readerOk -and $null -eq $r.availability -and $null -eq $r.inMeeting -and $null -eq $r.muted) 'Stale must fail closed'
$s = Sample
$s.sampledAt = $now.AddSeconds(3).ToString('o')
Assert (-not (ConvertTo-DeskSignalSnapshot $s 45 $now).readerOk) 'Future timestamp rejected'
$s = Sample
$s.readerOk = 'true'
Assert (-not (ConvertTo-DeskSignalSnapshot $s 46 $now).readerOk) 'String readerOk rejected'
$s = Sample
$s.isMuted = 'false'
$s.isInMeeting = $null
$s.availability = 'anything'
$r = ConvertTo-DeskSignalSnapshot $s 47 $now
Assert ($r.readerOk -and $null -eq $r.muted -and $null -eq $r.inMeeting -and $null -eq $r.availability) 'Incorrect types and unknown presence rejected'
$r = ConvertTo-DeskSignalSnapshot $null 48 $now
Assert (-not $r.readerOk -and $null -eq $r.muted) 'Missing reader'
$s = Sample
$s.readerOk = $false
$r = ConvertTo-DeskSignalSnapshot $s 49 $now
Assert (-not $r.readerOk -and $null -eq $r.availability -and $null -eq $r.inMeeting -and $null -eq $r.muted) 'Reader failure clears all fields'
Write-Host 'Status normalization checks passed.'
