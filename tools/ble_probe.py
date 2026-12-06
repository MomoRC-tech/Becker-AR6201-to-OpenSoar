"""PC Bluetooth client for the two-identity test image (firmware/ble_two_id_test).

Stands in for the phone so the stage S checks can be repeated without the owner.
Acceptance still runs on the phone with stock OpenSoar (docs/research/bluetooth-board.md).

Needs Python 3.12 and bleak (pip install bleak) on a PC with a Bluetooth LE adapter.

  python tools/ble_probe.py scan [--seconds 10]
      List BridgeTom-NAV and BridgeTom-RADIO with signal and address type.
  python tools/ble_probe.py stream [--seconds 60] [--order nav,radio]
      Connect both identities, count sentences per link for the given time.
  python tools/ble_probe.py rounds [--rounds 10] [--hold 15]
      Connect both, stream, disconnect; alternate the connect order every round.
      Pass: both links up within 30 s and each stream clean in every round.
  python tools/ble_probe.py drop NAV|RADIO [--pause 10] [--seconds 90]
      Stream both, send DROP to the board, reconnect the dropped identity by itself.
      Pass: the other link keeps streaming without a gap; the dropped one comes back.
  python tools/ble_probe.py cmd STATUS|LOG|CLEAR
      Send a command over the NAV link and print the replies.

A stream is clean when every sentence on a link carries that link's letter (N or R), its
checksum is right and the uptime seconds have no gap of more than 2 s. The exit code is 0
when every check of the run passed.
"""

from __future__ import annotations

import argparse
import asyncio
import sys
import time
from dataclasses import dataclass, field

from bleak import BleakClient, BleakScanner
from bleak.backends.device import BLEDevice

NAMES = {"NAV": "BridgeTom-NAV", "RADIO": "BridgeTom-RADIO"}
LETTER = {"NAV": "N", "RADIO": "R"}
NUS_RX = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
NUS_TX = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"
CONNECT_LIMIT_S = 30.0
MAX_GAP_S = 2


def stamp() -> str:
    return time.strftime("%H:%M:%S")


def say(text: str) -> None:
    print(f"{stamp()} {text}", flush=True)


def checksum_ok(line: str) -> bool:
    if not line.startswith("$") or "*" not in line:
        return False
    body, cs = line[1:].rsplit("*", 1)
    calc = 0
    for ch in body:
        calc ^= ord(ch)
    return cs.upper() == f"{calc:02X}"


@dataclass
class Link:
    tag: str
    verbose: bool = False
    client: BleakClient | None = None
    buf: str = ""
    sentences: int = 0
    wrong_letter: int = 0
    bad_checksum: int = 0
    gaps: list[int] = field(default_factory=list)
    last_s: int | None = None
    last_rx: float = 0.0
    replies: list[str] = field(default_factory=list)
    connected_at: float = 0.0
    disconnects: int = 0

    def reset_counts(self) -> None:
        self.sentences = self.wrong_letter = self.bad_checksum = 0
        self.gaps = []
        self.last_s = None

    def on_data(self, _sender, data: bytearray) -> None:
        self.buf += data.decode("ascii", errors="replace")
        while "\n" in self.buf:
            line, self.buf = self.buf.split("\n", 1)
            self.on_line(line.strip())

    def on_line(self, line: str) -> None:
        if not line:
            return
        self.last_rx = time.monotonic()
        if line.startswith("$PBLEL,") or line.startswith("$PBLES,"):
            if self.verbose:
                say(f"{self.tag:5} {line}")
            return
        if line.startswith("$PBLE") and len(line) > 6 and line[6] == ",":
            if not checksum_ok(line):
                self.bad_checksum += 1
                return
            if line[5] != LETTER[self.tag]:
                self.wrong_letter += 1
                say(f"{self.tag:5} FOREIGN sentence {line}")
                return
            self.sentences += 1
            s = int(line[7:].split("*", 1)[0])
            if self.last_s is not None and s - self.last_s > MAX_GAP_S:
                self.gaps.append(s - self.last_s)
            self.last_s = s
            return
        self.replies.append(line)
        say(f"{self.tag:5} > {line}")

    def clean(self) -> bool:
        return self.sentences > 0 and not self.wrong_letter and not self.bad_checksum and not self.gaps

    def summary(self) -> str:
        gaps = ",".join(f"{g}s" for g in self.gaps) or "none"
        return (f"{self.tag:5} sentences={self.sentences} foreign={self.wrong_letter} "
                f"bad_cs={self.bad_checksum} gaps={gaps} -> {'clean' if self.clean() else 'NOT clean'}")


