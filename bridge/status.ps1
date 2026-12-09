# Pure status normalization; dot-source from bridge or tests.
function ConvertTo-DeskSignalSnapshot {
    param($Sample, [uint32]$Sequence, [DateTimeOffset]$Now = [DateTimeOffset]::UtcNow)
    $result = [ordered]@{ v = 1; seq = $Sequence; readerOk = $false; availability = $null; inMeeting = $null; muted = $null }
    if ($null -eq $Sample -or $Sample.readerOk -isnot [bool] -or -not $Sample.readerOk) { return $result }
    # Require explicit timezone or a typed UTC/offset timestamp.
    $raw = $Sample.sampledAt
    $time = [DateTimeOffset]::MinValue
    if ($raw -is [DateTimeOffset]) {
        $time = $raw
    } elseif ($raw -is [datetime] -and $raw.Kind -ne [DateTimeKind]::Unspecified) {
        $time = [DateTimeOffset]$raw
    } elseif ($raw -is [string] -and $raw -match '(Z|[+-]\d{2}:\d{2})$') {
        if (-not [DateTimeOffset]::TryParse($raw, [Globalization.CultureInfo]::InvariantCulture, [Globalization.DateTimeStyles]::None, [ref]$time)) { return $result }
    } else { return $result }
    $age = ($Now - $time).TotalSeconds
    if ($age -gt 10 -or $age -lt -2) { return $result }
    $result.readerOk = $true
    $allowed = @('Available','Busy','Away','DoNotDisturb','InACall','InAMeeting','Presenting','BeRightBack','Offline')
    if ($Sample.availabilityConfidence -ceq 'visible' -and $Sample.availability -is [string] -and $allowed -ccontains $Sample.availability) {
        $result.availability = $Sample.availability
    }
    if ($Sample.meetingConfidence -ceq 'visible' -and $Sample.isInMeeting -is [bool]) { $result.inMeeting = $Sample.isInMeeting }
    if ($Sample.muteConfidence -ceq 'visible' -and $Sample.isMuted -is [bool]) { $result.muted = $Sample.isMuted }
    return $result
}
