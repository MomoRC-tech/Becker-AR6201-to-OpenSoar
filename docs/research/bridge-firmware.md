<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-dark.svg"><img src="../images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-on-dark.svg"><img src="../images/nav/top-project-on.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 📶 Bridge firmware

References for the selected ESP32 serial bridge and its alternatives.

> [!NOTE]
> **Status:** Yuri's ESP-Serial-Bridge is the selected firmware baseline ([ADR-02](../design/architecture.md#adr-02)). Bluetooth research is [parked](../project/bluetooth-parked.md).

<a href="#firmware-requirements"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-research-bridge-firmware-1-dark.svg"><img src="../images/nav/menu-research-bridge-firmware-1.svg" alt="1 · Requirements for any firmware" height="30"></picture></a> <a href="#candidates"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-research-bridge-firmware-2-dark.svg"><img src="../images/nav/menu-research-bridge-firmware-2.svg" alt="2 · Candidates" height="30"></picture></a> <a href="#alternatives"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-research-bridge-firmware-3-dark.svg"><img src="../images/nav/menu-research-bridge-firmware-3.svg" alt="3 · Alternatives" height="30"></picture></a> <!-- page-menu -->

Related: 📻 [Becker driver](becker-driver.md) · 📚 [Sources](sources.md)

---

<a id="firmware-requirements"></a>

## 1. 📐 Requirements for any firmware

- Forwards bytes unchanged, with bounded buffers and checked writes.
- Keeps debug output away from the device ports.
- Exactly one client may send to the radio at a time.
- Navigation data keeps flowing while the radio path is busy.

---

<a id="candidates"></a>

## 2. 🧪 Candidates

The selected baseline is Yuri's ESP-Serial-Bridge at 130f731. The [adoption review](reviews/2026-11-16-yuri-adoption.md) records the build and retained features. The [comparison with AlphaLima](reviews/2026-11-17-bridge-projects-check.md) records the alternatives considered.

---

<a id="alternatives"></a>

## 3. 🔀 Alternatives

| Project | What it offers | To check |
| --- | --- | --- |
| [DroneBridge ESP32](https://github.com/DroneBridge/ESP32/tree/25b3d9c60ca4cb958ad7156a742436c6a4361475) — Apache-2.0 | Transparent bidirectional mode, TCP port 5760, flush timeout, host tests | Whether it handles several independent UARTs; forwarding code not audited |
| [XCVario](https://github.com/iltis42/XCVario/tree/1c5ad83a9e0911b81bb0bd5a47243bea5746f6c2) — GPL-2.0 | ESP32 gliding instrument with serial/Wi-Fi routing (`Router.cpp`) | Good reference for coexistence; adopting the whole firmware is out of scope |
| [GS-Traffic2WIFI 7b1d41d](https://github.com/gs-avionik-gunnar/GS-Traffic2WIFI/tree/7b1d41d2a97f66d70715768199aa15746753cadf) — MIT | One FLARM/NMEA port to TCP, network with hotspot fallback, web page in its own task; drops a client after three short writes | Reference for client handling in step 5 ([check](reviews/2026-11-17-bridge-projects-check.md#other-projects)) |
| [BtBridge 62ebaf6](https://github.com/iltis42/BtBridge/tree/62ebaf63b6522b3dbd273aa22181e6ce32764842) — GPL-2.0 | Two serial ports (FLARM, radios) to Wi-Fi TCP or Bluetooth; only the first client writes to the device | Reference only (GPL) |

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
