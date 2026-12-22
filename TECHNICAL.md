# TECHNICAL.md: findings about Emergency Call Ambulance

Our own words, each with where it came from. The board's findings are the
core's (`core/docs/TECHNICAL.md`).

## 1. The board, from MAME 0.289 (`src/mame/sega/model3.cpp`; not yet checked by running it)

- Set `eca` (Export), parent, complete by itself: 37 chips. Clones `ecaj`
  (Japan), `ecau` (USA), `ecap` (location test) share its mask ROMs.
- Step 2.1, PowerPC 603 at 166 MHz, 315-5881 security (key in the table), as
  Daytona USA 2. **No music board** (its "cpu2" and "dsb" regions are empty):
  all sound is the SCSPs'. No second banked ROM window in its init, unlike
  Daytona 2's.
- Inputs as Daytona 2's: AN0 steering (0x80 centred), AN1 accelerator, AN2
  brake; IN2 0x01 VIEW, 0x40 shift up, 0x80 shift down.
- MAME marks it NOT WORKING and changes three instructions in its init: one
  for a "cabinet network error", two for a wait on a word the sound interrupt
  changes, which it says sometimes sticks. Ours should need none if the comm
  board and sound timing are right: to be found out.
- core603's `mame_romsets.py` does not list `eca` in its `BOARDS` yet:
  `tools/romsets.json` was made with this line lent to it (add it to the core
  with the next core change):
  `"eca": {"step": "2.1", "cpu_mhz": 166, "security": "315-5881", "music": None, "rombank2": False}`
- **Spotlight on fog** (0x20 bits 8-10): the core does not draw it;
  Supermodel does, for this game only (Cab603's TECHNICAL, `grep -n "only for
  ECA"`). Likely needed here.
