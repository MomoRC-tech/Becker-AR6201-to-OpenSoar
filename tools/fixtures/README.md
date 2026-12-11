# Captured test streams

Sanitized captures for replay and test-stream generation. Source: ground session in the trailer, 2026-12-11, bridge 0.5.47 on the installed Becker AR6201, Zander ZS1 and FLARM (S325).

| Folder | Content |
| --- | --- |
| `ground-test-2026-12-11` | 16:56–17:14, about 12 min of data: T0, T2 (with a 6.5 min hole after a bridge restart) and free logging. Radio both ways (6 OpenSoar frequency commands with replies, knob and swap changes on the radio), Zander at 4800 baud, FLARM at 19200, supply voltage |

Each file has one JSON record per received chunk: `t` in epoch milliseconds, `hex` the bytes; `radio.jsonl` also `dir` (`from` radio or `to` radio) and `bridge_ms`. `markers.jsonl` holds the card start and end.

```powershell
python tools/capture_replay.py tools/fixtures/ground-test-2026-12-11 --card LOG --loop
python tools/aircraft_report.py tools/fixtures/ground-test-2026-12-11
```

- Positions are synthetic (first fix at 48.5 N, 9.0 E, later fixes keep their distance); NMEA checksums are valid; the Zander waypoint is renamed. Byte counts, timing and chunk sizes are the original.
- Contains the real faults of the session: the truncated `$GPRMB`, the gaps where the recording phone was refused, the restart hole. Replay a single card or use `--max-gap` to skip the hole.
- Made with `tools/capture_sanitize.py`; the raw folder holds the hotspot name and addresses and stays private.
- Not here: bridge log, status polls, settings, operator answers.
