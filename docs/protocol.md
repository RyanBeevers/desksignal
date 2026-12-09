# Status protocol v1

Native USB CDC; 115200 8N1, no flow control. UTF-8 JSON object per newline, maximum 512 bytes excluding newline. Six required fields:

    {"v":1,"seq":42,"readerOk":true,"availability":"Busy","inMeeting":true,"muted":false}

All three status fields are nullable. Sequence is informational, starts at zero on reconnect, and is not authentication. Firmware accepts full snapshots, including sequence restart. Source timestamps are verified on the PC, not the ESP32.

The Windows bridge explicitly selects a COM port and polls only localhost:8765/api/local-status approximately once per second, sending a full snapshot every poll. A successful scan does not guarantee known individual states. Source sample age must be <=10 seconds and no more than 2 seconds in the future. Each field requires exact visible confidence. Unrecognized presence strings and wrong field types become null. Failed/stale reads emit readerOk:false and three nulls. No evidence, notes, window handles, account identifiers, credentials or chat data are forwarded. API errors do not log raw responses.

Firmware rejects malformed, oversized and incomplete lines, unsupported versions, missing/extra fields, invalid types and contradictory failed-reader packets. A partial line idle for one second is discarded through its terminating newline. Boot is unknown; six seconds without a valid full snapshot triggers disconnected indicators even if USB remains open. The bridge has no receiving command handler.

| Signal | Indication |
| --- | --- |
| Available | Green availability |
| Busy, DND, in call/meeting, presenting | Red availability |
| Away, BRB | Amber availability |
| Offline | Off availability |
| Meeting true | Red meeting |
| Meeting false | Off meeting |
| Muted true | Red microphone |
| Muted false | Green microphone |
| Unknown | Dim white |
| Disconnected | Synchronized dim white blink |

Meeting detection is not proof of an established call. Teams UI mute state is not proof of the headset's physical mute state. Demo mode intentionally simulates values: do not use it in live meetings.

## Acceptance checklist

- Build firmware and run bridge normalization tests.
- Compare actual Teams mute/unmute and presence with display during a test meeting.
- Minimize meeting window, lock PC, open multiple meetings: background or ambiguous values must remain unknown.
- Stop reader/server, stop bridge, disconnect USB, and reset device separately.
- Test malformed, truncated, overlength, and unsupported JSON frames and check expiry.
- Verify reconnect using explicitly selected COM port; restart if it changes.
- Repeat after Teams updates. UI Automation is not a supported Teams status API.

Future controls: separate opt-in protocol, desired state rather than blind toggle, one outstanding command, revalidate target, acknowledgement, no automatic retry. Leave requires explicit arming. Standard volume HID can be added separately after permission and testing. No controls implemented in v1.
