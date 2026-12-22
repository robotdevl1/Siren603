# PROGRESS.md: features, status, decisions

## Status and next

- **2026-12-22: it boots and plays** in the window and the headless tool: the
  cabinet check answered (`src/cabinet.h`, TECHNICAL 2), the first case driven,
  game over reached, sound made. 99% of arcade speed on the HD 620.
- **Next**: why no attract mode comes (TECHNICAL 2), then the picture.

## The stages (details: the maintainer's plan)

1. **First boot**: done but for the attract mode, which does not come.
2. **Picture**: tile layers and 3D against MAME and Supermodel.
3. **Sound**: the SCSPs (this game has no music board).
4. **Controls and settings**: wheel, pedals, VIEW, shift; the game's own
   settings; the menus' look.
5. **Widescreen** with the HUD placed for it.
6. **Packages**: Linux, Windows, Android; the first release.

## Decisions

- Name: Siren603 (proposed 2026-12-22, after Cab603 and Reel603).
- Its own project on core603, not a third game inside Cab603.
- Main set: `eca` (Export).
