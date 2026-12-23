# Siren603

A native PC port of Emergency Call Ambulance (Sega Model 3, 1999), built on
[core603](https://github.com/robotdevl1/core603). **Work in
progress: it plays, but there is no release yet.**

It holds no part of the game: you need your own ROM zip, MAME's `eca.zip`, in
`roms/`. Then `./build.sh`. For another Linux machine (glibc 2.38 or newer):
`tools/build_ubuntu24.sh` (Docker or Podman) makes `dist/Siren603.tar.gz`.
How to play it: `tools/package/PLAY.txt`.

Android (early: tried on a Pixel 3, 97% of full speed in the first case): `core/tools/build_android.sh --app`
makes `build-android-app/siren603.apk` for Android 12 or newer on ARM64 with
Vulkan 1.1. You need a game pad. Install it, start it, and pick your `eca.zip`
with **Choose zips…** on the ROMs screen.

MIT (LICENSE). The ROM table in `tools/romsets.json` is from MAME 0.289
(BSD-3-Clause); the core's third-party code: `core/THIRD_PARTY.md`. Not
connected with Sega.
