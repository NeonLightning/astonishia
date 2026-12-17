# Building from source

## Linux development build

Use a recent C++20 GCC toolchain, Git, Make, CMake, Ninja, rsync, pkg-config, Qt 6.5+ Widgets, OpenGL, SDL2, SDL2_image, SDL2_ttf, FFmpeg development libraries, OpenSSL, zlib and the DejaVu Sans Condensed font. CachyOS x86-64 with GCC 16 was used for testing. The offline release bundles are separate from this development workflow.

```sh
git clone --recurse-submodules https://github.com/NeonLightning/astonishia.git
cd astonishia
./scripts/build.sh "/path/to/Astonishia Story.iso"
"./build/linux/Astonishia Launcher"
```

If you cloned without submodules, run `git submodule update --init --recursive` first. Use `./scripts/prepare-linux.sh` for the launcher and tools alone. Run `./scripts/build.sh` without an argument to rebuild from the retained disc. Direct play uses `./scripts/run.sh`. See `./scripts/run.sh --help` for graphics, save paths, diagnostics and cheat options.

Edit `game/`, `launcher/` and `toolchain/psprism/`. Generated C++ files and all player data stay in `build/linux/.support/`. Never clean that whole directory to fix a CMake cache. After moving a checkout, regenerate the CMake directories `build/.work/launcher` and `build/linux/.support/game/build/linux`.

## Checks

Use `scripts/test-scale.sh title integer` with a local build and Xvfb, python-xlib, xdotool and ImageMagick. Town tests use a private `logs/town/slot1.rgs` fixture. The launcher options test exercises cheats on a disposable copy of that state. Never commit test fixtures.

## Portable packages

The packaging scripts refresh an existing clean offline SDK stage. They require prebuilt SDKs and runtime libraries. A source checkout alone does not contain these large binary dependencies.

1. Extract a pristine Linux release tarball and Windows ZIP into separate `lin/` and `win/` directories under a temporary stage. The programs must be directly inside those directories. Never use a folder where someone ran setup.
2. Build the Linux launcher as above. For the Windows launcher, configure `launcher/` in a separate CMake directory with Ninja, the toolchain in `tools/release/mingw-x86_64.cmake`, a Windows Qt 6 prefix, and matching host Qt tools. The output is `build/windows/Astonishia Launcher.exe`.
3. When runtime or compiler sources change, rebuild the corresponding native libraries in `.support/prebuilt/` and tools in `.support/bin/` for each target. Refresh `.support/toolchain/` and dependency notices. Check the Windows DLLs with MinGW objdump. Do not link a player-built game into a package.
4. Run `scripts/stage-release.sh /path/to/stage`, then `scripts/package-release.sh /path/to/stage /path/to/appimage-tools`. The tools directory needs `appimagetool` and `runtime-x86_64`. Packaging also uses GNU tar, gzip, zip, Python and rsvg-convert.
5. Inspect the three archives, validate all profiles and verify hashes in `out/`. Test each fresh install as described in [the integration guide](recomplauncher.md). Only the three portable downloads and SHA256SUMS.txt belong in a GitHub release.

No packaging script publishes anything.
