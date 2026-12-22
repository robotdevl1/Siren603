# TECHNICAL.md: findings about Emergency Call Ambulance

Our own words, each with where it came from. The board's findings are the
core's (`core/docs/TECHNICAL.md`).

## 1. The board, from MAME 0.289 (`src/mame/sega/model3.cpp`)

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
  changes, which it says sometimes sticks. Ours needs none so far:
  the first is answered (2), the sound wait has not stuck (3).
- core603's `mame_romsets.py` does not list `eca` in its `BOARDS` yet:
  `tools/romsets.json` was made with this line lent to it (add it to the core
  with the next core change):
  `"eca": {"step": "2.1", "cpu_mhz": 166, "security": "315-5881", "music": None, "rombank2": False}`
- **Spotlight on fog** (0x20 bits 8-10): the core does not draw it;
  Supermodel does, for this game only (Cab603's TECHNICAL, `grep -n "only for
  ECA"`). Likely needed here.

## 2. The first boot (2026-12-22)

### The program in RAM
Program ROM offset 0x480000 on is copied to RAM 0 on (found from the messages'
places in both). So MAME's three changed instructions are at RAM 0x245E4,
0xD23B4 and 0xD23D4.

### The cabinet check at power on (`src/cabinet.h`)
The game asks a board in the (moving) cabinet, which the set has no program of,
and which neither MAME nor our core models. Read with `fn.py`, checked with
`M3_IO_LOG`:
- It sends a byte on port E of the 315-5649 and reads the answer on port D.
  The input routine (0xCDC40) inverts the port into 0x1E0091 and the reader
  (0x231F4) inverts it back: the bytes compared are the port's own.
- **Cabinet check** (0x24440): 0xCC is OK; 0xCD-0xCF keep it waiting (we take
  it as "still moving", a guess); 0xE0-0xE9 go to a table of other cases
  (0x2333C, not studied). Nothing in time: "Can't Check Cabinet", and on.
- **Loop test**, shown as the network check (0x2456C): 0xF0 to 0xFF sent, one a
  frame, and each must be back at the port read after the write, in the same
  frame. A wrong one: "Cabinet Network Error !" for 3600 frames (60 s), then
  the game starts all the same.
- Ours answers at the read: 0xF0-0xFF come back, all else gets 0xCC. "Check All
  OK", and the game at frame ~570 in place of ~3900. An answer set once a
  frame is too late (0xF1 fails); the last byte, 0xFF, counts too.
- What else the game sends the cabinet in play (motion) is not studied.

### The attract mode, and a blank backup RAM (`src/backup.h`)
Until 2026-12-22 the game went from the check straight to "Please Select An
Ambulance". Cause: a new backup RAM is all 0xFF (ours and MAME's), which the
game takes for coins paid. It checks the settings and tables there and writes
them itself, but not the coin counters.
- Backup RAM offsets: 0x1E020-0x1E11F the settings (two copies, as the
  EEPROM); 0x1E120 on, counters: 0x1E141 credits (at most 9: 45 coins gave 9),
  0x1E140 stays 0xFF until cleared (guess: coins towards a credit). The credit
  check is at 0xCD128. Bookkeeping read -1 for each coin count.
- Found with the TEST menu's Bookkeeping, then its BACKUP DATA CLEAR (YES),
  after which the title, demo drive, how to play and best officers all come.
- Ours: when 0x1E140 is 0xFF, 0x1E120 to the end is set to 0 before the game
  runs. That also puts right saves made before this. Credits left at power off
  are kept (2 stayed 2).
- MAME shows the same fault and starts from the same 0xFF; its own BACKUP DATA
  CLEAR was not tried.
- One coin starts the select by itself, with no Start press.
- TEST menu: it opens on EXIT; SERVICE moves down (7 presses: GAME ASSIGNMENTS,
  8: COIN ASSIGNMENTS, 11: BOOKKEEPING), TEST chooses. Coin setting 27 (0x1E0127
  = 0x1B) is handled apart, wanting Start (guess: free play).

## 3. Sound (first look, 2026-12-22)

The SCSPs play (mean -24.6 dB, peak -8.0 dB over 73 s; not listened to). The
wait MAME changes (0xD239C: a queue of 32 for the sound board, emptied by the
sound interrupt) did not stick in runs with sound of 4200 and 4800 frames.
