<a id="top"></a>

<a href="../../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-home-dark.svg"><img src="../../../docs/images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-use-dark.svg"><img src="../../../docs/images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-build-dark.svg"><img src="../../../docs/images/nav/top-build.svg" alt="Build" height="34"></picture></a> <a href="../../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-fw-on-dark.svg"><img src="../../../docs/images/nav/top-fw-on.svg" alt="Firmware" height="34"></picture></a> <a href="../../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-project-dark.svg"><img src="../../../docs/images/nav/top-project.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 💾 Public OTA loader image (hotspot only)

Ready-made image for the first USB flash of a bridge ESP32; later firmware goes over its hotspot. All settings (board, partition scheme, hotspot, OTA, flash address, checksums) are in [`manifest.json`](manifest.json). Source and build: [OTA loader](../README.md).

> [!NOTE]
> **Status:** tested on a bench board: hotspot opens at start-up and a phone joins with the public password (S100 in [sources](../../../docs/research/sources.md)). The `manifest.json` field `tested_on_board` is written by the build script and stays `false` until the next rebuild. Flashing and troubleshooting: [Flash over USB](../README.md#flash-usb).

<a id="public-passwords"></a>

## 1. ⚠️ Public passwords

> [!WARNING]
> The passwords are public. Anyone in range who knows this repository can upload firmware while this image runs. Bench use only.

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../../README.md)</kbd>
