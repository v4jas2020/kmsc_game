# KMSC Adventure

A work-in-progress native C++20 platformer and small independent engine. This is an early playable prototype, not the complete game described in the project brief. See [DEVELOPMENT.md](DEVELOPMENT.md) for verified features and missing work.

## Build and run

Install a C++20 compiler, CMake 3.24+, Ninja and the SDL3 Linux development prerequisites (X11 or Wayland development libraries, plus graphics and audio development libraries). CMake downloads SDL 3.2.16 and nlohmann/json 3.12.0 at configure time. An internet connection is required for the initial build; the application itself does not connect to the network.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
./build/debug/kmsc_game
```

On a desktop system SDL must detect an X11 or Wayland backend during configuration. If it does not, install the missing development packages and reconfigure in a fresh build directory. This machine's test build used `-DSDL_UNIX_CONSOLE_BUILD=ON` and the dummy video driver; it is not a desktop build verification.

Controls: A/D or arrows to move, Space or Up to jump (press again in midair for a double jump), Shift to sprint, Escape to pause, and F11 to toggle fullscreen. In menus use the mouse or arrows and Enter; Q returns from pause to menu.

## Characters

Each directory under `assets/characters` can contain a `character.json`, `portrait.png`, and `idle.png`. Place the same transparent PNG in both paths to use a photograph for the portrait and in-game sprite; the image is aspect-fit without altering its pixels. Missing PNGs use a drawn placeholder. Restart the game after adding a character. Assets are copied next to the executable at build time, so rebuild after editing source assets. The current prototype discovers directories on desktop and does not yet support packaged mobile assets, configured sprite paths, animation sheets, or runtime asset reloading.

## Levels and saves

There are ten levels. The original first level keeps its layout and sky-island palette. Levels 2–10 use coffee and tea themes. White coffee cups turn at walls and ledges. Jump onto a cup to defeat it and bounce, or lose health on side contact.

Level JSON files contain equally sized rows. `#` is solid ground, `C` is a coffee capsule, `E` spawns a cup immediately above solid ground, `H` is a hazard, `G` is a goal and `.` is empty. The tile size is 40 virtual pixels. Progress and selected character are stored in SDL's per-user preference directory. The save file retains the original `coins` field so existing progress remains compatible.

Third-party code: SDL3 (zlib license), nlohmann/json (MIT license), and stb_image (public domain/MIT, license at end of header). The capsule sprite is an original generated image with a transparent background.

## Downloads by SeaDevs

The **Desktop release packages** workflow builds the installers and runs platform startup checks. Download the file for your platform from the tagged GitHub Release or the workflow artifacts.

| Platform | File |
| --- | --- |
| Windows x64 | `KMSC-Adventure-Windows-x64.msi` |
| Linux x86-64 | `KMSC-Adventure-Linux-x86_64.AppImage` |
| macOS 12+ with Apple silicon | `KMSC-Adventure-macOS-arm64.pkg` |
| macOS 12+ with Intel | `KMSC-Adventure-macOS-x86_64.pkg` |

On Linux, make the AppImage executable before opening it. The Mac PKG installs KMSC Adventure in Applications. Windows installers may be unsigned when a signing certificate is unavailable. The macOS packages are not notarized.

The Windows game checks for updates at launch. When you accept an update, the updater verifies its SHA-256 digest and waits for you to close the game before running the installer. To check manually, close the game and run `Check-for-updates.cmd` from the installation directory.

The release workflow publishes all four packages together when a pushed `v*` tag matches the CMake version and all package jobs pass. The Windows job uses Visual Studio 2022 and WiX 3, the Linux job uses Ubuntu 22.04 and appimagetool, and the macOS jobs use Apple's `pkgbuild`.

For signed Windows releases, configure the GitHub Actions secrets `WINDOWS_SIGNING_PFX_BASE64` and `WINDOWS_SIGNING_PFX_PASSWORD` with a trusted code-signing certificate. The workflow timestamp-signs and verifies both the executable and the MSI. Builds without the certificate remain unsigned.
