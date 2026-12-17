# Building from source

## Linux development build

Use a recent C++20 GCC toolchain, Git, Make, CMake, Ninja, rsync, pkg-config, Qt 6.5+ Widgets, OpenGL, SDL2, SDL2_image, SDL2_ttf, FFmpeg development libraries, OpenSSL, zlib and the DejaVu Sans Condensed font. CachyOS x86-64 with GCC 16 was used for testing. The offline release bundles are separate from this development workflow.

```sh
git clone --recurse-submodules https://github.com/NeonLightning/astonishia.git
cd astonishia
./scripts/build.sh "/path/to/Astonishia Story.iso"
"./build/linux/Astonishia Launcher"
```

A standard PSP CISO v1 file can also be passed to `scripts/build.sh`. To test the decoder after building the launcher, run `python3 scripts/test-cso.py "/path/to/Astonishia Story.iso"` with Python 3.11 or later.

If you cloned without submodules, run `git submodule update --init --recursive` first. Use `./scripts/prepare-linux.sh` for the launcher and tools alone. Run `./scripts/build.sh` without an argument to rebuild from the retained disc. Direct play uses `./scripts/run.sh`. See `./scripts/run.sh --help` for graphics, save paths, diagnostics and cheat options.

Edit `game/`, `launcher/` and `toolchain/psprism/`. Generated C++ files and all player data stay in `build/linux/.support/`. Never clean that whole directory to fix a CMake cache. After moving a checkout, regenerate the CMake directories `build/.work/launcher` and `build/linux/.support/game/build/linux`.

## Checks

Use `scripts/test-scale.sh title integer` with a local build and Xvfb, python-xlib, xdotool and ImageMagick. Town tests use a private `logs/town/slot1.rgs` fixture. The launcher options test exercises cheats on a disposable copy of that state. Never commit test fixtures.

## Portable packages

The packaging scripts refresh an existing clean offline SDK stage. They require prebuilt SDKs and runtime libraries. A source checkout alone does not contain these large binary dependencies.

### Windows

Use a clean stage directory. The maintainer needs an x86_64-w64-mingw32 GCC cross compiler with SDL2 headers, the matching MSYS2 MINGW64 Qt 6 development prefix and the SDL2_image, SDL2_ttf and FFmpeg 8.1 development trees. The SDK script imports only the shared dependencies listed in the script from the [pinned Windows ZIP](https://github.com/NeonLightning/crimsongem/releases/tag/v0.1.0). It verifies the archive checksum before extracting dependencies and builds the Astonishia runtime from this checkout. Players need only the resulting Astonishia ZIP and their own disc image.

```sh
scripts/windows-sdk.sh /path/to/CrimsonGemSaga-Windows-x64.zip "$dev" "$stage"
scripts/windows-stage.sh "$dev/mingw64" "$stage/win"
scripts/windows-package.sh "$stage/win" "$stage/out"
```

The development directory contains `mingw64/`, `ffmpeg-*/include`, `SDL2_image-*/x86_64-w64-mingw32/include` and `SDL2_ttf-*/x86_64-w64-mingw32/include`. The launcher calls `Build.exe` for setup. The builder invokes GCC directly. RecompLauncher uses the same builder with `--prepare` and `--play`.

### All platforms

Prepare the Windows SDK as above and unpack a clean Linux release tarball into `$stage/lin`. Build the Linux launcher as above and refresh the Linux runtime archives when their sources change. Run `scripts/stage-release.sh "$stage" "$dev/mingw64"`, then `scripts/package-release.sh "$stage" /path/to/appimage-tools` instead of the two Windows-only staging and packaging commands. Use a fresh output folder. The tools directory needs appimagetool and runtime-x86_64. Validate the archives with the [integration guide](recomplauncher.md) before publication.

No packaging script publishes anything.