async def find(tags: list[str], timeout: float) -> dict[str, tuple[BLEDevice, int]]:
    found: dict[str, tuple[BLEDevice, int]] = {}
    wanted = {NAMES[t]: t for t in tags}
    done = asyncio.Event()

    def cb(dev: BLEDevice, adv) -> None:
        name = adv.local_name or dev.name
        if name in wanted and wanted[name] not in found:
            found[wanted[name]] = (dev, adv.rssi)
            if len(found) == len(wanted):
                done.set()

    async with BleakScanner(cb):
        try:
            await asyncio.wait_for(done.wait(), timeout)
        except asyncio.TimeoutError:
            pass
    return found


async def connect(link: Link, timeout: float = CONNECT_LIMIT_S) -> float | None:
    """Scan for and connect one identity, subscribe. Returns seconds taken or None."""
    t0 = time.monotonic()
    deadline = t0 + timeout
    while time.monotonic() < deadline:
        found = await find([link.tag], max(1.0, min(10.0, deadline - time.monotonic())))
        if link.tag not in found:
            continue
        dev, _ = found[link.tag]

        def lost(_c, link=link):
            link.disconnects += 1
            say(f"{link.tag:5} link down")

        client = BleakClient(dev, disconnected_callback=lost, timeout=max(5.0, deadline - time.monotonic()))
        try:
            await client.connect()
            await client.start_notify(NUS_TX, link.on_data)
        except Exception as e:  # noqa: BLE001 - report and retry within the limit
            say(f"{link.tag:5} connect failed: {e}")
            try:
                await client.disconnect()
            except Exception:  # noqa: BLE001
                pass
            await asyncio.sleep(1)
            continue
        link.client = client
        link.connected_at = time.monotonic()
        link.last_rx = link.connected_at
        took = link.connected_at - t0
        say(f"{link.tag:5} up after {took:.1f} s")
        return took
    say(f"{link.tag:5} NOT up within {timeout:.0f} s")
    return None


async def disconnect(link: Link) -> None:
    if link.client is not None:
        try:
            await link.client.disconnect()
        except Exception as e:  # noqa: BLE001
            say(f"{link.tag:5} disconnect: {e}")
        link.client = None


async def send(link: Link, text: str) -> None:
    assert link.client is not None
    await link.client.write_gatt_char(NUS_RX, (text + "\n").encode(), response=True)


def order_of(arg: str) -> list[str]:
    tags = [t.strip().upper() for t in arg.split(",")]
    if sorted(tags) != ["NAV", "RADIO"]:
        sys.exit("--order needs nav,radio or radio,nav")
    return tags


async def cmd_scan(a) -> int:
    found = await find(["NAV", "RADIO"], a.seconds)
    for tag in ("NAV", "RADIO"):
        if tag in found:
            dev, rssi = found[tag]
            say(f"{tag:5} {NAMES[tag]} rssi={rssi} dBm address={dev.address}")
        else:
            say(f"{tag:5} {NAMES[tag]} not seen")
    return 0 if len(found) == 2 else 1


async def cmd_stream(a) -> int:
    links = {t: Link(t, a.verbose) for t in ("NAV", "RADIO")}
    ok = True
    for tag in order_of(a.order):
        ok &= await connect(links[tag]) is not None
    if ok:
        for l in links.values():
            l.reset_counts()
        say(f"streaming {a.seconds} s")
        await asyncio.sleep(a.seconds)
    for l in links.values():
        await disconnect(l)
        if ok:
            say(l.summary())
            ok &= l.clean()
    return 0 if ok else 1


