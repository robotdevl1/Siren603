# PROGRESS.md: features, status, decisions

## Status and next

- **2026-12-22: it boots and plays** in the window and the headless tool: the
  cabinet check answered (`src/cabinet.h`, TECHNICAL 2), the first case driven,
  game over reached, sound made. 99% of arcade speed on the HD 620.
- **2026-12-22: the attract mode comes**: a new save's coin counters are cleared
  (`src/backup.h`, TECHNICAL 2); older saves are put right too.
- **2026-12-22: fades, flashes and the spotlight's fog drawn, the horizon in its
  place** (core603; TECHNICAL 4): the attract mode matches Supermodel's but for
  the two open items there.
- **2026-12-22: the still pictures in right colours, no more dropped frames in the
  attract mode**: the tile chip's slow writes and the Real3D's ping-pong bit
  (core603, set in `src/timing.h`; TECHNICAL 4).
- **2026-12-22: no white boxes round the condition texts, the logo in its right
  colours** (TECHNICAL 4), and core603's new renderer with the bump: 3D resolution,
  ambient occlusion, HDR, the Quality setting; bloom now off by default.
- **2026-12-22: the first case against Supermodel** (to frame 4560): the car's far
  windows no longer murky through the near ones (core603; TECHNICAL 4).
- **2026-12-22: the whole first case**: found and driven by the headless tool
  itself (`--find-drive`, `--drive`), and in Supermodel along the same line. Two
  faults fixed: shaded walls and bridges were black, the lost patient's fade blue.
- **2026-12-23: the arrival, the score and the second case** found, driven and
  compared with Supermodel (128 pairs). One fault: light capped at white, so the
  patient's skin was too dark; fixed.
- **2026-12-23: the third case** driven to its arrival (the patient held alive for the
  tools: `--hold-health`) and compared with Supermodel up to the fourth's start
  (200 pairs): no fault in the game's picture. The comparing tool had bloom on; off now.
- **2026-12-23: core603's two lines merged** (core/ at 173904d, local, not pushed): this project's
  seven commits and GitHub's (Reel603's: solid texels under glass, `GameModule::bloom_by_default`,
  off unless asked; the recompiler's thread count). Nothing changes here: the first case's
  94 pictures, car windows among them, and 59 saved scenes of all four cases the same to the byte.
- **2026-12-23: the fourth case and the ending**, to the ranking: the whole game
  plays through (the patient held alive for the tools). 281 pairs against
  Supermodel, two faults (TECHNICAL 4): the road under the car missing on the fourth
  case's bridge, fixed (core603 a9e0fe2, `graded_contour`; the third case's gatepost is another matter, open, small);
  the group photo and name entry's letters too bright, fixed (core603 89db23f, `shrunk_normals`).
- **2026-12-23: live shadows** (`src/shadows.h`; core603 78edc15, `SceneShadow::unit`): the ambulance and
  the traffic cast their own shapes in place of the game's shadows. Settings' Car shadows, the arcade's by
  default; TECHNICAL 4 "Live shadows".
- **2026-12-23: a Linux package**, `tools/build_ubuntu24.sh`: `dist/Siren603.tar.gz`, for the SER8 (no game data in it;
  `--with-data` for the maintainer's own machines). Tried unpacked in a fresh folder on the laptop; not on the SER8 yet.
- **2026-12-23: smooth motion's faults** (the maintainer's laptop test): the ambulance's shadow, the boy's head,
  the heart's trace and a plane jumped about in the in-between pictures; fixed in the core (4eb7e69). TECHNICAL 4.
- **2026-12-23: the menus in the game's look**: its logo, the BEST OFFICERS letters and a title picture (the
  ambulance's jump at sunset), made from the player's ROMs at the first start (~20 s); a heart monitor
  across them, its beat moving. TECHNICAL 5.
- **2026-12-23: sound, first part**: how the program asks for its 22 tunes, the level against MAME, long runs, the menus'
  tune and sounds (TECHNICAL 3). Open: the sounds of play against MAME or Supermodel; a Music setting that works in the game.
- **2026-12-23: the maintainer's first try on the SER8** (fine at the highest settings), and what it asked for: a Siren slider, the
  directions 1.7 times as loud (TECHNICAL 3), a pad's Start opening the pause menu at once at the wheel (TECHNICAL 2),
  cars in the air with pale shadows of their own shape (TECHNICAL 4 "Cars in the air").
- **2026-12-23: controls and settings** (stage 4): the game's own controls (lever up / down or a 4-speed gate, VIEW), force feedback on
  wheels and rumble in crashes from the force the game sends its cabinet, and Game options with its own settings and free play
  (TECHNICAL 2). Open: the force by hand on a real wheel; what it sends the cabinet's other parts.
- **2026-12-23: widescreen** (stage 5): at the wheel the HUD stands at the sides, the monitor and the turn signs in the middle; the scenes'
  bars, flashes and fades reach across the picture (TECHNICAL 4 "The wide picture").
- **2026-12-25: wide, the words at a case's start stay whole and the news line runs the whole width** (TECHNICAL 4); the menus' choose and
  Back sounds removed (TECHNICAL 3).
- **2026-12-23: a Windows package** (`core/tools/build_windows.sh --package`: `dist/Siren603-win64.zip`): the same as Linux's to the byte
  under Wine (TECHNICAL 6); not on a real Windows PC yet. PLAY.txt for both as the game is today; free play from the very first start.
- **2026-12-23: an Android app** (`src/android/`, `core/tools/build_android.sh --app`): plays the first case on a Pixel 3 at 97% of arcade speed
  by a scripted run (TECHNICAL 6). Open: a pad in the hand, the sound by ear, the later cases.
- **2026-12-23: the CRT look and Settings in sections**, as Cab603 has them (core603 a8cae01, its two lines merged; the core's
  TECHNICAL 5p). All in the core; our Car shadows row now stands under Light and shadow.
- **2026-12-23: the first release, v0.1.0**, an early one (pre-release) (the repository public the same day): README with clips, `release-notes/`, the release
  workflow (TECHNICAL 6). The menus' Accept is a sound now, not the voice "automatic" (TECHNICAL 3).
- **Next**: what the first players find; making the repository public is the maintainer's call.

## The stages (details: the maintainer's plan)

1. **First boot**: done.
2. **Picture**: tile layers and 3D against MAME and Supermodel.
3. **Sound**: the SCSPs (this game has no music board).
4. **Controls and settings**: wheel, pedals, VIEW, shift; the game's own
   settings; the menus' look.
5. **Widescreen** with the HUD placed for it: done.
6. **Packages**: Linux, Windows, Android; the first release.

## Decisions

- Name: Siren603 (proposed 2026-12-22, after Cab603 and Reel603).
- Its own project on core603, not a third game inside Cab603.
- Main set: `eca` (Export).
