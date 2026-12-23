<!-- Pictures and clips live on the `media` branch, so main holds no part of the game -->
<div align="center">

# Siren603

### Emergency Call Ambulance, recompiled for the modern PC

**Emergency Call Ambulance**, the 1999 Sega Model 3 arcade game, running natively at any resolution,<br>
in true widescreen, through a modern Vulkan renderer.

[![Download](https://img.shields.io/badge/download-early%20release-e8352b?style=for-the-badge&logo=github)](https://github.com/robotdevl1/Siren603/releases)
[![Cab603](https://img.shields.io/badge/sister%20project-Cab603-1d4f91?style=for-the-badge&logo=github&logoColor=white)](https://github.com/robotdevl1/Cab603)
[![Reel603](https://img.shields.io/badge/sister%20project-Reel603-1d4f91?style=for-the-badge&logo=github&logoColor=white)](https://github.com/robotdevl1/Reel603)
[![Ko-fi](https://img.shields.io/badge/support-Ko--fi-ff5e5b?style=for-the-badge&logo=kofi&logoColor=white)](https://ko-fi.com/robotdevl1)

![Linux](https://img.shields.io/badge/Linux-x64-333?logo=linux&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-10%20%2F%2011-0078d4?logo=windows&logoColor=white)
![Vulkan](https://img.shields.io/badge/Vulkan-1.1%2B-a41e22?logo=vulkan&logoColor=white)
![SDL3](https://img.shields.io/badge/SDL-3-1d4f91)
![License](https://img.shields.io/badge/license-MIT-3da639)

<img src="https://github.com/robotdevl1/Siren603/raw/media/hero-case1.gif" alt="The ambulance slides through a junction and between two trucks on the way to the hospital" width="820">

</div>

> [!WARNING]
> **This is an early release. Expect bugs.** The whole game can be played, but few people have tried it yet, and things may change between versions. [Reports are very welcome](https://github.com/robotdevl1/Siren603/issues).

---

## Not an emulator

Siren603 **recompiles** the arcade game's PowerPC program into native code on
your machine, and runs it inside a model of the Model 3 board written from
scratch. What was compiled is kept, so later starts have it ready. The
picture comes from a new Vulkan renderer, not a copy of the Real3D chip. You
get the arcade's own traffic, physics and sound, drawn the way a PC game is
drawn:

<table>
<tr>
<td width="50%"><img src="https://github.com/robotdevl1/Siren603/raw/media/case2.gif" alt="Out of the parking garage into the sunset"></td>
<td width="50%"><img src="https://github.com/robotdevl1/Siren603/raw/media/case3.gif" alt="Night streets lit by lamps and shop windows"></td>
</tr>
<tr>
<td align="center"><sub><b>The second case</b>: out of the garage, into the sunset</sub></td>
<td align="center"><sub><b>The third case</b>: across town at night</sub></td>
</tr>
</table>

- 🖥️ **Any resolution, any shape.** From 4:3 up to 32:9, with the health, the patient and the dial moved out to the edges.
- ✨ **Smooth motion** at your monitor's refresh rate, MSAA, per-pixel lighting, optional bloom, ambient occlusion and HDR, and textures that no longer shimmer. The 3D's resolution (50-200%) is its own setting: the dials and menus stay sharp. One **Quality** setting, Lowest to Highest, picks the rest for your machine.
- 🚑 **Live shadows.** The ambulance and the traffic can cast shadows of their own shape, or keep the arcade's.
- 📺 **A CRT look**, if you want it: scanlines, Trinitron or JVC style, a curved screen, down to the arcade's 384 lines.
- 🔊 **The real sound hardware.** The sound board runs as it does in the arcade, and the sirens have a slider of their own.
- 🎮 **Pads, keyboard and wheels.** Force feedback comes from the force the game works out for its own cabinet, pads rumble in a crash, and a 4-speed gate works if you have one.
- 🎨 **A proper front end**, with the game's logo, letters and title picture made from your own ROM, and a heart monitor beating across it.

<p align="center">
<img src="https://github.com/robotdevl1/Siren603/raw/media/ultrawide-32x9.jpg" alt="The first case in 32:9 super-ultrawide" width="100%"><br>
<sub>32:9 with no stretching: you simply see more of the city.</sub>
</p>

## Four calls, one ambulance

<p align="center">
<img src="https://github.com/robotdevl1/Siren603/raw/media/crash.gif" width="640" alt="The truck crash that opens the first case"><br>
<sub>It starts with a truck and a car on Cermak Street.</sub>
</p>

Four cases, each with a patient in the back whose health runs down as you
drive, and faster every time you hit something. Get there, but get there
gently.

<table>
<tr>
<td width="50%"><img src="https://github.com/robotdevl1/Siren603/raw/media/case4.gif" alt="Past the burning wreckage in the last case"></td>
<td width="50%"><img src="https://github.com/robotdevl1/Siren603/raw/media/arrival.gif" alt="Arrival! The ambulance slides to a stop at the hospital"></td>
</tr>
<tr>
<td align="center"><sub><b>The last case</b> is a long one</sub></td>
<td align="center"><sub><b>Arrival!</b></sub></td>
</tr>
</table>

## Make it look your way

<table>
<tr>
<td width="50%"><img src="https://github.com/robotdevl1/Siren603/raw/media/shadows.jpg" alt="The arcade's shadow, and a live one"></td>
<td width="50%"><img src="https://github.com/robotdevl1/Siren603/raw/media/crt.jpg" alt="The Trinitron look at 4:3, the screen slightly curved"></td>
</tr>
<tr>
<td align="center"><sub><b>Car shadows</b>: the arcade's (left), or live (right)</sub></td>
<td align="center"><sub><b>CRT look</b>: Trinitron, slightly curved, at the arcade's 4:3</sub></td>
</tr>
</table>

Both are in **Settings**: Car shadows under Light and shadow, the CRT look
under CRT screen. Both are off until you choose them. The CRT look is at its
best on a 4K screen with Resolution at 384p or 240p.

---

## Get playing

**1. Bring your own ROMs.** Siren603 contains **no part of the game**. You need your own copy of MAME's set:

| Zip | What it is |
|---|---|
| `eca.zip` | **Emergency Call Ambulance (Export)** |

**2. Download it** from the [releases page](https://github.com/robotdevl1/Siren603/releases):

| | Package | Needs |
|---|---|---|
| 🐧 **Linux** | `Siren603-linux-x64.tar.gz` | glibc 2.38+ (Ubuntu 24.04, Fedora, Bazzite, SteamOS…), a Vulkan 1.1 driver |
| 🪟 **Windows** | `Siren603-windows-x64.zip` | Windows 10/11 64-bit, a Vulkan 1.1 driver |
| 🤖 **Android** (experimental) | `Siren603-android-arm64.apk` | Android 12+ on ARM64 with Vulkan 1.1, a game pad |

**3. Answer the call.** Unpack the package into a folder you can write to, put
`eca.zip` in its `roms/` (or drop it on the window), and start `siren603.sh` or
`Siren603.exe`. The first start makes the menus' logo, letters and picture from
your ROMs: about 20 seconds on a slow laptop. Choose **Play**, then press 1, or
Start on a pad. It is on free play.

<details>
<summary><b>Android</b></summary>

Install the APK (Android asks you to allow it), start it, and pick your
`eca.zip` with **Choose zips…** on the ROMs screen. The first start takes a few
minutes: keep the app open. Connect a game pad to play; the menus also take
touch. On a Pixel 3 the first case runs at 97% of full speed.

</details>

<details>
<summary><b>In LaunchBox, Steam or another front end</b></summary>

Start Siren603 once by itself, so it makes the game from your zip. Then add
the program with these parameters:

```
--game eca --no-menu
```

The game starts without the main menu, and Esc quits back to the front end.
Leave out `--no-menu` to keep the menus.

</details>

<details>
<summary><b>Or build it yourself</b></summary>

On Linux, with CMake, Ninja, a C++20 compiler, Python 3, git, SDL3, Vulkan and
`glslc` (shaderc):

```sh
git clone --recursive https://github.com/robotdevl1/Siren603
cd Siren603
mkdir -p roms && cp /path/to/eca.zip roms/
./build.sh
build/siren603                           # fullscreen; --size 1280x720 for a window

tools/build_ubuntu24.sh                  # any Linux (glibc 2.38+), in a container: dist/Siren603.tar.gz
core/tools/build_windows.sh --package    # Windows 10/11, with MinGW-w64: dist/Siren603-win64.zip
core/tools/build_android.sh --app        # Android (ARM64): build-android-app/siren603.apk
```

</details>

<table>
<tr>
<td width="50%"><img src="https://github.com/robotdevl1/Siren603/raw/media/title.jpg" alt="Siren603's title screen"></td>
<td width="50%"><img src="https://github.com/robotdevl1/Siren603/raw/media/settings.jpg" alt="Settings, in the game's own letters"></td>
</tr>
</table>

<details>
<summary><b>Controls</b></summary>

| | Keyboard | Pad |
|---|---|---|
| Steer | ← → | left stick |
| Accelerate / brake | ↑ / ↓ | RT / LT |
| Shift up / down (manual) | A / Z | RB / LB |
| Change view | V | Y |
| Start / coin | 1 / 5 | Start (tap) / Back |
| Pause menu | Esc | Start (hold; just press it while driving) |
| Widescreen · fullscreen · picture | F9 · F11 · F12 | |

You can change all of these in the menu under **Controls**, along with a
wheel's axes and pedals and the strength of the force feedback. `PLAY.txt` in
the package has more.

**Game options** has the cabinet's own settings: difficulty, metres or feet,
the gear lever, the wheel's force, free play and the attract mode's sound.

</details>

<details>
<summary><b>Status and reporting problems</b></summary>

Siren603 is still being worked on. `PROGRESS.md` has the plan and what is
still open. The whole game has been driven through by script and its pictures
compared with Supermodel's.

Some parts have not been tried on real hardware yet, and reports are
very welcome:
- **Windows:** tested under Wine, not yet on a real Windows PC.
- **Steering wheels:** the force has not been felt on a real wheel yet.
- **Android:** the first case was driven by script on a Pixel 3; nobody has played it with a pad yet.
- **HDR:** built, but not yet seen on an HDR screen.

If something looks wrong, press **F12**: the picture is saved in
`save/shots/`, ready to attach to an issue. Please never attach ROMs, or
files from `data/` or `cache/`.

</details>

---

## 💖 Support the project

Siren603 is a one-person project: reverse engineering, a recompiler and a
renderer, all to bring the Model 3 cabinets home. It is free, and it always
will be. It shares its Model 3 board,
[core603](https://github.com/robotdevl1/core603), with
[Cab603](https://github.com/robotdevl1/Cab603) (Daytona USA 2 and Scud Race
Plus) and [Reel603](https://github.com/robotdevl1/Reel603) (Sega Bass
Fishing), so what makes one better usually helps the others.

If it has put a smile on your face, you can **buy me a coffee on Ko-fi**.
Every one helps buy the hardware to test on.

<p align="center">
<a href="https://ko-fi.com/robotdevl1"><img src="https://storage.ko-fi.com/cdn/kofi2.png?v=3" alt="Buy me a coffee at ko-fi.com" height="40"></a>
</p>

Free ways to help count too: a ⭐ on the repo, or a bug report.

## Credits and legal

Siren603's own code is under the MIT licence (`LICENSE`). The ROM table in
`tools/romsets.json` is from MAME 0.289 (BSD-3-Clause); the core's third-party
code and references are listed in `core/THIRD_PARTY.md`.

The board is written from how the hardware behaves, with MAME (BSD-3-Clause;
the parts adapted are credited) and Supermodel (GPL-3; read and run for
comparison only, never copied) as references, and the game's program is
studied with our own tools.

**This project contains no part of the game.** The program reads your own
ROMs on your machine and makes everything it needs from them there,
including the translated program code. Do not share the ROMs or the files
made from them.

<sub>Emergency Call Ambulance is a trademark and copyright of SEGA. Siren603 is an
unofficial fan project, not affiliated with or endorsed by SEGA. The pictures
and clips show Siren603 running the developer's own ROMs.</sub>
