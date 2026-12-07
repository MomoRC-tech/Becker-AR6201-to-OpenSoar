# Repository work instructions

## Scope and starting point

This project is preparing a bench prototype. Read README.md, the current package in docs/project/roadmap.md, and only the source/documents needed for that package. Check repository status and preserve unrelated edits.

The roadmap status box names the current focus. Do not restate project status, step progress or versions in agent instruction files (this file, CLAUDE.md, docs/agents); link to the roadmap instead.

Standing rules: all work runs on `main`; version 1 is preserved in the release `esp32-original-final` and parked work in its own release (see the roadmap), so restore from a release instead of keeping side branches. Parked work stays out of scope until the owner resumes it. Use the accepted housing design linked from the roadmap and reopen mechanical design only if a physical check calls for a change. The bridge firmware follows the approved plan in the roadmap, one step at a time; ask the owner before removing any upstream feature from it. Ask the owner for each hardware decision (part choice, circuit option, wiring choice) separately; present the options with a recommendation, then record the answer.

The roadmap is the single work queue. A listed package, proposed ADR or recommendation is not implementation approval. For a broad request to continue, use the next package and its stated boundaries.

### One writer at a time

Several agents (Claude, ChatGPT/Codex) work on this repository. Before the first edit of a task:

1. `git fetch origin`. If the checkout is behind `origin/main`, update it first (fast-forward only). If it has commits or uncommitted changes that are not part of this task, stop and report. Ignore untracked files under the repository-root `.codex-attachments/` directory for this check and the pre-commit review. Leave them untouched and unstaged. Tracked changes there follow the usual rules.
2. Fusion: compare the cloud version of the housing design with the newest Fusion version recorded in docs/research/sources.md (the latest S-entry for the housing design). If the cloud version is newer, someone else changed it: stop and report. After saving, record the new version there in the same commit as the export.

Finish every task with a push to `main` (see Preservation and delivery), so the next agent starts from it. Do not leave finished work on a side branch.

---

## Evidence and engineering rules

- Keep evidence detail in docs/research/sources.md: revision, page and what was checked. Other pages cite a source ID (for example S10) where it matters, without repeating evidence labels or caveats.
- Base technical claims on a source; say plainly when something is an estimate or inference.
- Match radio identity and hardware/software revision before choosing wiring or serial parameters. Never substitute candidate defaults for installed settings.
- Do not silently expand an analysis task into firmware implementation, flashing, hardware changes or aircraft work.
- Reuse existing architecture/tools; review file-level licenses before copying code. Do not select a repository license without the owner's decision.
- Fusion work requires the `momorc-fusion360-workflow` skill from the owner's skills repository `MomoRC-tech/Momos-AI-Skills-and-plugins`. Check that it is installed before any Fusion edit; if it is missing, install it from that repository or ask the owner, and do not work in Fusion without it. Follow it for cut targets, editing and verification. These project rules take precedence:
  - Keep the board references embedded as local components in the standalone Fusion housing assembly.
  - Always save the Fusion design and verify that the save succeeded before exporting.

---

## Small increments and verification

One question or behavior change per increment. Before changing logic, identify the affected requirement, expected outcome and suitable regression check. For broad later packages, choose a bounded subtask rather than implementing the whole plan.

Bridge web pages: after any change to the status, settings or monitor page, run `python tools/status_screenshot.py <bridge address>` against the bridge running that firmware and commit the new `docs/images/status-start.png`, `status-page.png`, `settings-page.png` and `monitor-page.png` with the change.

