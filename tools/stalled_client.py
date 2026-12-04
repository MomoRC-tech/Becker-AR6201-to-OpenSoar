#!/usr/bin/env python3
"""Stalled app for the 60 s stall rule: connects with a tiny receive window,
never reads, and sends an empty line every few seconds.

Run it on Linux (WSL on the bench PC works), next to a wired baseline run of
bridge_acceptance_test.py, started a few seconds after that test:

    python tools/bridge_acceptance_test.py 10.10.10.10 --uno-feed COM9 --input zander --flarm-feed COM4 --radio-loop --supply --baseline --seconds 120
    wsl -e python3 tools/stalled_client.py 10.10.10.10 10110 100

Expected: the bridge log shows "<port>: app ... took no data for 60 s, closed"
and the normal readers in the baseline run stay byte-exact.

Why Linux: the bridge's TCP stack (lwIP) answers after a zero-window probe
with a sequence number one byte past the client's closed window. Windows
ignores those acknowledgements, retransmits the empty lines and resets the
connection itself after about 45 s. Linux keeps retransmitting for minutes,
like an Android phone, so the bridge's own stall rule closes it. A silent
stalled reader is reset by the bridge's TCP keepalive after about 40 s.
"""

import errno
import socket
import sys
import time


def main() -> int:
    if len(sys.argv) not in (4, 5):
        print(__doc__)
        return 2
    host, port, seconds = sys.argv[1], int(sys.argv[2]), float(sys.argv[3])
    interval = float(sys.argv[4]) if len(sys.argv) == 5 else 2.0
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 1024)  # before connect
    s.connect((host, port))
    start = time.monotonic()
    print(f"connected to port {port}, receive buffer {s.getsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF)} bytes; never reads",
          flush=True)
    sends = 0
    while time.monotonic() - start < seconds:
        time.sleep(interval)
        try:
            s.send(b"\r\n")
            sends += 1
        except OSError as error:
            print(f"connection ended, seen at {time.monotonic() - start:.1f} s after {sends} sends: "
                  f"{errno.errorcode.get(error.errno, error.errno)}", flush=True)
            return 0
    print(f"still open after {seconds:.0f} s ({sends} sends)", flush=True)
    return 1


if __name__ == "__main__":
    sys.exit(main())
