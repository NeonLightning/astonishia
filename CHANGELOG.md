# Changelog

## 0.1.3

- Import standard PSP CSO v1 images offline in the launcher, source build and RecompLauncher setup on Linux and Windows.
- Verify the full US 1.02 ISO after decompression and retain it for play and rebuilds. Invalid images leave existing installations intact.

## 0.1.2

- Added optional field map zoom from 5% to 50% in the launcher and pause menu. Smaller maps limit the view automatically.
- Fixed clipped sprites and foreground tiles in the wider view and dark rectangles around chimney smoke.
- Added keyboard and controller navigation to the standalone launcher, including settings tabs and save actions.

## 0.1.1

- Reduced the Windows ZIP from 342 MiB to 150 MiB. Build.exe invokes the bundled compiler directly.
- Fixed Skip Easy Setup so the launcher uses the RecompLauncher data folder on Windows and Linux.
- Added checks for the packaged launch commands, save paths and all 40 settings choices.

## 0.1.0

- First offline x86-64 builders for Linux and Windows, supporting the US 1.02 PSP ISO.
- Added RecompLauncher Easy Setup, retained-disc rebuilds, direct play, save folders and launch settings.
- Added the standalone launcher, save browser, fullscreen pause menu and six optional cheats.
- Fixed cropped gameplay after closing the menu. Rendering stays at native PSP resolution with seven selectable filters.
- Linux and Wine have been tested. Native Windows, Proton and Steam Deck testing remain open.