Bridge firmware versions: add a row on top of the [resource table](firmware/bridge/README.md#build) for every new version and release.

For documentation-only work, check consistency, relative links/anchors, source support and whitespace; do not build applications or run device tests. State what was not tested. Simulation and static analysis are not physical acceptance.

For bench serial work, check the [MoBench-Uno manual](https://github.com/MomoRC-tech/test-equipment--arduino-uno-esp32/blob/main/docs/manual.md) (its own repository, checked out beside this one) for the RS-232 sources, power cuts and commands; on this bench its port 1 feeds the Zander input.

Update the document that owns the information: user manual for how the bridge behaves and how to use it; build guide for the build order; requirements for requirements/assumptions/risks; existing-installation for the installed inventory; open-items for missing evidence and owners; sources for evidence; architecture for decisions; wiring for signal pinning and bench bring-up; power for supply, grounding and current assumptions; modules for parts; housing for mechanical design, part sizes and connector mounting; roadmap for work status. Dated reviews in docs/research/reviews are frozen records. Keep documentation current. Remove superseded selections, guidance, references and assets once they no longer support the current project state. Use Git history for previous versions. Keep one concise verification summary per package, with detailed evidence only where useful.

## Writing style

Write for a person building the bridge, not for an auditor.

- Prefer bullet lists and tables over paragraphs. Short fragments are fine when they stay understandable. Say what to do, then why if it is not obvious.
- Do not append "unverified", "remains open" or "confirm…" to individual cells or sentences; the page's status box covers it.
- Open questions live only in docs/project/open-items.md; other pages link to it.
- Use warning boxes only for things that can damage hardware or affect flight safety, one box per hazard.
- Each fact has one owning page; elsewhere, link to it instead of restating it.
- No decision narratives or chronology of owner choices; record the current selection.
- README: the user-facing entry point. What the bridge is, its features, and how to build, set up and use it; development material (roadmap, status, documentation index, firmware, work instructions) sits behind the prominent *For developers* section.

## Page layout

Pages must be easy to scan for a human reader. Every page in docs/ (except the frozen reviews and the agent configuration in docs/agents) and every README under firmware/ and cad/ follows this pattern:

| Element | Form |
| --- | --- |
| Title | `# <icon> Title`, preceded by `<a id="top"></a>` and the top bar |
| Top bar | Generated tabs above the title: 🏠 Overview · 📖 Use · 🔧 Build · 💾 Firmware · 🧭 Project, the page's area highlighted. The line ends in `<!-- top-bar -->`; `python tools/nav_graphics.py` writes it from the page's folder |
| Purpose | One sentence on what the page is for |
| Status | One `> [!NOTE]` box with **Status:** — the only status statement on the page |
| Contents | Section menu: one line of generated pills for the H2 sections when a page has three or more. `python tools/nav_graphics.py` builds it from the numbered H2 sections and their ids and rewrites the line ending in `<!-- page-menu -->`; run it after adding or renaming a section |
| H2 sections | `## 1. <icon> Title`, each preceded by a stable `<a id="short-slug"></a>`; link to that id, never to the generated heading anchor |
| H3 sections | `### 1.1 Title`, no icon |
| Separators | `---` between H2 sections |
| Alerts | `[!TIP]` for current selections/decisions, `[!WARNING]` for hazards only (one per hazard) |
| Collapsibles | Only for large reference images. Summary: `<summary><b>🖼️ Show …</b> (click to expand)</summary>` |
| Footer | Previous/next cards on pages along a reading path (`PATHS` in the script, line ending in `<!-- page-footer -->`), then `<kbd>[⬆️ Back to top](#top)</kbd> <kbd>[🏠 Overview](…)</kbd>` |

Areas (top bar, docs index and section menu colour): 📖 Use (docs/manual) · 🔧 Build (docs/hardware, cad) · 💾 Firmware (firmware) · 🧭 Project (docs/design, docs/project, docs/research). Firmware and CAD READMEs follow the same layout.

### Visual elements

Pick the element that makes the content easiest to scan, not plain paragraphs by default.

| Element | Use it for |
| --- | --- |
| Alert boxes | `[!NOTE]` page status, `[!TIP]` current selection, `[!IMPORTANT]` a step the builder must not miss, `[!WARNING]` hazards |
| Tables | Pin maps, parts, comparisons, option lists, status overviews |
| Task lists (`- [ ]`) | Checklists the builder works through, such as bench checks |
| Navigation graphics | Generated by `tools/nav_graphics.py` in a light and a dark variant; show them with `<picture>` (dark `<source>`, light `<img>` with alt text). **Menu cards** link to the main paths. **Feature cards** on the README come from the `FEATURES` list in the script (title, hover text, link); `--snippets` prints their markup. A **step strip** (one linked pill per step) goes under the heading of a procedure with three or more steps in a fixed order. A **state strip** goes at the start of a behaviour with branches, waits or repetition, followed by a table of the states. Not for sections that only collect facts. Edit the lists in the script, run `python tools/nav_graphics.py --preview <file>`, check light and dark, commit script and SVGs together |
| Mermaid diagrams | Do not use: the GitHub app shows only their source. Use a table, a list or an arrow line instead |
| Code blocks | Commands, configuration, serial frames; always with a language tag |
| Images and badges | Wiring diagrams, pin views, photos; local SVG badges such as the pin labels. Hardware diagrams (supply, ground loops, signal wiring) are generated: edit `tools/diagrams.py`, run `python tools/diagrams.py`, check the SVGs in a browser, commit script and SVGs together |
| Math (` ```math ` blocks, `$`…`$` inline) | Calculations such as dividers, currents and fuse sizing; use ` ```math ` blocks, since `$$` blocks lose backslashes on GitHub; write units as `\text{ V}`, not with `\,` |
| Blockquotes | Short verbatim quotes from a source, with its source ID |

---

## Preservation and delivery

> [!IMPORTANT]
> This repository is public. Do not commit credentials, private firmware/configuration backups, identifying device logs or other private datasets. Use sanitized findings and synthetic fixtures.

Commit and push relevant, verified changes to `main` on the project remote at the end of each task, following these steps:

1. **Review:** `git status --short`, `git diff --stat`, and read `git diff` for the task's text files. For binary files (CAD, images), check only that they belong to the task.
2. **Stop and report, without committing, if:** a changed file may not belong to the task (leave it unstaged), the diff contains private data (see the box above), or `git diff --check` reports whitespace errors.
3. **Stage** the task's paths only, never `git add -A` or `git add .`.
4. **Commit:** subject of at most 72 characters in the imperative, a blank line, then what changed and why, and what was verified. English. Add the co-author line your tool requires.
5. **Sync:** `git fetch origin`. If `origin/main` has new commits, check the files they change (`git diff --stat HEAD...origin/main`). No overlap with the task's files: `git rebase origin/main`. Overlap or a rebase conflict: abort and report.
6. **Push:** `git push origin HEAD:main`, as a fast-forward.
7. **Report** the commit hash, the files committed, the push result, and anything left unstaged or unsaved.

Never force-push, reset, check out over or clean away changes, amend pushed commits, skip hooks (`--no-verify`), or use a bare `git stash` / `git stash pop` (the stash is shared with other worktrees).

Finish with a concise outcome, meaningful verification, commit/publication status and unresolved items. Include a very brief emoji summary. Keep the existing English documentation language unless the user requests otherwise; communicate with the user in their chosen language.

---

## Agent skills

### Issue tracker

GitHub Issues on MomoRC-tech/Becker-AR6201-to-OpenSoar via `gh`; the roadmap stays the single work queue. See `docs/agents/issue-tracker.md`.

### Triage labels

Default five-role vocabulary (`needs-triage`, `needs-info`, `ready-for-agent`, `ready-for-human`, `wontfix`). See `docs/agents/triage-labels.md`.

### Domain docs

Single-context; decisions live in `docs/design/architecture.md`, not `docs/adr/`. See `docs/agents/domain.md`.
