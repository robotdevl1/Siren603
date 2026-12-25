# CLAUDE.md: lasting knowledge for Siren603

A native PC port of **Emergency Call Ambulance** (Sega Model 3 Step 2.1, 1999;
MAME `eca`), built on **core603** (`core/`, a git submodule; public at
`robotdevl1/core603`). Sister project: `../Cab603` (Daytona USA 2, Scud Race
Plus), the full example of a game on the core. Begun 2026-12-22 from the
core's test app (`core/tests/app`).

Loaded on every request: keep it under ~130 lines. Area notes live in
`.claude/rules/` (loaded only with those files), procedures in
`.claude/skills/` (loaded when used). Start a session with `local/HANDOVER.md`'s
**Current stage** only (`sed -n '/^## Current stage/,/^## Done/p' local/HANDOVER.md`;
its **Hand-over** block first; `local/` is the maintainer's, not in git),
`git status`, `git log --oneline -5`. Read TECHNICAL.md and
`core/docs/TECHNICAL.md` by section (`grep -n '^##'`), never whole; the core's
rules: `core/CLAUDE.md`, `core/.claude/rules/`; how a game uses it:
`core/README.md`. Nothing important may live only in a conversation.
Local paths and folders off limits: @CLAUDE.local.md

## What may be shared, and the clean room

- **The program holds no part of any game.** The player gives their zip;
  everything else is made on their machine. Never committed: ROMs or anything
  decoded, extracted or translated from them (`roms/`, `data/`, `cache/`,
  `build*/`, `out/`, `save/`, `dist/`, `ref/`), captures, disassembly.
- **Clean room**: our own code. MAME (BSD-3) may be adapted with credit;
  Supermodel (GPL-3) read and run, never copied or translated. Other people's
  Model 3 ports or recompilations are not used at all (code, tools, docs,
  layouts, names, or running their builds). `../Cab603` and
  `../Reel603` are ours: use their code and docs freely.
- The core names no game: what is only this game's goes in `src/`, through the
  hooks. A core change is committed in core603 first (checked against Cab603:
  its tests and `tools/dev/regress.sh`), then the submodule bumped: "Keeping core603 in sync".
- Commits as `robotdevl1 <360178232+robotdevl1@users.noreply.github.com>`
  (set in this repository's git config; the machine's global one is **not** it).
  Never anything naming the maintainer. MIT, holder "robotdevl1".
- GitHub: `robotdevl1/Siren603`, **public** since 2026-12-23 (every push is seen by all); pushing and tags are the maintainer's
  call. The README's pictures: the orphan branch `media` only (TECHNICAL 6).

## Layout

| Path | What |
|---|---|
| `core/` | core603, the submodule |
| `src/game_module.*` | the game's `app::GameModule`; its rows: Car shadows, Game options |
| `src/backup.h` | a new save's coin counters cleared (TECHNICAL 2) |
| `src/controls.h` | its controls into the board's inputs; the wheel's force and a crash's rumble; `--print-force` (TECHNICAL 2) |
| `src/arcade_settings.h` | its own settings in the EEPROM: Game options (TECHNICAL 2) |
| `src/cabinet.h` | the cabinet board's answers at power on (TECHNICAL 2) |
| `src/timing.h` | the tile chip's slow writes, the Real3D's ping-pong bit, light past white, shrunk normals and graded contour, on (TECHNICAL 4) |
| `src/shadows.h` | live shadows in place of the game's own; `--live-shadows 1\|2` (TECHNICAL 4) |
| `src/wide.h` | widescreen: the HUD at the sides, the bars, fades and news line across (TECHNICAL 4) |
| `src/sound_places.h` | the sirens' and directions' places in the sample ROM: the Siren slider, the directions louder (TECHNICAL 3) |
| `src/look.*`, `src/menu_font.cpp`, `src/menu_band.cpp` | the menus' logo, title picture and colours; letters; heart monitor band (TECHNICAL 5) |
| `src/menu_sound.*` | the menus' tune and effects, on a second sound board (TECHNICAL 3) |
| `src/drive.h` | the headless tool's driver: `--find-drive`, `--record-line`, `--drive`, `--hold-health` (TECHNICAL 4) |
| `src/main.cpp`, `src/headless_main.cpp` | the window `build/siren603`, the headless tool `build/siren603_headless` |
| `tools/romsets.json` | MAME's ROM table for `eca` (facts: chip names, CRCs, sizes) |
| `tools/build_ubuntu24.sh`, `tools/package/` | the Linux package (Ubuntu 24.04 container), its start scripts, PLAY.txt and Windows' PLAY-windows.txt; as Cab603's |
| `tools/dev/program_map.csv` | the program's addresses and our notes (no code bytes) |
| `tools/dev/sm_drive.py`, `sm_pairs.sh` | a line driven in Supermodel; its pictures beside ours |
| `.claude/rules/`, `.claude/skills/` | area notes; skills `study-routine`, `mame-reference`, `check-exact`, `token-check` |
| `PROGRESS.md`, `TECHNICAL.md` | features, status, decisions; findings |
| `local/`, `CLAUDE.local.md` | the maintainer's notes: `HANDOVER.md`, `plans/` (not in git) |
| `src/version.h`, `release-notes/`, `.github/workflows/release.yml` | the version (from git) and a release (TECHNICAL 6) |
| `core603.conf` | what the core's tools read of this game |
| `src/android/` | the Android app's part: id, activity, name, icon (TECHNICAL 6); `core/tools/build_android.sh --app` |
| `ref/mame-src` | link to Cab603's MAME 0.289 source (not in git) |

## Commands

```
./build.sh                                  # unpacks roms/eca.zip into data/eca/, then builds
build/siren603_headless --frames 1800 --shot-every 300 --out out/r --save out/s --no-sound   # tile layers only; --gpu for the 3D
timeout 60 build/siren603 --save out/w --size 960x540
ctest --test-dir build                      # the core's tests
tools/build_ubuntu24.sh                     # dist/Siren603.tar.gz for other Linux machines (3 min the first time); --with-data: the ROMs' data in it, never shared
core/tools/build_windows.sh --package       # dist/Siren603-win64.zip; checked under Wine: core/tools/dev/win_check.sh [import|race|jit|kept|window]
```

## Keeping core603 in sync

(The maintainer, 2026-12-25; in full: `core/CLAUDE.md`, the section of that name.)
- **At the start of a task that changes code**: `git -C core status -sb; git -C core fetch -q; git -C core log --format='%h %s%n%b' HEAD..origin/main | grep -v '^$' | head -40`.
  Behind: bump first (`git -C core checkout main && git -C core merge --ff-only origin/main`),
  do what its `Games:` lines ask, build, run ctest and `check-exact`, commit the bump alone.
  Checks fail and it is no quick fix: go back to the old pin, say so in the hand-over, go on.
  Not for a docs-only task, not in the middle of a task, not just before a release.
- **A core change**: from `origin/main`, checked, committed and **pushed to core603 in
  the same session without asking**; then the bump here. Never leave a core commit only on this machine.
- **Pushing this repository** stays the maintainer's call, core603 always first: its pin must be on
  GitHub. `git config push.recurseSubmodules check` (set here; set it in a new clone) refuses otherwise.

## How to work

1. **One task per session**: do it, test, update the docs, commit; then the
   user can `/clear` (cheap) rather than `/compact`. **End every task with a
   hand-over**: rewrite the **Hand-over** block at the top of
   `local/HANDOVER.md`'s Current stage (date and branch, what was just done
   with its commit, **Next**: the one next task with its first commands and
   where its plan lives, what waits on the maintainer); the old block moves to
   the top of Done; the last reply says it is ready for `/clear`.
   **"continue"** after a `/clear` means: read that block (and `git status`,
   `git log -3`) and do its Next task without asking again, unless it waits
   on the maintainer.