async def cmd_rounds(a) -> int:
    passed = 0
    for r in range(1, a.rounds + 1):
        order = ["NAV", "RADIO"] if r % 2 else ["RADIO", "NAV"]
        say(f"round {r}/{a.rounds}, order {'+'.join(order)}")
        links = {t: Link(t, a.verbose) for t in order}
        t0 = time.monotonic()
        ok = True
        for tag in order:
            remaining = CONNECT_LIMIT_S - (time.monotonic() - t0)
            ok &= remaining > 0 and await connect(links[tag], remaining) is not None
        if ok:
            say(f"both up after {time.monotonic() - t0:.1f} s")
            for l in links.values():
                l.reset_counts()
            await asyncio.sleep(a.hold)
        for l in links.values():
            await disconnect(l)
            if ok:
                say(l.summary())
                ok &= l.clean()
        passed += ok
        say(f"round {r}: {'PASS' if ok else 'FAIL'}")
        await asyncio.sleep(3)  # let the board restart advertising
    say(f"rounds passed: {passed}/{a.rounds}")
    return 0 if passed == a.rounds else 1


async def cmd_drop(a) -> int:
    victim = a.who.upper()
    other = "RADIO" if victim == "NAV" else "NAV"
    links = {t: Link(t, a.verbose) for t in ("NAV", "RADIO")}
    for tag in ("NAV", "RADIO"):
        if await connect(links[tag]) is None:
            for l in links.values():
                await disconnect(l)
            return 1
    await asyncio.sleep(5)
    for l in links.values():
        l.reset_counts()
    say(f"DROP {victim} {a.pause}")
    await send(links[other], f"DROP {victim} {a.pause}")
    t_drop = time.monotonic()
    while links[victim].disconnects == 0 and time.monotonic() - t_drop < 10:
        await asyncio.sleep(0.2)
    await disconnect(links[victim])
    took = await connect(links[victim], a.pause + CONNECT_LIMIT_S)
    back = time.monotonic() - t_drop
    if took is not None:
        say(f"{victim:5} back {back:.1f} s after the drop (pause {a.pause} s)")
    remaining = a.seconds - (time.monotonic() - t_drop)
    if remaining > 0:
        await asyncio.sleep(remaining)
    ok = took is not None
    for l in links.values():
        await disconnect(l)
    say(links[other].summary())
    ok &= links[other].clean() and links[other].disconnects == 0
    v = links[victim]
    say(f"{victim:5} sentences after reconnect={v.sentences} foreign={v.wrong_letter} bad_cs={v.bad_checksum}")
    ok &= v.sentences > 0 and not v.wrong_letter and not v.bad_checksum
    say("drop check: " + ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


async def cmd_cmd(a) -> int:
    link = Link("NAV", a.verbose)
    if await connect(link) is None:
        return 1
    await send(link, " ".join(a.text))
    await asyncio.sleep(a.wait)
    await disconnect(link)
    return 0 if link.replies else 1


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("-v", "--verbose", action="store_true", help="also print $PBLEL and $PBLES lines")
    sub = p.add_subparsers(dest="mode", required=True)
    s = sub.add_parser("scan")
    s.add_argument("--seconds", type=float, default=10)
    s = sub.add_parser("stream")
    s.add_argument("--seconds", type=int, default=60)
    s.add_argument("--order", default="nav,radio")
    s = sub.add_parser("rounds")
    s.add_argument("--rounds", type=int, default=10)
    s.add_argument("--hold", type=int, default=15)
    s = sub.add_parser("drop")
    s.add_argument("who", choices=["NAV", "RADIO", "nav", "radio"])
    s.add_argument("--pause", type=int, default=10)
    s.add_argument("--seconds", type=int, default=90)
    s = sub.add_parser("cmd")
    s.add_argument("text", nargs="+")
    s.add_argument("--wait", type=float, default=3)
    a = p.parse_args()
    run = {"scan": cmd_scan, "stream": cmd_stream, "rounds": cmd_rounds, "drop": cmd_drop, "cmd": cmd_cmd}[a.mode]
    return asyncio.run(run(a))


if __name__ == "__main__":
    sys.exit(main())
