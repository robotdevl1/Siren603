---
name: mame-reference
description: Run MAME as the reference for eca (Emergency Call Ambulance) with scripted inputs and snapshots, and compare with our board. Use when a picture, sound or behaviour must be checked against MAME.
---
# MAME as the reference

MAME 0.289 (`/usr/bin/mame`) runs at a fraction of real speed: run it **in the
background** and look at a contact sheet. It does not repeat frame for frame.
`eca` is NOT WORKING there: judge by what it shows, and write down what differs.

Used 2026-12-22 (65% of real speed on the laptop; `segabill.zip`, which MAME
wants, is in Cab603's `roms/`; without PRESS no input is made):
```
mkdir -p out && SHOT_EVERY=300 PRESS="1300-1305:IN0:Coin 1,1400-1405:IN0:1 Player Start" \
  mame eca -rompath "roms;../Cab603/roms" -video none -sound none -nothrottle -seconds_to_run 60 \
  -snapshot_directory ref/mame-snap -snapname 'eca/f%i' -cfg_directory ref/mame-cfg \
  -nvram_directory ref/mame-nv -autoboot_script core/tools/mame/shots.lua -noplugins > out/mame.log 2>&1
```
Inputs: `AN0` wheel (0x80 centre), `AN1` gas, `AN2` brake. Snapshots are numbered
by shot, not by frame. CPU trace: `core/tools/mame/trace.lua`. A linked-cabinet
setting may need SINGLE first, as Daytona 2's (Cab603's skill of this name).

**The attract mode** needs the backup RAM's counters cleared: use
`-nvram_directory ref/mame-nv-clear` (`backup` with 0x1E120 on set to 0).

**Supermodel** (better than MAME for this game's effects; read and run only): our
copy in `ref/supermodel/`, its attract mode in real time, no inputs, from there:
```
(sleep 185; pkill -INT -x supermodel) & python3 ../../core/tools/dev/vpad.py --shots $(seq -s, 116 1 172) \
  --shot-dir ../../out/sm1 -- ./supermodel ROMs/eca.zip -no-sound -no-dsb -true-hz -no-vsync
```
Its second against our frame: 160.85 s is just before our still pictures (~8940);
57.524 frames a second from there, roughly (the old "+ 760" was before `src/timing.h`). Interrupt Supermodel itself, not
`vpad.py`, or it saves no NVRAM. Ours for the same scenes: `--shot F,.. --dump-3d`
once, then `--from-3d FILE.pic` after each change to the renderer (seconds).

**A game in Supermodel**, our frames as the clock (`RACE`'s presses; ~90 s, real time):
```
(sleep 90; pkill -INT -x supermodel) & python3 ../../core/tools/dev/vpad.py --fps 57.524 \
  --press "700:coin,1000-1010:gas,2750-99999:gas" --shots $(seq -s, 600 60 4560) --shot-dir ../../out/smg \
  -- ./supermodel ROMs/eca.zip -no-sound -no-dsb -true-hz -no-vsync
```
Shots at least 58 frames apart. Ours is ~10 frames ahead in the scenes, ~35 driving.

**A drive in Supermodel, along our line** (corrects itself; pairs by place). Our lines
and presses: `ref/lines/` (`case1.line`, `.press`; not in git; made with
`--find-drive`, then `--press "$(cat ..)" --record-line`). ~165 s, real time: build
nothing meanwhile. Keep a copy of `NVRAM/eca.nv` and put it back.
```
cd ref/supermodel && python3 ../../tools/dev/sm_drive.py ../lines/case1.line ../../out/smd.log --fps 57.524 \
  --press "700:coin,1000-1010:gas" --shots $(seq -s, 3000 60 9000) --end 9030 --shot-dir ../../out/smd \
  -- ./supermodel ROMs/eca.zip -no-sound -no-dsb -true-hz -no-vsync
cd ../.. && tools/dev/sm_pairs.sh out/smd.log out/smd ref/lines/case1.press out/pairs
```
Both cases (~275 s): `../lines/case1.line,../lines/case2.line@10150 LOG --hold-health`,
shots and `--end` to 15630, pairs with `case2.press` (it holds both cases' presses).
Three cases to the fourth's start (~480 s: in the background, alone): add
`,../lines/case3.line@16390,../lines/case3.line@25500` (the last only so that the
scenes after the arrival are logged), `--end 27430`; `sm_pairs.sh .. case3.press OUT
--hold-health 16390`. All four cases to the ranking (~750 s): lines 2 and 3 as above, then
`,../lines/case4.line@25160,../lines/case4.line@90000`, `--end 43030`; `case4.press OUT
--hold-health 16390,25160`. `--shots` must be multiples of 60 (the log's frames). Our own pictures for comparing: without `--bloom` (off by default in
the headless tool since core603 c3be3af). The car swerves at once: a keyboard may show as the first
joystick (`/dev/input/js0`); see TECHNICAL 4 "A case started at once", also for a case without those before it.
