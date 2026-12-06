<a id="top"></a>

<a href="../../../README.md"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-home-dark.svg"><img src="../../../docs/images/nav/top-home.svg" alt="Overview" height="34"></picture></a> <a href="../../../docs/README.md#use"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-use-dark.svg"><img src="../../../docs/images/nav/top-use.svg" alt="Use" height="34"></picture></a> <a href="../../../docs/README.md#build"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-build-on-dark.svg"><img src="../../../docs/images/nav/top-build-on.svg" alt="Build" height="34"></picture></a> <a href="../../../docs/README.md#firmware"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-fw-dark.svg"><img src="../../../docs/images/nav/top-fw.svg" alt="Firmware" height="34"></picture></a> <a href="../../../docs/README.md#project"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/top-project-dark.svg"><img src="../../../docs/images/nav/top-project.svg" alt="Project" height="34"></picture></a> <!-- top-bar -->

# 🧩 Connector wall print test

Two short slices of the [housing body v1](../housing-body-v1/README.md) base, cut unchanged from the current `housing-base.step`: the connector wall with its floor strip, collar, nut pockets, engraved labels and the corner posts, 11.5 mm deep from the outer face, tie loops cut off. They check the XT30 and DE-9 openings as the base prints them — standing, with the 10.55 and 19.9 mm bridges — before printing the whole base. Rules: [housing § 2](../../../docs/hardware/housing.md#rules).

> [!NOTE]
> **Status:** reference files; current work is tracked in the [roadmap](../../../docs/project/roadmap.md#work-packages).

<a href="#files"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/menu-cad-housing-connector-print-test-README-1-dark.svg"><img src="../../../docs/images/nav/menu-cad-housing-connector-print-test-README-1.svg" alt="1 · Files" height="30"></picture></a> <a href="#print"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/menu-cad-housing-connector-print-test-README-2-dark.svg"><img src="../../../docs/images/nav/menu-cad-housing-connector-print-test-README-2.svg" alt="2 · Print" height="30"></picture></a> <a href="#checklist"><picture><source media="(prefers-color-scheme: dark)" srcset="../../../docs/images/nav/menu-cad-housing-connector-print-test-README-3-dark.svg"><img src="../../../docs/images/nav/menu-cad-housing-connector-print-test-README-3.svg" alt="3 · Checklist" height="30"></picture></a> <!-- page-menu -->

<a id="files"></a>

## 1. 📁 Files

| File | Slice (layout Z, mm) | Checks |
| --- | --- | --- |
| `xt30-print-test.3mf` / `.step` | −29.5 to −8.6 (side wall to between the openings) | XT30 pocket 10.55 × 5.25 with chamfer fill, collar, "7-20V" label, XT30 corner post with insert hole |
| `de9-print-test.3mf` / `.step` | −8.6 to 34.5 (between the openings to the other side wall) | DE-9 flange recess 31.6 × 13.2 × 1.0, D-shaped cutout, Ø3.4 holes, nut pockets, "INSTR" label, far corner post |

---

<a id="print"></a>

## 2. 🖨️ Print

- **Print:** like the base: floor down, same PETG and settings, no supports. The 3MF files are already in that orientation (Z up); the STEP files are rotated the same way.
- **Material:** about 2.9 and 3.7 cm³.

---

<a id="checklist"></a>

## 3. ✅ Checklist

Checklist after printing:

- [ ] XT30 goes in front first from the inside, raised markings stop at the inner face, press fit holds, plug mates and unplugs.
- [ ] Top bridge of the XT30 pocket clean, no sag into the opening.
- [ ] DE-9 flange sits flush in the recess, rear body passes the D-cutout without forcing, the 19.9 mm bridge clean.
- [ ] Jackposts through the holes, nuts drop into the pockets, mated cable plug locks.
- [ ] Engraved labels readable.

---

<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](../../../README.md)</kbd>
