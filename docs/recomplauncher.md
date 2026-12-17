# RecompLauncher integration

The repository is `NeonLightning/astonishia`. The [profile](../recomplauncher.json) targets format 1 of the [public schema](https://recomplauncher.com/schema/recomplauncher.json). This project has no self-updater or update check.

## Local test

In RecompLauncher, enable Developer tools under Settings → Developers. Use **Add a build** on a fresh unpacked download, open its Developer tab, and run **Check**. Test Easy Setup with the ISO or CSO described in the [README](../README.md), then Play. Never submit a folder that has already processed an ISO.

For a Linux command-line check, run from the unpacked tarball folder. Substitute absolute paths.

```sh
export RECOMPLAUNCHER=1
export RECOMPLAUNCHER_DATA="/path/to/empty test folder"
"./Astonishia Launcher" --prepare "--game=/path/to/Astonishia Story.iso"
"./Astonishia Launcher" --prepare
"./Astonishia Launcher" --play --display-scale integer --filter 5 --smoothing 60
```

For the unpacked AppImage, unset `APPIMAGE`, set `APPDIR` to the absolute extraction root, and use `./AppRun`. Its embedded profile names the AppImage so RecompLauncher can redirect both commands. On Windows use `Build.exe` with the same arguments and a Windows data path.

Setup accepts ISO and CISO v1. The profile keeps the ISO dump record. The builders check the uncompressed size and SHA-256 before extraction or reuse of a completed build. It reports `wrong-input game` for an unsupported disc and prints progress during preparation. The bundled build fingerprint covers the SDK, templates, runtime archives, build tools, setup script and launcher source. An unchanged installation prints `progress 1 Already built`. Setup can rebuild from the retained ISO after an update. The completion file is written after the build finishes.

## Data paths

All paths below are relative to `RECOMPLAUNCHER_DATA`. Linux stages a writable copy of the offline build tools under `host/` so the release can remain read-only. The AppImage standalone copy routine is skipped for managed launches.

| Location | Contents |
| --- | --- |
| `.support/game/original/disc.iso` | Private retained image |
| `.support/game/disc/` | Extracted disc files |
| `.support/game/ms0/` | Memory stick, first backup entry |
| `.support/game/states/` | Snapshots and previews, second backup entry |
| `.support/game/` | In-game preferences |
| `.support/logs/` | Latest preparation and game logs |
| `.support/obj/` | Compiler cache and objects |
| `.support/complete` and `.support/build-id` | Successful build and version markers |
| `astonishia` or `astonishia.exe` | Locally compiled game |

Settings are passed as arguments. Choosing **In-game setting** omits the override. Keep the order of the two save entries stable for backups and restores.

## Release check

Run `python3 tools/check-profile.py path/to/schema.json path/to/unpacked --data path/to/test-data` with Python jsonschema installed. Use the [support checklist](https://github.com/elripalda/RecompLauncher/blob/main/docs/ADD-SUPPORT.md) before publishing.

The initial profiles passed schema validation. Fresh Linux and Windows (Wine) builds rendered gameplay. The standalone launchers opened without flags. Repeated setup used the retained disc, and the unpacked AppImage loaded a quicksave from the Linux tarball test. Disc size and CRC32 are from the project's tested US image, with a [matching public CRC32 and serial](https://gamehacking.org/game/106896). Full SHA-256 verification happens in setup. Native Windows, Steam Deck, Proton and the RecompLauncher client itself still need testing.

## Catalog and release checks

The [Astonishia Story catalog entry](https://recomplauncher.com/game/astonishia) uses the ID `astonishia`. Check the exact release filename and hash when comparing the [developer portal](https://recomplauncher.com/dev) with the public catalog. Catalog recognition and antivirus results are separate from schema validation.

Run `python3 tools/check-settings.py` to compile the game’s argument parser and exercise every option in the profile. For Skip Easy Setup, launch the selected program with no arguments and a fresh absolute `RECOMPLAUNCHER_DATA` path. The launcher should open, keep preferences and logs under that path and stay attached through play. Without managed variables, the standalone launchers continue to use the portable installation.

Windows uses `Build.exe` for both managed commands. The full Windows ZIP must stay together. Version 0.1.0 uses `Astonishia Launcher.exe` for both commands. Linux uses `Astonishia Launcher` in the tarball and `AppRun` in the extracted AppImage.

## Remaining improvements

- CHD import would let players use compressed dumps directly (medium).
- Controller remapping and documented bindings for additional pads would improve accessibility (medium).
- Rotating logs would preserve the last few runs for troubleshooting (small).
- A single documented settings file would simplify manual edits (medium).
- [Recomp Achievements](https://github.com/elripalda/RecompAchievements) would enable achievement tracking and leaderboards (large).
- A macOS port would need platform-specific packaging and testing (large).