2. **Find out, don't guess**: MAME has the hardware (skill `mame-reference`);
   Supermodel second. Guesses are written as guesses.
3. **Keep the context small**: facts from commands that print a few lines
   (counts, `head`, `tail`, `grep`), never raw dumps, long logs or listings;
   one contact sheet instead of many pictures; long runs (MAME) in the
   background.
   Every request re-reads the whole context, so also: **independent commands go
   together** in one reply (or one Bash call); find the lines with `grep -n`, then
   read that range once (about 150 lines at most); past about 120k of context, finish
   the step in hand, hand over and advise `/clear`. Usage check: skill `token-check`.
4. **Log every finding** in TECHNICAL.md, or about the board in
   `core/docs/TECHNICAL.md` (committed in the core first): what, where, how
   found, own words, each under its own `###` heading. Program facts in
   `tools/dev/program_map.csv`. PROGRESS.md when an item opens or closes;
   README when the player's view changes; this file and the rules when a
   rule, command or layout changes. Correct a wrong note at once.
5. **Test in the real program** and look at the pictures; say what was and
   was not checked. Test windows pop up on the maintainer's desktop: short
   (`timeout`), `--size 960x540`, `--unthrottled`. Never send XTest keys; a
   uinput pad may be used.
6. Architecture changes: plan first (plan mode, `local/plans/`), then build.
7. Commit after each step: one subject, plain English with specifics, the
   session's attribution lines at the end.

## Gotchas

- Development is on a low-end Intel laptop (HD 620); looks and speed are aimed
  at a Radeon 780M mini PC. Keep the laptop working.
- Python here has `python-pillow` and `python-numpy`; `magick` and ffmpeg too.

## Compact instructions

When compacting keep: the task in hand and its next step, the last finding or
failure (numbers, addresses), files changed and not yet committed, and any
decision the maintainer made. Drop tool output already written into the docs.
