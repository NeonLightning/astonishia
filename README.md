# Astonishia Story

An unofficial native PC port of **Astonishia Story for PSP** using PSPrism static recompilation. The builder translates your disc executable into native code on your computer. No PSP emulator is required.

<a href="https://recomplauncher.com/game/astonishia"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

## How to play

You need your own **US version 1.02 PSP ISO or CSO v1, ULUS10083**, an x86-64 PC with desktop OpenGL 2.1 support and at least 3 GiB of free space. The [release downloads](https://github.com/NeonLightning/astonishia/releases/latest) include the compiler and dependencies. Setup works offline.

| Download | First launch |
| --- | --- |
| Windows ZIP | Extract the entire ZIP to a short, writable path. Open `Astonishia Launcher.exe`. |
| Linux AppImage | Mark the file executable and run it. If FUSE is unavailable, run it with `--appimage-extract-and-run`. |
| Linux tar.gz | Extract the archive, including hidden files, and open `Astonishia Launcher`. |

1. Choose **Game setup → Select ISO or CSO** and select your disc image.
2. Choose **Build**. Allow several minutes for the first build. **Details** shows progress and any errors.
3. Choose **Run** or **Continue**. Press **K** to skip the logos and **Enter** to skip the opening movie.

With [RecompLauncher](https://recomplauncher.com), select your ISO or CSO in Easy Setup, wait for compilation, then choose **Play**. The packaged profile exposes graphics, audio and optional cheats. [Integration and testing details](docs/recomplauncher.md) include instructions for loading a local build for testing.

## Supported disc

| Field | Value |
| --- | --- |
| Region and revision | USA, ULUS-10083, v1.02 |
| Format | Unmodified ISO or standard CISO v1 (.cso) |
| Size | 115,539,968 bytes |
| CRC32 | `3b9b8bfa` |
| SHA-256 | `7e79576f1e6c4194cacf42ec64e629bd981113ef5c0f79b96b2a1cd03ff16543` |

The size and checksums apply to the uncompressed ISO. Setup expands a CSO locally, verifies the ISO’s SHA-256 before extraction and keeps a private ISO for play and rebuilds. Allow an extra 111 MiB of temporary space during import. You can move the original CSO after setup. RecompLauncher may omit the verified-copy badge for compressed files.

CSO v2, ZISO, CHD, patched images and other revisions are unsupported. CSO import requires a build with **Select ISO or CSO** in Game setup. Use v0.1.3 or later for CSO import.

## Launcher controls

| Action | Keyboard | Controller |
| --- | --- | --- |
| Move through menus and saves | ↑ / ↓ | D-pad or left stick |
| Adjust values or move between actions | ← / → | Left / right |
| Select, toggle or open a list | Enter | A (south) |
| Back or close the launcher | Esc | B (east) |
| Change settings tab | Page Up / Page Down | LB / RB |

In Save States, select a save to load it or move right to reach New Game, Rename, and Delete. In Settings, choose **Apply** to keep changes. Use the keyboard to type save names. The system file picker uses its own controls.

## Game controls

| PC input | Action |
| --- | --- |
| Arrow keys / WASD | D-pad / analog stick |
| K / L / J / I | Cross / Circle / Square / Triangle |
| Q / E | Left / right shoulder |
| Enter / Right Shift | Start / Select |
| Esc / controller Guide | Pause menu |
| F5 / F8 | Quick save / load |
| Alt+Enter | Toggle fullscreen |
| F11 / F12 | Cycle display scaling / filter |

SDL gamepads are supported. In **Esc → Video**, choose a filter to preview it on the paused scene. The diamond marks the active filter. Confirm to apply or go back to cancel. The standard view is 480 × 272.

**Map zoom out** in **Esc → Video** or **Launcher → Settings → Graphics** shows more terrain. Choose Off (default) or 5% to 50% in 5% steps. At 25% the map shows 600 × 340 pixels. Use Left and Right in the pause menu, then resume to see the change. Both menus share the same saved value. Small maps automatically use the largest step that fits, and larger maps restore your selection.

Fit, Integer and Stretch control how the picture fills the window.

## Saves and settings

The standalone launcher can resume the newest compatible state. Use **Save States → New Game** to boot without loading a snapshot. Back up both folders below before removing a build.

| Relative path | Contents |
| --- | --- |
| `.support/game/ms0/` | PSP memory-stick saves |
| `.support/game/states/` | Native save states, previews and backups |
| `.support/logs/` | Setup and game diagnostics |

For ZIP and tar.gz installs, look beside the launcher. AppImage data lives in `$XDG_DATA_HOME/astonishia-story` (normally `~/.local/share/astonishia-story`). RecompLauncher uses its own game data folder. Preserve in-game saves between releases because native snapshots may change format.

**Cheats can permanently change saved values.** Make a separate save before trying the optional HP, MP, Gelder, attack or inventory cheats. All six default to off.

## Development

See [building from source](docs/building.md), [release notes](CHANGELOG.md) and [contribution guidelines](CONTRIBUTING.md). Report problems with the OS, package, disc revision and relevant log lines. Remove private paths first.

## Credits and licensing

Based on [PSPrism and Rengoku](https://github.com/NeonLightning/rengoku) and [pspdecrypt](https://github.com/John-K/pspdecrypt). The optional patches use references from the [US code list](https://etherealgames.com/psp/a/astonishia-story/cwcheat-codes-us/).

Project code is [GPL-3.0-or-later](LICENSE), subject to [component licenses](THIRD_PARTY_NOTICES.md). No game code, disc files or game artwork are distributed. Your installation contains private game material after setup. Do not redistribute it. See [licensing and content boundaries](LICENSING.md).
