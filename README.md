# Siren603

**Emergency Call Ambulance** (Sega Model 3, 1999) as a native PC program:
the arcade game's own code, recompiled on your machine, drawn by a modern
Vulkan renderer. Built on [core603](https://github.com/robotdevl1/core603),
like its sister [Cab603](https://github.com/robotdevl1/Cab603).

**It holds no part of the game.** You need your own ROMs: MAME's `eca.zip`.

- **All four cases**, from the first call to the ending and the ranking.
- **Any resolution, any shape**, up to 32:9: at the wheel the health, the
  patient and the dial move out to the sides. F9 goes back to the arcade's 4:3.
- **Smooth motion** at your monitor's refresh rate, anti-aliasing, and
  live shadows in place of the arcade's if you like. One **Quality** setting
  picks the rest for your machine.
- **A CRT look** if you want it: scanlines, or in the manner of a Trinitron or a
  JVC television, down to the arcade's own 384 lines.
- **Sound from the arcade's sound board**, run as it is, with a slider of its
  own for the sirens.
- **Pads, keyboard and wheels**: force feedback from the force the game works
  out for its cabinet, rumble in a crash, and a 4-speed gate if you have one.
- **Menus in the game's look**, made from your own ROMs the first time.
- **Free play** from the first start.

## Get playing

**1. Download** the [latest release](https://github.com/robotdevl1/Siren603/releases/latest) for your system:

| | Package | Needs |
|---|---|---|
| **Linux** | `Siren603-linux-x64.tar.gz` | glibc 2.38 or newer (Ubuntu 24.04, Fedora, Bazzite, SteamOS…), a Vulkan 1.1 driver |
| **Windows** | `Siren603-windows-x64.zip` | Windows 10 or 11, 64-bit, a Vulkan 1.1 driver |
| **Android** (early) | `Siren603-android-arm64.apk` | Android 12 or newer on ARM64 with Vulkan 1.1, a game pad |

**2. Unpack it** into a folder you can write to, and put `eca.zip` in its
`roms/` (or drop it on the window).

**3. Run** `siren603.sh` or `Siren603.exe`. The first start makes what it needs
from your zip: about 20 seconds on a slow laptop. Then choose **Play** and press 1, or Start on the pad.

For Steam, LaunchBox and the like, add the program with `--game eca --no-menu`:
straight into the game, and Esc quits. Start it once by itself first.

### Android

Install the APK (Android asks you to allow it), start it, and pick your
`eca.zip` with **Choose zips…** on the ROMs screen. The first start takes a few
minutes: keep the app open. Connect a game pad to play; the menus also take
touch. On a Pixel 3 the first case runs at 97% of full speed; newer phones
have more to spare.

## Controls

| | Keyboard | Pad |
|---|---|---|
| Steer | ← → | left stick |
| Accelerate / brake | ↑ / ↓ | RT / LT |
| Shift up / down (manual) | A / Z | RB / LB |
| Change view | V | Y |
| Start / coin | 1 / 5 | Start (tap) / Back |
| Pause menu | Esc | Start (hold; just press it while driving) |
| Widescreen · fullscreen · picture | F9 · F11 · F12 | |

All of it can be changed in the menu under **Controls**, a wheel's axes and
pedals too. **Game options** has the arcade's own settings: difficulty, metres or
feet, the gear lever, the wheel's force, free play. `PLAY.txt` in the package says more.

## Status

The whole game has been driven through by script, its pictures compared with
Supermodel's. New, and little tried by hand: real steering wheels, Windows
(tested under Wine only) and Android past the first case. `PROGRESS.md` has the details.

If something is wrong, open an issue with your system, graphics card and
settings, and a picture (F12). Please never attach ROMs, or the `data/` and
`cache/` folders: they are made from your ROMs.

## Build it yourself

```
git clone --recursive https://github.com/robotdevl1/Siren603.git && cd Siren603
./build.sh                              # with eca.zip in roms/; then build/siren603
tools/build_ubuntu24.sh                 # the Linux package (Docker or Podman)
core/tools/build_windows.sh --package   # the Windows package (MinGW-w64)
core/tools/build_android.sh --app       # the Android app (SDK, NDK, JDK 17)
```

## Credits and licence

MIT (LICENSE). The ROM table in `tools/romsets.json` is from MAME 0.289
(BSD-3-Clause); the core's third-party code: `core/THIRD_PARTY.md`.
Not affiliated with or endorsed by SEGA.
