---
paths:
  - "core/**"
  - "src/**"
---
# The core and this game's hooks

- The core's rule for the area first: `core/.claude/rules/` (cpu-board, video,
  sound, ui). Nothing of this game goes in `core/src/`: use a hook
  (`app::GameModule`, `BoardHooks`, `SceneExtras`, `WideLayout`,
  `ui::GameLines` / `GameRows`, `ui::ProgramText`). Examples:
  `../Cab603/src/games/cab_module.*`, `../Reel603/src/reel/`.
- A core change: made in `../core603` (`cmake -B build -DCORE_DIR=../core603`),
  checked with Cab603's tests and `tools/dev/regress.sh`, committed and pushed
  there, then the submodule here bumped (CLAUDE.md "Keeping core603 in sync"). Another session may be working there:
  `git -C ../core603 status` first. Its checks and ours take turns by
  themselves (`out/check.lock` in the game's folder): a second waits.
