<a id="top"></a>

<a href="../../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-home-dark.svg"><img src="../../../docs/images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-use-dark.svg"><img src="../../../docs/images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-build-on-dark.svg"><img src="../../../docs/images/nav/top-build-on.svg" alt="Build" height="34"></picture></a> <a href="../../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-fw-dark.svg"><img src="../../../docs/images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-project-dark.svg"><img src="../../../docs/images/nav/top-project.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 📦 ESP32 holder

Holds the ESP32 at its short ends: two end blocks glued onto the housing floor, a USB cap with one screw, and a gluing jig. Rules: [housing § 2](../../../docs/hardware/housing.md#rules); checks: [§ 2.3](../../../docs/hardware/housing.md#fit-test). Built in Autodesk Fusion through MCP, 2026-11-12, and tested as a standalone holder. The [current housing base](../housing-body-v1/README.md) integrates both ESP32 end supports.

> [!NOTE]
> **Status:** reference files; current work is tracked in the [roadmap](../../../docs/project/roadmap.md#work-packages).

<a id="files"></a>

## 1. 📁 Files

| File | Use |
| --- | --- |
| `esp32-holder.f3d` | Editable Fusion archive with the full timeline; open with *File › Open › Open from my computer* |
| `esp32-holder.3mf` | Print-ready mesh (high refinement), four pieces in print orientation |
| `esp32-holder.step` | Solid model for checking dimensions or re-slicing |

---

<a id="pieces-and-dimensions"></a>

## 2. 📏 Pieces and dimensions

- Units: millimetres; Z is the print direction. Print every piece as placed, without supports; about 4.6 cm³.
- Heights below are above the housing floor; PCB underside 4.5 mm (clears the header solder tails).

| Piece | Size (mm) | Description |
| --- | --- | --- |
| A antenna cap | 9 × 38.5 foot, 11.2 high | Printed standing on its antenna-facing side. Broad glue foot; side walls along both long board edges; corner end walls; lips 1.7 thick (EN side 1.9 wide, BOOT side 1.5 wide, 0.25 clear of header strip and module); chamfered ledge under the board; bridge with a pad reaching 2 mm onto the shield, 0.3 mm pre-load; above the header strips the bridge is 1 mm narrower on each side for the first header pins; open window for the antenna overhang |
| B USB screw block | 15.5 × 24.5 foot, 9.2 high | Broad glue foot under and in front of the USB end; ledge under the board, two end stops, boss directly in front of the USB socket with a Ø2.2 pilot hole for M2.5 |
| U USB cap | 13.3 × 11.3 × 5 | Covers top and sides of the USB socket, pad 0.2 mm onto it; Ø2.8 hole for the M2.5 × 8 screw. Printed top down |
| J gluing jig | 49 × 28.5 dummy board with a dummy USB socket | Holds A and B at the board's exact spacing while their feet are glued: fit it into A like the board, set B under its USB end, screw U on. Remove after the glue has cured |

Values from the CAD model: shield top 3.2 mm and USB socket top 3.74 mm above the PCB, shield starting at the antenna-end PCB edge.

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../../README.md)</kbd>
