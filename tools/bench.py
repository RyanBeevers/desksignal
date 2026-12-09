"""Synthetic DeskSignal USB status sender. Never use for live meeting status."""
import argparse
import json
import time

import serial

SCENARIOS = [
    (True, "Available", False, None),
    (True, "Busy", True, True),
    (True, "Busy", True, False),
    (True, "Away", None, None),
    (False, None, None, None),
]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="Explicit DeskSignal serial port")
    args = parser.parse_args()
    print("DEMO ONLY: synthetic statuses. Ctrl+C to stop.")
    while True:
        try:
            with serial.Serial(args.port, 115200, timeout=1, write_timeout=1) as link:
                start = time.monotonic()
                seq = 0
                previous = None
                while True:
                    scenario = SCENARIOS[int((time.monotonic() - start) // 5) % len(SCENARIOS)]
                    ok, presence, meeting, mute = scenario
                    packet = dict(v=1, seq=seq, readerOk=ok, availability=presence, inMeeting=meeting, muted=mute)
                    if scenario != previous:
                        print(packet, flush=True)
                        previous = scenario
                    link.write((json.dumps(packet, separators=(",", ":")) + "\n").encode("utf-8"))
                    seq = (seq + 1) % (2 ** 32)
                    time.sleep(1)
        except (serial.SerialException, OSError):
            print("Port unavailable; retrying explicit port. Restart if it changed.", flush=True)
            time.sleep(2)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
