# Repository work instructions

## Scope and starting point

Read README.md, the current package in docs/project/roadmap.md, and only the source/documents needed for that package. The roadmap status box names the current focus; agent instruction files (this file, CLAUDE.md, docs/agents) link to it and carry no project status, step progress or versions.

The roadmap is the single work queue. A listed package, proposed decision or recommendation is not implementation approval. For a broad request to continue, use the next package and its stated boundaries.

Standing rules:

- All work runs on `main`. Version 1 is preserved in the release `esp32-original-final` and parked work in its own release (see the roadmap); restore from a release.
- Parked work stays out of scope until the owner resumes it.
- Use the accepted housing design linked from the roadmap; reopen mechanical design only if a physical check calls for a change.
- Ask the owner for each hardware decision (part choice, circuit option, wiring choice) separately: present the options with a recommendation, then record the answer.

Read the matching guide before the first edit of its kind:

| Task | Guide |
| --- | --- |
| Docs edit: any page in docs/, a README under firmware/ or cad/ | [docs/agents/doc-style.md](docs/agents/doc-style.md) |
| Bridge firmware change | [docs/agents/firmware.md](docs/agents/firmware.md) |
| Fusion edit of the housing | [docs/agents/fusion.md](docs/agents/fusion.md) |
| Bench serial work | [MoBench-Uno manual](https://github.com/MomoRC-tech/test-equipment--arduino-uno-esp32/blob/main/docs/manual.md) (checked out beside this repository): RS-232 sources, power cuts, commands; its port 1 feeds the Zander input |
| Test phone work (adb, app tests, phone settings) | skill `momorc-android-test-phone` from `MomoRC-tech/Momos-AI-Skills-and-plugins`; test preconditions in [docs/project/aircraft-ground-test.md](docs/project/aircraft-ground-test.md#first-session) |
| Issues, triage labels, domain docs | [issue-tracker](docs/agents/issue-tracker.md), [triage-labels](docs/agents/triage-labels.md), [domain](docs/agents/domain.md) |

### One writer at a time

Several agents (Claude, ChatGPT/Codex) work on this repository. Before the first edit of a task, `git fetch origin`:

- Behind `origin/main`: fast-forward first.
- Commits or uncommitted changes that are not part of this task: stop and report.
- Untracked files under the repository-root `.codex-attachments/` are exempt from this check and from the pre-commit review; leave them untouched and unstaged. Tracked changes there follow the usual rules.

Every task ends with a push to `main` (see [Preservation and delivery](#preservation-and-delivery)), so the next agent starts from it.

---

## Evidence and engineering rules

- Evidence detail lives in docs/research/sources.md; other pages cite its source ID (for example S10).
- Base technical claims on a source; say plainly when something is an estimate or inference.
- Match radio identity and hardware/software revision before choosing wiring or serial parameters. Use installed settings, never candidate defaults.
- An analysis task stays analysis: firmware implementation, flashing, hardware changes and aircraft work each need their own approval.
- Review file-level licenses before copying code. The repository license is the owner's decision.

---

## Small increments and verification

- One question or behavior change per increment. For broad packages, choose a bounded subtask.
- Before changing logic, identify the affected requirement, expected outcome and regression check.
- Documentation-only work: check consistency, relative links/anchors, source support and whitespace; skip builds and device tests. State what was not tested.
- Simulation and static analysis are not physical acceptance.

---

<a id="preservation-and-delivery"></a>

## Preservation and delivery

> [!IMPORTANT]
> This repository is public. Do not commit credentials, private firmware/configuration backups, identifying device logs or other private datasets. Use sanitized findings and synthetic fixtures.

Commit and push relevant, verified changes to `main` on the project remote at the end of each task:

1. **Review:** `git status --short`, `git diff --stat`, and read `git diff` for the task's text files. For binary files (CAD, images), check only that they belong to the task.
2. **Stop and report, without committing, if:** a changed file may not belong to the task (leave it unstaged), the diff contains private data (see the box above), or `git diff --check` reports whitespace errors.
3. **Stage** the task's paths by name.
4. **Commit:** subject of at most 72 characters in the imperative, a blank line, then what changed and why, and what was verified. English. Add the co-author line your tool requires.
5. **Sync:** `git fetch origin`. If `origin/main` has new commits, check the files they change (`git diff --stat HEAD...origin/main`). No overlap with the task's files: `git rebase origin/main`. Overlap or a rebase conflict: abort and report.
6. **Push:** `git push origin HEAD:main`, as a fast-forward.
7. **Report** the commit hash, the files committed, the push result, and anything left unstaged or unsaved.

History only grows: new commits, fast-forward pushes. Guardrails: never force-push, reset, check out over or clean away changes, amend pushed commits, skip hooks (`--no-verify`), stage with `git add -A` / `git add .`, or use a bare `git stash` / `git stash pop` (the stash is shared with other worktrees).

Documentation stays in English; talk to the user in their chosen language.
