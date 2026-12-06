<a id="top"></a>

<a href="../../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-home-dark.svg"><img src="../../../docs/images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-use-dark.svg"><img src="../../../docs/images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-build-on-dark.svg"><img src="../../../docs/images/nav/top-build-on.svg" alt="Build" height="34"></picture></a> <a href="../../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-fw-dark.svg"><img src="../../../docs/images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-project-dark.svg"><img src="../../../docs/images/nav/top-project.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 📦 Housing body v2 (ESP32-C6)

Version 2 of the housing: [housing body v1](../housing-body-v1/README.md) with the ESP32-C6 board on the [glued C6 adapter](../c6-adapter/README.md) in place of the original ESP32 (roadmap [V7](../../../docs/project/roadmap.md#v2-migration)). Fusion master: `Housing body - prototype v2`, version 2 (S265, S266). This folder holds a complete set of print and model files for version 2. See the [design rules](../../../docs/hardware/housing.md#rules) and [physical fit checks](../../../docs/project/open-items.md#housing).

> [!NOTE]
> **Status:** reference files; current work is tracked in the [roadmap](../../../docs/project/roadmap.md#work-packages).

<a id="changes-and-files"></a>

## 1. 📦 Changes and files

<img src="hood-grille-assembled.png" width="560" alt="Deep-blue hood on the green base, with eight pairs of variable-length roof slots and the WIFI Bridge title below the emblem">

### 1.1 Changes from v1

| Part | Change |
| --- | --- |
| Base tray | Old ESP32 antenna-end frame cut down to its 2.6 mm pad (X 69.0–78.6); the breakaway nose-support platform and its print file are gone |
| RS-232 clamp | USB-C clearance pocket at the USB end; position, M2.5 screw, board slots and arm unchanged |
| C6 adapter | New glued sled with three M2 standoffs, files in [c6-adapter](../c6-adapter/README.md) |
| Board reference | Waveshare ESP32-C6-DEV-KIT-N8 (S264) as a local component; the old ESP32 reference is hidden, not deleted, because the harness refers to it |
| Hood, logo insert, connector wall, MAX490/UBEC stack, ferrite cradle | Unchanged; files identical to v1 |
| Harness | Still the v1 harness to the old ESP32 headers; reworked at roadmap V8. Route data: [v1 routing study](../housing-body-v1/routing-study.json) |

### 1.2 Files

| File | Use |
| --- | --- |
| [housing-enclosure-fit.f3d](housing-enclosure-fit.f3d) | Full assembly exported from the Fusion master version 2. Open with *File › Open › Open from my computer* |
| [housing-base.f3d](housing-base.f3d), `housing-hood.f3d` | Fusion part archives. Edit hood lettering in the full assembly, which contains the insert references |
| [housing-base.3mf](housing-base.3mf), [housing-hood.3mf](housing-hood.3mf), [housing-logo-insert.3mf](housing-logo-insert.3mf) | Print meshes at Z = 0. Base floor down, no support. Hood and logo top down in shared coordinates; load them together as one object with two parts. Deep blue hood, dark green logo and text |
| [rs232-clamp.3mf](rs232-clamp.3mf) | RS-232 clamp with the USB-C pocket. Print top up in PETG with support under the arm and slot plate |
| `housing-logo-insert.f3d`, `housing-logo-insert.step` | Logo and "7-20V" insert as its own part |
| `housing-base.step`, `housing-hood.step` | Solid models in the layout frame |

- Dimensions, colours, connector wall, vents, tie loops and the mating XT30 plug: as in [housing body v1](../housing-body-v1/README.md).
- To edit the C6 sled, activate `C6 adapter (glued sled)`; the RS-232 clamp is under `ESP32 holder with RS-232 clamp`, the carrier under `MAX490 and UBEC stack`.
- Slicer checks (Bambu Studio, P1S, PETG, 0.20 mm): base floor down without support, clamp top up with tree support (S265).

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../../README.md)</kbd>
