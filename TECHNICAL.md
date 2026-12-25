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
- core603's `mame_romsets.py` lists `eca` in its `BOARDS` (since 2026-12-22).
- **Spotlight on fog, scroll fog, a horizon off the middle**: this game uses all
  three; the core draws them since 2026-12-22 (4).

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
- MAME shows the same fault and starts from the same 0xFF. With 0x1E120 on set
  to 0 in its `backup` file (each 8 bytes stored reversed) its attract mode comes
  too. Supermodel starts from zeros and has no such fault.
- One coin starts the select by itself, with no Start press.
- TEST menu: it opens on EXIT; SERVICE moves down (7 presses: GAME ASSIGNMENTS,
  8: COIN ASSIGNMENTS, 11: BOOKKEEPING), TEST chooses. Coin setting 27 (0x1E0127
  = 0x1B) is handled apart, wanting Start (guess: free play).

### At the wheel (`driving`, `src/game_module.h`, 2026-12-23)
- `0x1F01E0` is what the game is showing: 0x0B while driving in all four cases (from the white flash before READY
  to the hospital), 6 a case's scenes, 0x0D the score, 2 the ambulance chosen, 0x16 the ending. The attract mode
  has 0x0B too, so `game_mode` (`0x1F036C`) must be 6 (a game; the attract mode is 5). Found from 128 KB of RAM every 100
  frames of the whole game: the one word that is the same in every drive and nowhere else (but the video registers).
- Used for the pad's Start: at the wheel a press opens the pause menu at once; in the scenes a tap is
  still the cabinet's START (it winds them forward), held it is the pause menu. Seen in the window, both.

### The controls and the wheel's force (`src/controls.h`, 2026-12-23)
- The input word `0x1E0090` holds the ports inverted (IN1, port D, IN2, IN0, a byte each), `0x1E0094` what was newly
  pressed. **The lever is not where MAME has it** (its 0x40 / 0x80 of IN2): with GEAR LEVER at UP/DOWN a press of 0x10 is a
  gear up, 0x20 one down (`0x2A7F0`); at 4-SPEED the gate is Daytona's (0x50, 0x60, 0x10, 0x20 the gears 1-4,
  nothing held: neutral). Seen on the dial, both ways. The game's own words for MT: "4-speed manual transmission".
- **VIEW**: any of IN2's low four bits, newly pressed, changes to the next view (`0xBBFE0`).
- Until now the core's Daytona lever was used here: a gear held 0x10 and 0x40 or the like, so UP/DOWN heard presses
  that were not the player's. The game has its own actions now (`GameModule::actions`; the core's TECHNICAL 2s).
- **The force** (`0x23FA8`, once a frame while driving): a sum of terms (a spring growing with the speed, the front wheels,
  a crash's shake), limited to 6, 10, 14, 18, 22, 26 or 30 by STEERING REACTION 1-7 (table `0xF6958`), changing by at most 8 a
  frame, made a byte by a table (`0xF63B0`) and sent on port E: bit 6 the side (set: to the right, found against the wheel's
  place over case 1: -0.55), bits 0-5 how hard. With no force 0x00 and 0x40 take turns. Bytes from 0x80 on are not forces.
- Ours: the byte becomes the core's motor (`DriveBoard::Motor`), 30 its full strength (a choice: the real motor's is not known).
- **A crash** sets a shake in the car's state (+0x95C: 1 to 4 for two or three frames, by how hard it was). Pads rumble with it, fading over
  14 frames; the force alone does not tell a crash, a quick turn of the wheel swings it as fast.
- `siren603_headless --print-force`: a frame's byte, force and shake.

### The game's settings (`src/arcade_settings.h`, 2026-12-23)
- The EEPROM is laid out as Daytona USA 2's: "M3SEGA", a CRC-16 of bytes 12-69, the record there and again at 70.
  In RAM the same block is at `0x1E0110`. In the record (from byte 12): 11 the coin setting, 12 the country (3 export), 21 ADVERTISE
  SOUND, 22 GEAR LEVER (0 up/down, 1 4-speed), 23 GAME OVER COLOR (0 black, 1 blue, 2 green, 3 cyan, 4 red as it comes, 5 purple, 6 yellow, 7 white), 24 its LINE,
  25 its SOUND, 26 MILE/METER (1 miles), 27 SIREN VOLUME (1 MIN, 8 "7"), 28 STEERING REACTION (0 off), 29 DIFFICULTY
  (0 very easy .. 2 normal .. 4 very hard), 34 TOURNAMENT MODE.
- Found by changing each once in the TEST menu and comparing the RAM; the values from its pictures, eight presses each.
- The EEPROM's settings win over an older backup RAM's at power on (difficulty, miles and coin setting 27 so changed).
- **Coin setting 27 is free play**: "FREE PLAY" on the title, START begins the select.
- Game options has difficulty, units, gear lever, wheel force, free play (on the first time, as in Cab603) and
  the attract sound; the rest stays in the TEST menu (F2).
