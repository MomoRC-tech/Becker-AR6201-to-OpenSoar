<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# ✅ Test strategy

What the software tests cover and which checks to repeat after a change.

> [!NOTE]
> **Status:** in use for the bridge software; package status is in the [roadmap](roadmap.md#work-packages).

---

<a id="test-coverage"></a>

## 1. 🧱 Test coverage

| Layer | Tests |
| --- | --- |
| Driver and protocol | Independent framing, CRC and channel vectors; zero and A5 bytes; short or invalid frames; unknown or stale state; local tuning; two instances; reconnect; documented replies |
| Bridge | Exact bytes and order; split and merged reads; bursts; slow clients; partial writes; disconnects; single writer; boot and debug output kept away from devices; navigation in parallel |

Radio acceptance and reply bytes are checked on the real radio, not inferred from a successful write.

---

<a id="regression-checks"></a>

## 2. 🔁 Checks to repeat after a change

Not every change needs every test: repeat the rows of each area the change touches.

- **GitHub, every push:** the [CI workflow](../../.github/workflows/ci.yml) runs the Python tool tests, the host tests ([settings](../../tools/host_settings/settings_test.cpp), [app queue](../../tools/host_app_queue/app_queue_test.cpp), [app session](../../tools/host_app_session/app_session_test.cpp), [planned restart](../../tools/host_planned_restart/planned_restart_test.cpp)) and the docs check (`check_docs.py`: relative links and anchors).
- **GitHub, firmware changes:** it also builds the normal and bench-open images with the recorded toolchain.
- **Bench:** the rows below, on the assembled bench bridge (commands in the [firmware README](../../firmware/bridge/README.md)). Wi-Fi, phones, power cuts and serial timing need the hardware; the ESP32 emulators have no Wi-Fi.
- **Moving checks to GitHub:** firmware logic that runs without the ESP32 gets a host test like [`settings_test.cpp`](../../tools/host_settings/settings_test.cpp), then CI runs it on every push.
- **One rule at a time:** when a change touches an area anyway, move that area's decision rule out of the ESP32 calls into a small function with its inputs as arguments (time, station list, socket result) and add a host test for it. No refactor for its own sake. Candidates, most changed first: dial schedule, radio ownership, supply sentence, log ring. Done: app queue and stall close (0.5.34).

| Change | Repeat |
| --- | --- |
| Any firmware change | CI green; [loop check](../../firmware/bridge/README.md#loop-check) `bridge_loop_test.py --radio-loop`; new row in the [resource table](../../firmware/bridge/README.md#build) |
| Status, settings, monitor or log page | `monitor_test.py`, `log_test.py`; new screenshots with `status_screenshot.py` |
| Forwarding, buffers, RAM, CPU clock | 5 min [`bridge_acceptance_test.py`](../../firmware/bridge/README.md#slow-app-check) (`--seconds 300`) with both feeds, radio loop and voltage port; 30 min once at the end of each work package |
| Final firmware before the aircraft test | All rows above; forwarding runs of 1 hour |
| Wi-Fi, hotspot, dial, startup order | Phone reconnect: [card T9](aircraft-ground-test.md#test-cards) with `--cut-wait 180`, read with `power_cut_timing.py`; random power cuts with `power_cut_stress.py --feed` (sends a test sentence through MoBench-Uno and checks it is still forwarded after the cuts) |
| Settings, lifetime record, saved log, any flash write | `records_test.py`; `settings_test.py` on a spare bridge (it ends with a factory reset); `settings_power_cut_test.py` (cuts during a save and a trial rollback, keeps the bridge's settings); `power_cut_stress.py --feed` |
| Voltage or chip temperature | `supply_test.py`; the chip temperature on the status page |
| Radio port | `radio_robustness_test.py`; the real-radio checks of [open items](open-items.md#software-and-acceptance) |
| Toolchain or core upgrade | All rows above |
| Python tools only | CI green |
| Documentation only | Links, anchors and `git diff --check`; no build or device test |

---

<a href="firmware-plan.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/foot-prev-docs-project-firmware-plan-dark.svg"><img src="../images/nav/foot-prev-docs-project-firmware-plan.svg" alt="Previous: Bridge firmware plan" width="49%"></picture></a> <!-- page-footer -->

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
