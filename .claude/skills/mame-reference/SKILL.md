---
name: mame-reference
description: Run MAME as the reference for eca (Emergency Call Ambulance) with scripted inputs and snapshots, and compare with our board. Use when a picture, sound or behaviour must be checked against MAME.
---
# MAME as the reference

MAME 0.289 (`/usr/bin/mame`) runs at a fraction of real speed: run it **in the
background** and look at a contact sheet. It does not repeat frame for frame.
`eca` is NOT WORKING there: judge by what it shows, and write down what differs.

Not tried for `eca` yet; adapted from Cab603's, correct it at the first use:
```
mkdir -p out && SHOT_EVERY=300 PRESS="1300-1305:IN0:Coin 1,1400-1405:IN0:1 Player Start" \
  mame eca -rompath roms -video none -sound none -nothrottle -seconds_to_run 60 \
  -snapshot_directory ref/mame-snap -snapname 'eca/f%i' -cfg_directory ref/mame-cfg \
  -nvram_directory ref/mame-nv -autoboot_script core/tools/mame/shots.lua -noplugins > out/mame.log 2>&1
```
Inputs: `AN0` wheel (0x80 centre), `AN1` gas, `AN2` brake. Snapshots are numbered
by shot, not by frame. CPU trace: `core/tools/mame/trace.lua`. A linked-cabinet
setting may need SINGLE first, as Daytona 2's (Cab603's skill of this name).