- **A new cabinet** (2026-12-23): its EEPROM is empty until the game writes its own settings, 1.5 s after power on
  (whole by frame 93, 30 frames' settling included), so the first start still wanted a coin and only the second had free play. Now
  `new_cabinet` (src/game_module.h) sees them written and starts the board once more with ours in; the menus take them too.
  Found with the Windows package run from a fresh folder; checked there and in the Linux package: Start alone begins the select.

## 3. Sound

### First look (2026-12-22)
The SCSPs play. The wait MAME changes (0xD239C: a queue of 32 for the sound
board, emptied by the sound interrupt) never stuck in our runs with sound: 30000
frames of attract mode in one go, and 9600 of each of the four cases (2026-12-23).

### The messages to the sound board (2026-12-23)
- `sound_queue_put` (0xD239C) takes a 32-bit word; its low three bytes go out as
  one MIDI-like message, `A0 group number` mostly. `FF` first of all (frame 63).
  Found with `M3_LOG_UART=1`, counted over the attract mode and the four cases.
- **`A0 10 nn` starts a tune**, nn 01-16 (hex; 22 tunes, 17-1F are silent, 00 too).
  There is no music board: tunes and effects both come from the SCSPs.
- When they were asked for: 09 the start screen after the coin; 08 the story
  before a case; 01 driving (all four cases); 0E and 0F the arrival and what
  follows; 03 the next scenes; 04, 0C, 15 the attract mode. The names of the
  scenes are read off the frame numbers, not watched. 04, 08 and 09 play on for
  110 s: they loop.
- Before a tune: `A0 12 00, A0 14 01, A0 14 03, A0 11 04, A0 00 02, A0 12 00`
  (guess: 11, 12, 14 stop their groups). With these after the reset the sound
  board plays any tune or effect with no main board:
  `M3_SOUND_ALONE="a0 12 00 a0 14 01 a0 14 03 a0 11 04 a0 00 02 a0 12 00|a0 10 09"
  build/siren603_headless --seconds 20 --wav F`.
- Effects are other groups (15-31): 24 04 at the coin; 31 00 and 21 04 when the
  gas chooses at the start screen; 1D 0C a short tick. `A8 70 vv` comes nearly
  every frame of a drive (guess: the engine or the siren following the car).

### The siren and the directions (`src/sound_places.h`, 2026-12-23)
- The maintainer, on the SER8: a slider for the siren alone; the voices that give directions too quiet.
- **How found**: every message the four cases send (203 of them), each played alone (`M3_SOUND_ALONE` with
  `M3_VOICE_LOG=0.1`): its sample's place in the ROM. The words by a speech recogniser, and the game's own captions agree.
- **Sirens** (group 14; the number after stops the one before): `00` the ambulance's wail and `02` its yelp, a
  sample for each side, ROM 0x190BC8-0x1D30C8, one of them always on in a drive; `04` 0x50B746-0x52998E and
  `06` 0x692556-0x6B37B2 rise and fall as sirens do too (guess: other vehicles').
- **Directions**: group 25 ("Turn right here!", "We're almost there!", "It's over if you crash again!"),
  0x48C610-0x4BEC30 and 0xA43AF8-0xA5A6C6; group 2A 00 / 01 "Next, turn right / left", 0x837F40-0x83D8FA.
  Others: 30 the patient's report, a sentence each, 1C in all; 26 the boy; 28 medical words; 29 the radio in the scenes; 2C READY and arrival; 2E people met.
- **The sample table** (sound program, from 0xCB00): 12 bytes, length (bit 31: looped), start (looped: the
  loop's), end; 0x10 in the end's top byte is the ROM's upper half. A looped sample begins at its end less its length.
- **Loudness** over the four drives, per voice: the directions 1464 (rms), the report 2254, the siren 1313 on each of two
  channels without a pause. So the directions are played 1.7 times as loud (`DIRECTIONS_GAIN`), level with the report.
- Settings, Sound: **Siren**, the core's Engine slider under another name; it starts where Effects is. All
  group 14's sirens are on it.
- **Checked** by numbers, not by ear: case 1 to frame 5000 the same to the byte until the first direction (3266), then only
  louder there; peak 13641 of 32767. Siren at 0: the sirens gone, the directions kept.

### The level against MAME (2026-12-23)
MAME's attract mode (75 s, `-wavwrite`) and ours, aligned by spectrum: at five
places from 24 to 53 s MAME is 5.7-5.9 dB lower in all, and 5.1-6.6 dB in each of
six bands from 60 Hz up. So the balance is the same and only the output's scale
differs. Past 56 s the two could not be aligned: not compared (the effects of
play neither). Ours peaks at 13797 of 32767 in 8.7 minutes: nothing clipped.

### The menus' tune and sounds (`src/menu_sound.*`, 2026-12-23)
- A second `SoundBoard` plays tune 09 in the menus, from its start each time, at
  Settings' Music; the pause menu has the effects only.
- Moving or changing a row is 1D 0C, at Settings' Effects. Choosing and Back are silent since 2026-12-25 (the maintainer: annoying; they were
  21 05 and 21 01). Checked in the window, the tune off: a recording of Down, Return, Escape, Down has sound at the two Downs only. In the game's own mix 1D 0C is 16 dB under the tune and would not be
  heard, so the effect is played once at the start (on a thread of its own),
  kept, brought to one peak (7000) and mixed over the tune.
- What the menus did comes from the core: `FrontEnd::did` (its TECHNICAL 2m4).
- Checked in the window with a scripted walk: each step's effect was found in
  `M3_AUDIO_WAV`'s recording by correlation, Play and Resume too. By numbers,
  not by ear.
- Settings' Music moves the menus' tune only: in the game tunes come with Effects.
- **31 00 is a voice, "automatic"** (the maintainer's ear): the game's word at the transmission choice, so it is wrong for choosing in the menus.
  Groups 15-24, 27, 2B, 2D, 2F and 31, numbers 00-0F, each played alone: 176 different sounds, 95 or so under 1.2 s. 27 offered to
  the maintainer, who chose 21 05 (2026-12-23; `MESSAGE` in `src/menu_sound.cpp`; found in `M3_AUDIO_WAV`'s recording where a page opens, 31 00 nowhere). 2D, 2F and 27 left out as speech by their loudness and length (a guess).

## 4. The picture (2026-12-22)

### The attract mode against MAME and Supermodel
Ours (`--gpu`), MAME 0.289 (a picture every 375 frames) and Supermodel (one a
second, 116-172 s) side by side. Our frame is about 57.524 x Supermodel's
second + 760. MAME drops tiles of the title and scrambles textures here, so
Supermodel is the reference for this game's effects.
- **Fixed in the core** (its TECHNICAL 5 "Scroll fog", "Off-centre frustums, up
  and down"): the title's fade out of white (frames 545-664), the EMERGENCY
  lettering (~7835), the logo's green background (~9216), the two faces' blue
  and red (~9561), the fogged street (~8526); the ambulance and lamps in the
  dark (~8583-8813) and the skyline (~9504) at their right height.
- **The ambulance drawn many times over** (~7860-7910) is the game's own wipe:
  Supermodel draws the same row of copies.
- The condition texts' white boxes: fixed, below.
- The frame numbers above are from before the board's timing below; the same
  scenes now come up to ~1400 frames sooner late in the attract mode.

### The still pictures, and the board's timing (`src/timing.h`, 2026-12-22)
- **What was wrong**: in the run of still pictures before the logo (then ~9943
  on, now ~8950-9160) every change showed a frame in wrong colours. The game has
  two picture buffers in character RAM (0x68000, 0x9C000). It loads the next
  picture into the one on the screen (loop at 0x9A8A0, from the program ROM,
  ~47,000 words, starting at line 405), and the palette (0x9AAB4) and the map
  (0xD0D04) that show the other buffer come a frame later. Our writes were
  free, so the load was over by line 10 of the next frame: a whole frame spoilt.
- **The tile chip is slow** (core TECHNICAL 5 "The tile generator's slow
  writes"): at its speed the load takes about two frames and the map changes
  before the picture on the screen is harmed. `tile_wait` set.
- **That alone halved the speed of the play demo.** The main loop (0xB5538) goes
  on only while the decrementer, set in the vblank interrupt from 0x1E0034, is
  not yet negative. That value is measured at power on (0xCDABC): the time from
  the vblank to the change of the Real3D's ping-pong bit. Our status register
  inverted at every read, so it came out as noise (~11 lines, about what
  the nine status reads of the interrupt, 50 us each, happened to use up).
- **The bit made as on the board** (`real3d_pingpong`; core TECHNICAL 5 "The
  Real3D's ping-pong bit"): the game now measures 277 lines (239 + 40 - 1 = 278
  expected). New 3D in 10,004 of 10,100 attract frames, against 9,050 of 9,981
  before: the attract mode had been dropping frames all along.
- Checked: 111 frames in a row of the still pictures, none in wrong colours.
  At two changes (9060, 9089) one frame has the new picture above and the old
  one below, both in right colours: the map is rewritten across the frame's
  end. **Open**: whether the board tears there too (a guess: yes).
- Supermodel's own still pictures were not caught (its clock runs differently;
  shots at 159.8 and 160.85 s come before them).

### The condition texts, and the logo's colours (2026-12-22)
- **What was wrong**: "Pale face", "Dyspnea" and the others (now frames
  ~7140-7280) stood in white boxes. Each is one flat card, 256 x 64, format 7
  (4444), its texture right (alpha 0 round the letters), its own colour solid,
  with the Real3D's highlight on. Our highlight raised the alpha of the whole
  card. "Condition stable" is the one with smooth shading, so its highlight
  was small and it had no box. Fixed in the core (its TECHNICAL 5c "The
  highlight on a clear texture"), core e9f32d7.
- Checked: 80 attract pictures (every 120 frames to 9600), old shader against
  new on the old core: byte-equal, none being of the texts; the texts at
  7140-7280 without boxes.
- **The tile layers' colour offsets** came with the same bump (core TECHNICAL 5).
  The game leaves +0x10 on layers 2 and 3 all through the logo's screen, so
  the logo is paler than we drew it: its green panel is now 205938, as
  Supermodel's, where it was 003918. Both pairs go to ~0x58-0x5D for
  a moment as scenes change (1200, 4680), and whiten the words; Supermodel
  has the same rule, those frames not compared with its picture.

### The first case against Supermodel (2026-12-22)
- Same presses (`RACE`, gas from 2750), a picture every 60 frames, 600-4560, in
  both (Supermodel through `vpad.py --fps 57.524`). Ours runs ~10 frames ahead
  in the opening scenes, ~35 once driving. The drives stay alike to the end,
  wall touches included; the patient's pictures and words then differ.
- **Fixed in the core** (its TECHNICAL 5 "Translucency layers: layer 0's
  glass"): the car's far windows, murky through the near ones (1285-1335,
  1540-1550). Old against new, 85 pictures of 1200-4560: 16 the same, the
  largest changes there (6%); the ambulance's shadow at 2760 is one even tone.
- **Not faults**: the arrows by the road (~4260 on) pulse yellow to red, the
  turn sign blinks: a single pair of pictures can show either.

### The whole first case against Supermodel (2026-12-22)
- Supermodel driven along our line (below), pictures paired by **place**, not by
  time: 1374 m to 131 m of the way, every ~35 m, in two drives. Buildings, light,
  signs and colours alike; traffic, walkers and the patient's state differ.
- **Fixed in the core** (its TECHNICAL 5 "The translator map's colours"): walls,
  pillars and the railway bridge in shade were black (4967, 5026, 5778).
- **Fixed in the core** ("The tile layers' colour offsets"): the screen at the
  patient's loss goes red, then red to black; ours faded in blue (7780-7834 with
  the gas alone).
- Game Over's map and the rankings look alike (not compared to the pixel).
- **Not seen in Supermodel then**: the arrival, the score and the second case. Its
  traffic does not repeat ours: hit at ~1040 m and ~228 m in every drive, and the
  patient is lost at 117-205 m. (Both seen since: the health held, "The second
  case driven".)
- Small, open: far left of 5026 a car park's fence is dotted in ours, even in
  Supermodel's.

### Solid texels under glass: no change here (2026-12-23)
- The core draws a cut-out card's solid texels before any glass's depth since 173904d (its
  TECHNICAL 5, from Get Bass). It touches the car windows' rule, so old against new:
  1200-4560 every 40 frames and 1285-1335, 1540-1550 (94 pictures, the RAM at the end), and
  59 saved scenes of the four cases: all the same to the byte. No picture tried has such a card
  hidden by glass; the pass is on (Cab603's races change by up to 0.08%).

### A drive found and driven (`src/drive.h`, 2026-12-22)
- `--find-drive` forks the running board every 40 frames, tries up to 15 wheel and
  pedal positions 100 frames ahead (three copies at once; score: metres left,
  damage, speed) and keeps the best: the first case with no damage, arrival at
  7602, health 16.6, 5229 points. ~2.5 minutes; the same presses each time.
- `--record-line` writes the car's place, heading, speed and wheel each frame;
  `--drive` follows it: the recorded wheel + 200 x heading error (radians) + 0.5 x
  sideways error (0.1 m). Started 25 frames late: arrival at 7671, at most 3.0 m
  off. Stronger corrections swing the wheel and lose speed (tried: 300-1200).
- The same in Supermodel: `tools/dev/sm_drive.py`, 0.1-0.3 m off until a crash.
  Presses alone, with no correction, part at the second bend (~1905 m).
- The car's addresses: `tools/dev/program_map.csv`. Found from RAM at nine frames
  against the numbers on the screen.

### The health and the way to the hospital, in the program (2026-12-23)
- The health counter is `0x2AD140`; the one read before, `0x2AC120`, is a copy
  three frames late (the state's 0x1000 bytes are copied down three times, one a
  frame), so writing it did nothing. One less each frame. A crash lowers a ceiling
  (`0x2AD174`, a float) and the counter runs down to it, two a frame. Held by
  writing both: Supermodel's patient then survives its traffic (`--hold-health`).
- Full health `0x1F0210`: 5760 frames in the first case, 4440 in the second.
- The metres shown are worked out at `0x74700`: a length for each case
  (`0x13127C`: 2499, 1934, 2283, 3384 m) less the way done. The word used before
  (`0x3B44C8`) is in an object made anew for each case, and read 0 in the second.
  Found with `M3_RAM_WATCH` and `fn.py`; the sum agrees with four pictures.

### The second case driven (2026-12-23)
- Driving begins at ~10190 after the first case's line (arrival 7602, score to
  ~8300, scenes 8450-10100); the gas from 10150. The third's begins at ~16400.
- The search with 100 frames' look-ahead took no damage but ran out of time 28 m
  short (it brakes hard at 11270, 12390, 13950); with `--look-ahead 160` from 11230
  500 frames faster, with some crashes; the last 300 frames again with 90. Arrival
  at 14091, health 2.8, 3253 points, total 8482.
- The driver's "arrived" means 3 m left, not the game's arrival: with health 0.7
  there the patient was lost at the gate. Look at the pictures after it.
- `--break` and `--watch` run the interpreter: far too slow deep into a game.
- **Against Supermodel** (`sm_drive.py` over both cases, 128 pairs from 229 m of
  the first case): arrival, score, the title and scenes, and the second drive to
  12 m of the hospital. Buildings, light, signs and texts alike. The bend arrows
  cycle red to yellow in both, not in step. The second arrival's scenes and the
  third case not compared.

### The patient's picture too dark (2026-12-23)
- The patient in the corner was plain tan where Supermodel's skin is nearly white,
  in both cases: that viewport has sun 1.0 and ambient 0.6, and our light was
  capped at 1. Now `Real3D::light_past_white` (core TECHNICAL 5 "A Step 2.x
  game's light past white"), set in `src/timing.h`. Also right by it: the doctor's
  white coat and the yellow road lines in the arrival, the glare on leaving the
  garage (10854).
- Of the 128 pairs 65 nearer to Supermodel's, 17 farther: the two most (8068,
  8127) are scenes a few frames apart, seen to be alike. Exact over 3600 frames.

### The third case driven (2026-12-23)
- Driving begins at ~16390 after the second case's line, full health 4800. Our
  search cannot win it: lost 290 m short (a crash at ~18800 costs ~700 frames).
  Tried from before the crash: a look-ahead of 100 (lost 522 m short); a crash
  counted by the health ceiling, which it sets at once while the counter runs
  down to it two a frame (534 m short: it brakes to a stand); speed valued at
  1.5 m a km/h, not 0.3 (given up at 1470 m). None kept; the scoring is as it was.
- So `--hold-health N`: from frame N the patient is never let below a fifth, as
  `sm_drive.py` does in Supermodel; for comparing pictures only. It ends for good
  3 m from the hospital: the score counts the health down, and climbed without
  end while it was held. Presses found with it need it again, with the same N.
- Arrival (3 m left) at 21708, 5267 points, total 13749; the fourth case's
  scenes from ~22700, its READY at ~25150. The driver prints metres, health and
  speed every 200 frames.
- **Against Supermodel** (two runs, 200 pairs: from the second case's end to
  the fourth's start): the fire's scenes, the drive, the arrival, the score and
  the plane's scenes alike by eye; no fault found in the game's picture. The
  scenes after the arrival are 2-3 s apart (our car was slow at the gate).
- Open: our frame 21809, 1 m from the hospital with the car against the
  gatepost, has black for ground ("The gatepost" below).

### The lamps' light on the road: the tool's bloom (2026-12-23)
- The yellow pools under the street lamps were burnt out to white in our pictures,
  even yellow in Supermodel's. It was `siren603_headless`: bloom was **on** by
  default there until core603 c3be3af (2026-12-25; now off, `--bloom` asks for it), off in the window. Without it the pool's
  middle at 16973 is 227 232 185 against 233 237 195, the road's mean difference
  28, not 58. `sm_pairs.sh` passes `--no-bloom`, no longer needed.
- Ruled out on the way: light past white, the spotlight, stacked cards (one card,
  tex0 0xE912C, at most 14/15 opaque), a node's fade by distance (all 1 there),
  microtextures (none in the scene). Earlier pairs were made with bloom on.

### The fourth case driven, and the ending (2026-12-23)
- Driving begins at 25160, full health 6120. With `--look-ahead 160` and the
  patient held (`--hold-health 16390,25160`: a start frame for each case, each
  hold ending at its arrival) the search arrives at 31562. Last case 8188
  points, total 21937. Then the plane's scenes, "3 months later" (~33150), the
  ceremony, the thanks (~36200), Game Over (~36750), name entry (37500-39650, no
  name given) and the ranking: the whole game runs to its end.
- **Against Supermodel** (281 pairs, from the fourth case's scenes to the
  ranking): alike by eye but for the two faults below (the second since fixed). The scenes are ~1-2 s apart
  before the drive, about one after it. Game Over's picture differs: two of the
  game's own; what chooses it is not known.
- Its shots were at 26000 + 60n, 20 frames off the log's places; ours were
  worked out between two of them. `--shots` must be multiples of 60, and
  `sm_pairs.sh` now says so when no picture fits.

### The road under the car missing: the bridge (2026-12-23)
- Our frames 27601-27665 (2261-2232 m: a jump over an opened bridge): black where
  Supermodel has the far half's asphalt. **Fixed**: `Real3D::graded_contour` (core
  TECHNICAL 5 "Contour and the graded format"), set in `src/timing.h`.
- The road **was** in the display list (an earlier note here said not): `M3_PICK` on the
  black shows texture `0ed204`, format 7 with contour, before the black end wall. Its
  alpha is 14 of 15 at most, and the contour test kept only 15. The near half has the
  same texture blended, so it was seen.
- **Not the line-of-sight results**: the vblank reads all nine status registers into
  `0x1E0600` (`0xCDA30`), but nothing was seen reading 20-32 back: no access in 5000
  frames (`M3_RAM_WATCH`), and only `0xCAE60` (1 / register 32) names them, with no
  caller found. Two drives of 27638 frames with different values end with the same RAM but
  for those 16 bytes, and the same picture.
- **Not the car**: over the jump its height agrees with Supermodel's to ~0.1 m.

- Of 349 pictures of the whole game (1200-36000, every 100) three change: this one and
  24000 and 24900, where a soldier's light stick now shows in his hand (it was missing;
  not compared, Supermodel's pictures there are of other moments).

### Open, small: the gatepost at the third case's end (2026-12-23)
- Our frames 21780-21840, 1 m from the hospital: black ground, and not a drawing fault.
  The car stops against the post at 21742 and sinks, height -0.5 to -13 (0.1 m) by
  21790, and stays there; the camera is then under the road, whose back is not drawn
  (`M3_NO_CULL` with `M3_PICK` finds the road's texture above it).
- Guess: the game's own, for a car pushed on against that post. Not seen in Supermodel,
  whose car has not stopped there (one try from the case's start was still 205 m short).

### A case started at once, for the tools (2026-12-23)
- `case_number` (`0x1F0208`) written from frame 1015 to 2600 (one coin at 700, the gas at
  1000-1010) starts that case in place of the first; its line is then driven from 2790
  (`--drive-from 2790`). The bridge comes at ~5210 and not 27600. Works in ours and
  in Supermodel; not in the tools yet (tried in scratch copies).
- Supermodel's drives failed at the start while a keyboard that also shows as a
  joystick was plugged in (it became the first pad): run it with
  `SDL_JOYSTICK_BLACKLIST_DEVICES=0xVVVV/0xPPPP` (`udevadm info -n /dev/input/js0`).

### The group photo and the name's letters too bright (2026-12-23)
- The photo (35541 on, and in name entry) and the big letters: Supermodel's are
  0.35-0.37 of our brightness. Their node's matrix shrinks them to 0.05
  (0.025 in the ending). Our core makes each normal unit length again; MAME uses it as the
  matrix leaves it, and Supermodel divides it only by a scale given in node word
  1 (when its bit 0 is set). With the sun's part x 0.05 the light is (0.5 +
  0.05 x 0.98) / 1.477 = 0.37 of ours: agrees.
- Now as Supermodel's (the maintainer's decision): `Real3D::shrunk_normals` (core TECHNICAL
  5 "A shrunk model's light"), set in `src/timing.h`. Of the 281 pairs 206 are
  unchanged, 65 nearer, 9 farther (one by much, 35541: Supermodel's is in a white
  flash there). Cases 1-3 not compared again. No picture of a real cabinet was compared.

### Live shadows (`src/shadows.h`, 2026-12-23)
- **The game's own shadows.** The ambulance's is a model of its own (node `0x04035C`, word
  address), its up axis sheared onto the road along the sun: undone, it gives the
  viewport's sun to three places. It is there only when the ambulance is drawn from
  outside (VIEW, the attract mode, scenes), and not where a wet floor mirrors it (the whole
  fourth case, the rankings): no live one there either. A traffic car has one flat see-through quad at its foot, in the body's own model or in its
  group, with one of two textures (words `0x0012012D`, `0x001E00A9`).
- **A mistake on the way**: the first model of a car's two-entry list (17-21 wide, 2 high,
  no depth) was taken for its shadow by its few polygons. It is its lamps. Look at
  a model's size before naming it.
- **The rule**: what the game puts a shadow under casts its own shape instead, to 90 m; its quad, or the
  ambulance's model, is made of no size. Further off the game's stay. So no list of
  vehicles is kept, and what the game leaves unshaded (some buses, walkers, lamp posts) stays so.
- **The sun** is that of the viewport the game's shadows are in: 45 degrees up in case 1, straight above in
  case 3, 45 in case 4. How dark: the sun's share of a level road's light, and a fifth more (by
  day as dark as the game's, by eye).
- The world's unit is 0.1 m: the core's lengths needed a scale (`SceneShadow::unit`, core TECHNICAL 5k).
- **Setting**: Light and shadow, Car shadows: Arcade (the default), Live, Live, high; Quality's High and Highest
  turn it on. `car_shadows` in `settings.ini`; `--live-shadows 1|2` in the headless tool, with `--from-3d` too.
- A paler patch in the ambulance's shadow (10800) is light through the cab's windows: glass casts nothing.
- **Checked**: off, 47 saved scenes of all four cases the same to the byte; on, looked at beside the game's own in
  cases 1-4, inside and outside: same place, same direction. 60 pictures in a row (4480-4540): the shadows' area
  moves by at most 0.5% of the picture from one to the next. In the window: the row, the Quality levels, the attract mode.
  Cab603's seven races pass; its live shadows the same to the byte. Not seen: smooth motion with them on, by eye; the SER8.
- **Its cost, open**: at 1920x1080 on the HD 620 5-12 ms of GPU time (24-26 to 35-38 at 3400, 44-51 to 51-56 at
  27000; runs differ by up to 7). Not the filter nor the cars: with `M3_SHADOW_STRENGTH=0`, where each pixel leaves
  `sun_shadow` at its first line, it is the same, and the map is 0.15 ms (0.7 at high). So it is the larger
  shader itself (a guess: the driver compiles it for fewer pixels at once). One for the core: a
  pipeline without `SHADOW` for viewports and polygons that take none.

### A part of the live shadow missing (2026-12-23)
- The maintainer, on the README's picture of the arrival (frame 7752): a bite out of the ambulance's live shadow. Only what the eye sees of a vehicle cast:
  from low behind, no roof. Fixed in the core (`SceneExtras::keep_hidden`, its TECHNICAL 5k "The sides the eye does not see"); `src/shadows.h` asks for it at Live.
- Measured there and at 3990 and 5881: the ambulance's own shape slid along the sun against the game's shadow model: their edges within 0.4 m of each other, along
  and across. The live one still looks a little narrower: the game's is a plain slab, the ambulance's roof is rounded.
- Checked: Car shadows at Arcade, those three frames the same to the byte; 13 pictures of scenes and two cases before and after, the saves the same.
  An in-between picture of smooth motion (3650) has the whole shadow; the window at 1280x720 on the laptop, 98.4% of arcade speed over 3700 frames. The core's bump (ab80b2e)
  brings Reel603's shadow work too: a shader without shadows for what can take none, meant for the cost noted above (not measured here again).

### Cars in the air (2026-12-23)
- The maintainer: cars flying over the bridge towards you have solid, full-size shadows on the road. Found at the second case's
  opened bridge (frame ~4040 when the case is started at once): police cars leap it, up to 3.7 m over the ramp.
- **A second shadow**: besides the see-through quad at its foot, such a car has a placed node of its own with one quad of
  1.9 x 4.9 m, black, solid, untextured (flags `0A001000`), laid on the ground right below it however high it is; on the road the car hides
  it. Live shadows did not know it, so it stayed in both settings.
- **With live shadows** it is taken out, and the two heights give how high the car is (0.4 m apart: on the road): its own shape is cast, and paler
  the higher, 1 / (1 + 0.6 x metres): 0.63 left at 1 m, 0.31 at 3.7 m (`SceneShadow::Foot::pale`, core TECHNICAL 5k). It casts
  to 125 m, not 90, so its shadow fades in. The paleness is by eye: the sun's own soft edge at 4 m is only a few cm.
- **Car shadows at Arcade** keeps the game's black quad, as the arcade drew it.
- Checked: pictures 4040-4070 before and after; six pictures of case 1 with live shadows and nine with the arcade's the same to the byte.

### Smooth motion's faults (2026-12-23)
- The maintainer, on the laptop: the ambulance's shadow moves about in the outside view; the boy's head moves about in
  the car before the first crash. Both only in the window's in-between pictures: our comparisons had
  smooth motion off. **Look with `M3_SMOOTH_T=0.5` too.**
- Fixed in the core (4eb7e69, its TECHNICAL 5b, five "Smoothing" notes): the shadow's matrix is flat
  (node `0x040366`); the head is another model on another node each picture (`0x04855C`, `0x048570`...), as
  the walkers are; the heart's trace broke into dashes; the plane of the fourth case's opening (23130) jumped; and the
  core's limits were metres where our unit is 0.1 m (`units_per_metre`, set in `src/timing.h`).
- Over the whole game 116 in-between pictures: pixels like neither neighbour 1.51% to 0.57%. Open, small: a cloud
  right before the eye (23131) jumps for one picture.

### Into a game, for the tools
One coin at 700, the gas at 1000-1010 (AT), the scenes play, driving from
~2800 (`RACE` in `core603.conf`). The recompiler is exact over 3600 frames of it
(`jit_exact.sh 3600`).

### The wide picture (`src/wide.h`, 2026-12-23)

- **At the wheel each piece of the HUD has a viewport of its own** (from saved frames, `--dump-3d` and
  `--from-3d`): the patient priority 2, 333,16 145x121; the monitor priority 3, 156,16 160x48; the dial priority 3,
  373,238 130x160. Frames, figures and words are the 2D layer's, always in the same places. So fixed boxes are moved,
  not found pieces (Cab603's way): x 0-148 to the left side (health, the list of damage under it, the way to the
  hospital), x 326-496 above 146 and x 400-496 below 284 to the right (the patient, the gear and speed), with the
  patient's and the dial's viewports. The monitor, the spoken lines and the turn signs stay in the middle.
- **The dial's viewport is the sign of driving.** The attract mode's lesson has health, monitor and patient but no dial;
  it stays as it was, for its balloons point at the HUD and lie over the patient's frame (moved, it would have a hole).
- **The scenes' bars, the white flash and the fades are flat quads**, untextured, square to the eye, exactly from x 0 to
  496 at depth 1 in a whole-screen viewport; unused ones are kept behind the eye (depth -99950). `FullWidth::built`
  makes them three times as wide (enough for 32:9); at 4:3 what is added falls outside the picture. Live shadows' extras
  build on it.
- **The news line** runs the whole width (next heading). The select's title band (black, a white line under it) goes on to the side:
  a row whose first 24 pixels are one solid colour.
- **Checked**: 44 frames of case 1 and the attract mode at 496x384, and 6 with live shadows, the same to the byte as before,
  the menus' title picture too; wide, a picture every 10 frames of case 1 and of 9000 frames of attract mode, searched for
  upright seams at the old edges (six found, all scenery), and 65 frames of cases 2 to 4; 21:9 and 32:9; the window at 960x540.
- **Open, small**: things the game made only as wide as its own picture end inside a wide one: the clouds in the fourth
  case's plane scene (22850), the attract mode's two faces (8700, the sides black).

### Whole words and the news line across a wide picture (2026-12-25)

The maintainer saw the words at a case's start torn apart, and the news line ending at the arcade's sides.

- **The above layers' parts** (saved frames, each tile layer drawn alone): layer 0 the figures and all words, 2 the frames
  and "Go!", 1 the news line alone.
- **The words of the middle reach into the HUD's boxes**: at a case's start from x 50 to 483 ("Hurry to the Rendezvous
  point!"), over the first box's cut at 148. Measured in the layers of all four cases (a picture every 10 frames, 2090 at the
  wheel): a line's letters are at most 9 columns apart, the HUD's own pieces 19 or more from any word. So on each run
  of lines used in the middle, what joins it with gaps of up to 14 stays (`Wide::find_words`).
- **READY's Y lies over the patient's frame** (x 332-341, lines 86-125): its pixels stay with the word, and the frame's side
  is made good from line 79 (`take_ready`). Known by column 331, which nothing else uses ("if you crash again." ends at 327).
- **The news line's scroll**: layer 1's register goes 2 to 16 by 2 a frame, then the program moves the tiles by two columns; 0:
  no news. `NewsPlace` counts it every frame. The program writes a letter only as it comes in, so the text to the right of the
  arcade's edge does not exist yet: the newest letter is put at the wide picture's right edge instead, and what has left the
  496 columns is kept (2048) and goes on to the left. At 16:9 a letter so stands 83 columns further right than in the arcade.
- In the headless tool the kept part is only what earlier shots saw: for a whole line give shots at most 240 frames apart.
- **Checked**: 331 pictures of case 1 at 496x384 and 357 of the attract mode wide, the same to the byte as before; the starts and
  scenes of cases 1 to 4 wide, case 1 at 32:9, looked at; the window at three times the speed (pictures skipped), the line whole.

## 5. The menus in the game's look (`src/look.*`, `src/menu_font.cpp`, 2026-12-23)

Made on the player's machine by the core's logo run (its TECHNICAL 2h-2m2), from
power on with a blank EEPROM and backup RAM; 20 s on the HD 620 laptop.
`siren603_headless --arcade-pieces DIR --gpu 1280x720` and `--logo FILE` make them without a window.

### The logo: the title screen's layer 2
- The title stands still from frame ~680 to ~1140; taken at 900. The logo is alone
  on tile layer 2 (8-bit tiles) over flat white; SEGA and the year are on layer 1,
  the credits on 0. Cut: the white joined to the screen's edge taken off, the
  largest piece kept (the TM left out), a white outline 2 pixels wide.
- The layer's colour offset (+0x10, section 4 "The condition texts, and the logo's
  colours") is added, so its green is the screen's 205938.

### The letters: the BEST OFFICERS list
- The list (frames ~4690-6060) is on tile layer 2, its title on layer 3. A letter is 5 x 3
  tiles (40 x 24 pixels), a name's at map columns 46, 51 and 56, a row every 4 tiles.
  Its tile numbers: 0x7C0 + 16 n, n = 0-25 A-Z, 26-35 the digits, before
  them -11 '.', -16 '/', -17 '-'. Equal tiles within a letter are stored once, so
  a letter needs its map as well as its tiles. Other codes show other tiles (NOV).
- The names in backup RAM: 50 entries of 16 bytes, entry i's at 0xB0 + 16 i: the second
  letter, the first, two bytes, 0, the third, in ASCII ('_' shows as '-'). The
  game makes the table new at power on when it does not add up, so a changed
  save file is undone; written while it runs (we do at frame 1000) it shows.
- Ours: the last 13 entries hold all 39 characters; each is put together from the
  map and tiles once its tiles read the same in two frames. All done at 4867.
- The other lettering seen: an 8x8 ASCII font at tiles 0x00-0x7F (the check at power
  on), whole words (INSERT COIN(S), the months), the how to play texts.
- Small letters are the capitals at 0.78; the signs the game lacks are ours, in its
  colours. `font_narrow` 0.76 for rows and hints. Open, small: two names in
  Controls are still cut (WHEEL TURN FOR FULL LOCK, FORCE FEEDBACK STRENGTH).

### The title picture: frame 8550
The ambulance's jump at sunset, late in the attract mode (the maintainer's choice of eight; before it
frame 2700, on two wheels by the lake). It stands at the foot of the arcade's view; every scene
looked at has road well below that, so the view is drawn at 0.6 and cut (`title_view`, `title_size`,
`title_top`) with the ambulance between the logo and the band. Checked at 1280x720 and 800x600.
- In the drive's scenes (1200-2800) the patient's window is a viewport of its own, priority 2
  (`title_hud`); its frame is a tile layer, never in this picture.
- Not usable: ~8940-9150 (the fire, the aeroplane) are still pictures in tile layers, no 3D.

### The band: a heart monitor (`src/menu_band.cpp`)
The maintainer's idea: a beige bezel, a dark screen with a grid, two beats at the left and a flat line on to the
logo. A bright spot draws it in 4 s; what it drew fades by its colour, not its alpha, since the pieces overlap.

## 6. The packages (2026-12-23)

### The Windows build under Wine
`core/tools/build_windows.sh --package` built it with no change to our code (3.5 min on the laptop the first time).
`core/tools/dev/win_check.sh`, all parts: the five files made from the ROMs, and six pictures to frame 3600 and the EEPROM with
the interpreter, the recompiler and its kept code, the same to the byte as Linux's. From a fresh folder with only the zip:
the ROMs taken, letters, title picture and logo made, the menu and the first case drawn. Not tried on a real Windows PC.
- win_check's `window` part shows the attract mode, not a game: its RACE has a coin and no Start, and the window has free play.

### The Android app (`src/android/`)
The core's template (`core/android/`) with our part: id `org.siren603`, an empty `SirenActivity`, the name, and an icon of our own drawing
(a heart monitor's trace). `core/tools/build_android.sh --app` built it with no change to our code or the core's (2 min on the laptop
the first time): `build-android-app/siren603.apk`, 2.9 MB, debug-signed. `check_sharing.py` finds no game bytes in it.
- On the maintainer's Pixel 3 (Adreno 630, Vulkan 1.1), from a fresh install: the five files made from the zip the same (md5) as the laptop's; letters, title
  picture and logo made in a few minutes, once; title, main menu, ambulance select and the first case's scenes and drive look right, the HUD at the sides (2160x1080);
  free play from the first start.
- Speed, 4200 frames into the first case's drive: 96.4% of arcade speed the first time, 97.3% the second (board 31.7 s of 75.0; 4381 pictures, 2817 of them smooth motion's).
- HOME and back in the select: the board held and the EEPROM saved at frame 957, then on from there; the sound's stream started, paused, started (`dumpsys audio`).
- Not checked: the sound by ear, a pad, the later cases, the zip through "Choose zips...". Locked, the app waits for a surface before it takes the ROMs.
- Test: `adb push roms/eca.zip /sdcard/Android/data/org.siren603/files/roms/` (after a first start, which makes the folder), then
  `adb shell am start -n org.siren603/.SirenActivity`; `log.txt` is in `files/`.
  A scripted run: `... --es args "'--frames 4200 --press 700:start,1000-1010:gas,2750-9999:gas'"` (just these quotes; the speed is the log's last line).

### The version (`src/version.h`, `core/tools/version.cmake`)
Written at every build: `SIREN603_VERSION` (a CMake entry, or the environment: CI's tag), else `git describe --tags --always --dirty`; a leading
v dropped. `--version` prints it, the title screen and the menus' foot show it. Until the first tag it is the commit (`41fa33c`).

### Making a release (`.github/workflows/release.yml`, from Cab603's)
- A pushed `v*` tag builds Linux, Windows and Android, looks for game data in each package and publishes the three as a GitHub release.
  Run by hand (Actions > Release) it only builds; the packages stay as the run's artifacts.
- **Notes first**: `release-notes/<tag>.md` committed before the tag: a summary, then `## New`, `## Fixed`, `## Changed`, `## Known issues`
  as needed, in a player's words. The job `notes` stops a tag without them before anything is built.
- Before the tag: core603 pushed up to the commit core/ is at (CI cannot fetch it otherwise), `core/tools/dev/check_sharing.py`, `ctest`.
  Then `git tag -a v0.1.0 -m "..."`, `git push origin main`, `git push origin v0.1.0`.
- Android's key: the secrets ANDROID_KEYSTORE_BASE64, ANDROID_KEYSTORE_PASSWORD and ANDROID_KEY_ALIAS. Without them the APK has
  a debug key of that run's own, and the next release cannot install over it: set them before the first release.
- **Tried here** (2026-12-23), not on GitHub: the workflow's own steps taken out of the file and run on a fresh clone as at tag v0.1.0. Linux in the
  Ubuntu 24.04 container (tests pass, glibc 2.38), Windows with this machine's MinGW, Android debug-signed: 3.4, 3.2 and 2.8 MB, all three say 0.1.0,
  no game bytes found (the APK unpacked). A tag without notes stops. Not run: the steps that install the tools, the upload and the publishing.
- **On GitHub** (2026-12-23): `robotdevl1/Siren603`, public since that evening; a run by hand built all three (5.7 min). A `v0.*` tag is published as a pre-release.

### The README's pictures (the branch `media`, 2026-12-23)
- As Cab603's: an orphan branch `media`, never merged into `main`, linked as `https://github.com/robotdevl1/Siren603/raw/media/<file>`; captures go nowhere else.
- Made with `siren603_headless --press "$(cat ref/lines/case4.press),2900:view1" --hold-health 16390,25160 --no-bloom --wide --gpu 1280x720 --live-shadows 1`:
  view1 at 2900 is the view from behind, and the drive still arrives in all four cases. Every third frame: hero 5630-5990, crash 1440-1700, arrival 7570-7830,
  case 2 10710-10980, case 3 20100-20400, case 4 27500-27790. The GIFs by ffmpeg, 96 colours and no dither (with it over twice the size).
