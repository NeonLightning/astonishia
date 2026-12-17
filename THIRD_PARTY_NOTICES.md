# Third-party software

The port uses PSPrism from [NeonLightning/rengoku](https://github.com/NeonLightning/rengoku) at revision `b75b41f485d2c12dac3ea3c94a90900852301a88`, with Astonishia-specific changes. See the [upstream notices](toolchain/psprism/THIRD_PARTY_NOTICES.md) for PSPSDK, ATRAC and other components. The upstream notices also describe alternative backends. This build uses [pspdecrypt](https://github.com/John-K/pspdecrypt) at `c156627db7634d395c380c0a9589130f603307fc`.

The portable packages include Qt 6, SDL2, SDL2_image, SDL2_ttf, FFmpeg, DejaVu, GCC, binutils and their dependencies. See `SDK-SOURCES.txt`, the individual notices in `.support/sdk/usr/share/licenses` (Linux) or `licenses/` (Windows), and `.support/DejaVu-LICENSE`. Linux uses CMake, Ninja, patchelf and the AppImage format. Windows uses MSYS2 MinGW64 with GCC 16.2 and a Qt builder. See [Windows dependencies](tools/release/windows-sources.txt). The release archives carry PSPrism and pspdecrypt source in `.support/toolchain`. Paths to PSPrism notices in a release start at `.support/toolchain/psprism`.

Astonishia Story and PSP are the property of their respective rights holders. This unofficial project has no affiliation with the original developers, publisher or Sony.
