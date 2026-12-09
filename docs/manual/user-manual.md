<a id="top"></a>

<a href="../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-home-dark.svg"><img src="../images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-use-on-dark.svg"><img src="../images/nav/top-use-on.svg" alt="Use" height="34"></picture></a> <a href="../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-build-dark.svg"><img src="../images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-fw-dark.svg"><img src="../images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/top-project-dark.svg"><img src="../images/nav/top-project.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 📖 User manual

How to connect the bridge to OpenSoar, how it behaves and what to do when something looks wrong.

> [!NOTE]
> **Status:** Stock OpenSoar recovered synthetic Zander data on the hotspot with normal firmware 0.5.29 (S233–S234). See the [remaining bench checks](../project/open-items.md#software-and-acceptance). The [flight log](#flight-log) records minutes and radio channels from firmware 0.5.42 (bench tested, not yet in the aircraft) FLARM values and warnings from 0.5.43 and the viewer page from 0.5.44 (bench tested, not yet in the aircraft).

<a href="#quick-start"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-manual-user-manual-1-dark.svg"><img src="../images/nav/menu-manual-user-manual-1.svg" alt="1 · Quick start" height="30"></picture></a> <a href="#behaviour"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-manual-user-manual-2-dark.svg"><img src="../images/nav/menu-manual-user-manual-2.svg" alt="2 · How it behaves" height="30"></picture></a> <a href="#web-pages"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-manual-user-manual-3-dark.svg"><img src="../images/nav/menu-manual-user-manual-3.svg" alt="3 · Web pages" height="30"></picture></a> <a href="#troubleshooting"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/menu-manual-user-manual-4-dark.svg"><img src="../images/nav/menu-manual-user-manual-4.svg" alt="4 · Troubleshooting" height="30"></picture></a> <!-- page-menu -->

---

<a id="quick-start"></a>

## 1. 🚀 Quick start

<a href="#power-on"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/step-use-1-dark.svg"><img src="../images/nav/step-use-1.svg" alt="1 · Power on" height="30"></picture></a> <a href="#join-wifi"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/step-use-2-dark.svg"><img src="../images/nav/step-use-2.svg" alt="2 · Join the Wi-Fi" height="30"></picture></a> <a href="#open-status"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/step-use-3-dark.svg"><img src="../images/nav/step-use-3.svg" alt="3 · Open the status page" height="30"></picture></a> <a href="#connect-opensoar"><picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/step-use-4-dark.svg"><img src="../images/nav/step-use-4.svg" alt="4 · Connect OpenSoar" height="30"></picture></a>

<a id="power-on"></a>

### 1.1 Power on

Switch on the avionics supply. The bridge first looks for its stored network (see [Wi-Fi start-up](#wifi-startup)). In the glider there is none, so after the join time it opens its own hotspot. Without a stored network it opens the hotspot at once.

<a id="join-wifi"></a>

### 1.2 Join the Wi-Fi

| | |
| --- | --- |
| Network | `WiFi-BridgeTom` |
| Password | `BridgeTom-setup` by default ([logins](#logins)) |
| Bridge address | `10.10.10.10` |

The hotspot has no internet. The phone keeps its mobile internet; the bridge reaches OpenSoar over Wi-Fi by itself ([Connect OpenSoar](#connect-opensoar)). Set the phone up once:

- [ ] Join `WiFi-BridgeTom`.
- [ ] Android reports *no internet* and asks whether to stay connected: choose **Stay connected** (*Verbunden bleiben*). From now on the phone rejoins the hotspot by itself (S209).
- [ ] For mobile internet on the hotspot (R20): switch the phone's **Wi-Fi off and on once**. Until then the phone sends its internet traffic to the hotspot and has no internet; after the automatic rejoin it uses mobile data again. The status bar then shows 5G or LTE, possibly without a Wi-Fi symbol, although the phone is still on the hotspot (S285). The instrument data does not depend on this step.

> [!TIP]
> After this setup, never tap `WiFi-BridgeTom` in the Wi-Fi list. A network picked by hand becomes the phone's main network for that connection, and mobile internet stops until the next automatic rejoin. If the phone is not on the hotspot, switch Wi-Fi off and on instead. Keep OpenSoar on screen: with the screen locked, Android rejoins the hotspot only after unlocking (S215).

<a id="logins"></a>

**Default logins.** Every firmware build has these logins ([`config.h`](../../firmware/bridge/config.h)). Anyone with this repository knows them.

| Login | Where | User | Default password | Change it |
| --- | --- | --- | --- | --- |
| Hotspot | Wi-Fi `WiFi-BridgeTom` | — | `BridgeTom-setup` | [Settings page](#settings), hotspot fields |
| Settings | `/settings` and its [API calls](../../firmware/bridge/README.md#settings-page) | — | None: anyone on the bridge's Wi-Fi can change settings | — |
| Firmware upload (OTA) | `wifi-bridgetom.local` or the bridge's address (`10.10.10.10` on the hotspot), port 3232 | — | None during development (since 0.5.32); `BridgeTom-ota` in 0.5.31 and earlier | Before the aircraft build: remove `OTA_OPEN_DEV` and build with your own `OTA_PASSWORD` ([build](../../firmware/bridge/README.md#build)) |
| Network to join | Your own network | — | None built in; until one is set, the hotspot opens at once | [Settings page](#settings), network fields |

> [!IMPORTANT]
> Before the bridge goes into the aircraft, change the hotspot password and build with your own OTA password (remove `OTA_OPEN_DEV` from `config.h`). The settings page has no login: whoever can join the bridge's Wi-Fi can change its settings, and with the defaults anyone near the glider can also upload firmware.

<a id="open-status"></a>

### 1.3 Open the status page

Switch **Mobile data** off, type `http://10.10.10.10/` in the phone's browser, and switch mobile data on again when done. With mobile data on, the browser goes out over mobile data and does not reach the bridge (S207, S209). A green dot per device means data is arriving. More: [web pages](#web-pages).

<a id="connect-opensoar"></a>

### 1.4 Connect OpenSoar

Add one device per instrument in OpenSoar, each as a **TCP port** (OpenSoar listens; the bridge connects to it):

| Instrument | Port type and port | OpenSoar driver |
| --- | --- | --- |
| 📈 Zander ZS1 | TCP port `10110` | `Zander / SDI` |
| 📡 Classic FLARM | TCP port `2000` | `FLARM` |
| 📻 Becker AR6201 | TCP port `4352` | `AR62xx` ([driver](../research/becker-driver.md#consequences)) |
| 🔋 Supply voltage (optional) | TCP port `4353` | `OpenVario` |

The bridge connects to every phone on its hotspot on these four ports, a new attempt every 3 s until OpenSoar answers. After a power cut, a restart or a Wi-Fi gap the connections come back by themselves; nothing to press in OpenSoar (S207, S211).

On a network (bridge and phone on the same Wi-Fi) the bridge dials one phone: the **Phone address** from the [settings page](#settings), else the last phone that connected to a bridge port, else the network's gateway. With only *TCP port* entries the phone never connects to the bridge itself, so on a shared Wi-Fi enter the phone's address (S219).

*TCP client* entries to `10.10.10.10` with the same ports still work, as on the bridge already in the glider ([existing installation](../project/existing-installation.md#configuration)), but only while mobile data is off. Use either kind per instrument, not both.

---

<a id="behaviour"></a>

## 2. 🚦 How it behaves

<a id="wifi-startup"></a>

### 2.1 Wi-Fi start-up

<picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/state-wifi-startup-dark.svg"><img src="../images/nav/state-wifi-startup.svg" alt="Wi-Fi start-up: power on, join the stored network for the join time; if found, stay on the network and reconnect after a drop; if not found, open the hotspot WiFi-BridgeTom at 10.10.10.10 until the next restart" width="720"></picture>

| State | Bridge | You |
| --- | --- | --- |
| Joining network | Tries the stored network for the join time (default 15 s, changeable on the settings page) | Wait |
| On the network | Reachable at the address the router gave it (listed there as `wifi-bridgetom`). Rejoins by itself after a drop. Dials the phone's *TCP port* entries ([Connect OpenSoar](#connect-opensoar)) | Use this on the bench; set the phone address on the settings page |
| Hotspot | Opens `WiFi-BridgeTom` at `10.10.10.10` on 2.4 GHz channel 11 and **stays in hotspot mode until the next restart**; it does not look for the network again | Connect the phone to the hotspot. To get back to the network, [restart](#restart) the bridge |

<a id="trial"></a>

### 2.2 Changing Wi-Fi, hotspot or port settings

<picture><source media="(prefers-color-scheme: dark)" srcset="../images/nav/state-settings-trial-dark.svg"><img src="../images/nav/state-settings-trial.svg" alt="Settings trial: after saving Wi-Fi, hotspot or port settings the bridge restarts on trial; Keep within 10 minutes keeps them; a restart starts the 10 minutes again; after 10 minutes or at the 3rd start without Keep the previous settings come back" width="720"></picture>

| State | Bridge | You |
| --- | --- | --- |
| On trial | Restarts with the new settings. A banner on the settings page shows the time left | Reconnect, open the settings page and press **Keep** within 10 minutes |
| Restart during the trial | Counts as one of 3 starts without *Keep*; the 10 minutes start again | Press *Keep* after reconnecting |
| Kept | The new settings stay | — |
| Previous settings back | After 10 minutes, or at the 3rd start without *Keep*: restores the settings from before and restarts | Reconnect with the old settings |

Baud rate and serial frame changes apply at once, without a trial.

<a id="restart"></a>

### 2.3 Other situations

| Situation | Bridge |
| --- | --- |
| **Restart bridge** (settings page or status page) | Restarts with the stored settings; nothing is written. It closes the app connections first, so the apps reconnect by themselves, as after a settings change or firmware update (S198) |
| **Reset to defaults** | Forgets all saved settings and restarts with the firmware defaults |
| Power cut | Keeps the settings, the [lifetime record](../../firmware/bridge/README.md#lifetime-record) and the saved log. The web log and the supply voltage chart start empty |
| Several apps on Zander or FLARM | Up to 4 apps per port and **6 app connections in all** (one phone with four devices uses 4). Further connections are refused. An app that falls behind skips data and catches up. If its send queue makes no progress for 60 s, the bridge closes the connection. TCP can end it sooner (S236). |
| Becker port | One app at a time owns the radio, whether the bridge dialed it or the app connected. A second one is refused until the first closes; the bridge dials the next phone only then |
| Phone leaves the hotspot | The bridge closes that phone's connections at once and dials it again when it is back |
| Phone vanishes while the bridge keeps running | The bridge closes unresponsive connections after about 15 s, including on quiet ports |
| Bridge stops taking connections or its web pages stop | It restarts by itself: after 3 failed self-checks 30 s apart, or after 60 s without a sign of life from its web task. Apps are closed first and the bridge dials them again |
| Supply below 11.5 V for 10 s | Warning in the web log; forwarding continues |
| Chip sensor at 100 °C for 1 min (before the [offset](#chip-calibration)) | Warning in the web log; forwarding continues. The chip runs hotter than the air in the housing |

---

<a id="web-pages"></a>

## 3. 📱 Web pages

Open them in the phone's browser at `http://10.10.10.10/` (hotspot, with mobile data off) or at the address from the router (network). A computer on the same network or hotspot can also use `http://wifi-bridgetom.local/`.

| Page | Address | What it shows | Password |
| --- | --- | --- | --- |
| Status | `/` | Firmware, uptime, Wi-Fi signal; one row per device with a green dot while data arrives, baud rate, port, connected apps, errors; with no app connected, whom the bridge dials and why it is not connected yet (*app not listening*: OpenSoar has no *TCP port* entry for this port or is closed); *All settings* | — |
| <a id="settings"></a>Settings | `/settings` | One section per topic, opened from the menu at the top; *n changed* marks unsaved edits, *check* a refused field. Device profile, baud, frame and port per device, each port with the matching OpenSoar entry; network, join time and phone address; hotspot; supply voltage; chip temperature offset ([calibration](#chip-calibration)). **Detect** finds the baud rate on the Zander and FLARM inputs. **Save and restart**, **Keep**, **Restart bridge**, **Reset to defaults** | — |
| Data monitor | `/monitor` | The data passing each device, as text or hex; pause and download. The browser keeps up to 5,000 lines per device until **Clear** | — |
| Web log | `/log` | What the bridge did since the last power cut. The *Saved* view (`/log#saved`) shows the errors and warnings kept through power cuts. The browser keeps up to 10,000 live lines until **Clear** | — |

Passwords are never shown. Leave a password field empty to keep the current one.

<img src="../images/status-page.png" width="240" alt="Status page on a phone: Zander, FLARM and Becker rows, all settings open"> <img src="../images/settings-page.png" width="240" alt="Settings page on a phone: section menu, the Zander section open with the matching OpenSoar entry, other sections closed"> <img src="../images/monitor-page.png" width="240" alt="Data monitor on a phone with demo NMEA lines from and to the Zander">

Details for each page: [firmware reference](../../firmware/bridge/README.md#status-page).

<a id="chip-calibration"></a>

### 3.1 Calibrating the chip temperature

The ESP32's sensor reads far too high, by a different amount on each chip (about +38 °C on the bench bridge, S187). Until an offset is stored, every chip temperature shows as *uncorrected*.

- [ ] Switch the bridge off for at least 30 minutes, in the place where it stays.
- [ ] Switch it on and open **Settings** › *Chip temperature* › **Calibrate chip temperature**.
- [ ] Tick *The bridge was off for at least 30 minutes, in the same place as now.*
- [ ] Enter the room temperature in °C (0 to 45) and press **Calibrate and restart**.

The bridge subtracts the room temperature from its earliest reading of this start and stores the difference (0 to 60 °C) as the offset; the result is accurate to about ±5 °C. Calibration is offered only after a start from power off. The offset stays through restarts and updates; set it by hand in the same field, or 0 to remove it. A new offset also corrects the highest chip temperature already in the lifetime record.

---

<a id="flight-log"></a>

### 3.2 Flight log and privacy

| Question | Answer |
| --- | --- |
| What is logged | Your flight (time, one position a minute, height, speed, radio frequencies), the bridge's health, and FLARM warnings |
| What about other aircraft | No ID, no type, no track. Each minute only: how many, the nearest one's distance and height difference, and the farthest one heard |
| Aircraft with FLARM "no track" | Only counted, once per flight. A warning from one keeps its time and level. With an older FLARM data port setting (protocol below 8) the flag is missing, so the log keeps no distances or heights of other aircraft |
| How to see it | Open the bridge's status page and tap **Flight log** (`/flightlog`): flights, traffic, what happened and charts. Tap **Save the viewer** to keep the page on your phone (Chrome's own "Download page" keeps no script), open it later from the Downloads list without the bridge, then pick the two CSV files |
| How to get the files | Open `/api/flightlog/minutes.csv` or `/api/flightlog/events.csv` on the bridge's address, or use the buttons on the Flight log page, which also has **Clear the log** |
| Where the data is | On the bridge only, until you download it. The oldest entries are overwritten |
| Who can read it | Anyone on the bridge's Wi-Fi: [change the default password](#logins) |
| Data protection | Designed to follow FLARM's "no track" rule and to keep as little as possible under the GDPR (DSGVO). Our own assessment, not legal advice; not confirmed by FLARM or an authority ([details](../design/architecture.md#log-privacy)) |

<a id="troubleshooting"></a>

## 4. 🛠️ Troubleshooting

| Symptom | Likely cause | Do this |
| --- | --- | --- |
| Hotspot `WiFi-BridgeTom` not visible | The bridge found its stored network, or is still joining | Wait for the join time. On the bench, open the bridge's address from the router instead |
| Need the hotspot on the bench | The stored network is in range | Switch the network off, or change the network name on the settings page; the change runs on [trial](#trial) and comes back by itself |
| Status page does not open | Mobile data is on: the browser goes out over mobile data (S207, S209) | Switch **Mobile data** off, open `http://10.10.10.10/`, switch it on again |
| No mobile internet while on the hotspot | The hotspot was picked by hand in the Wi-Fi list, so it is the phone's main network for this connection (S209) | Switch Wi-Fi off and on; after the automatic rejoin the phone uses mobile data again |
| Phone does not rejoin the hotspot after a bridge restart | *Stay connected* was never chosen for `WiFi-BridgeTom`, so Android does not rejoin it by itself (S207, S208) | Forget the network and repeat the [setup](#join-wifi) |
| OpenSoar devices stay at *Verbinde…* while the phone is on the hotspot | They are *TCP client* entries and mobile data is on | Change them to *TCP port* entries ([Connect OpenSoar](#connect-opensoar)) |
| Phone joins another Wi-Fi network after a bridge restart in hotspot mode | Android auto-joined a saved network | Turn off *auto-connect* for the competing network during the bench check |
| Network mode: after a power cut, devices that were receiving show *No data* | The app still holds old TCP connections (S190, S193–S195, S197; planned restarts close them, S198) | Switch the phone's Wi-Fi off and on once; the apps reopen all ports within about 30 s. Or in the app, go to **Menu → Config → Devices**, select each affected bridge device and press **Reconnect**. Check that fresh data returns on the active feeds |
| Settings changed back by themselves | *Keep* was not pressed in time | Save again, reconnect and press *Keep* |
| OpenSoar cannot connect to the radio | Another device already owns the Becker port | Close OpenSoar on the other device |
| Data or radio replies stall for a few seconds about once a minute | OpenSoar keeps retrying a Bluetooth device that is not there, which holds up the phone's Wi-Fi (S288) | In **Menu → Config → Devices**, disable the unused Bluetooth entries |
| No green dot for Zander or FLARM | Wrong baud rate, or the instrument is off | Press **Detect** on the settings page; check the [wiring](../hardware/wiring.md#overview) |

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../README.md)</kbd>
