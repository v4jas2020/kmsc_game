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

Level JSON files contain equally sized rows. `#` is solid ground, `C` is a coin, `H` is a hazard, `G` is a goal and `.` is empty. The tile size is 40 virtual pixels. Progress and selected character are stored in SDL's per-user preference directory. Invalid saves revert to defaults. The five included layouts are prototype content and share an art style; they are not yet the five finished environments.

Third-party code: SDL3 (zlib license), nlohmann/json (MIT license), and stb_image (public domain/MIT, license at end of header).

## Windows test installer and updates

The **Windows installer** GitHub Actions workflow builds and tests an x64 MSI on Windows. Once the workflow succeeds, download `KMSC-Adventure-Windows-x64` from its run's **Artifacts** section, unzip it and run the MSI. The installer identifies its manufacturer as **SeaDevs** and adds a Start menu entry. The current installer is unsigned, so Windows may show an unknown-publisher warning; the manufacturer label is not a digital signature.

To check for an update, close the game and run `Check-for-updates.cmd` from the installation directory. The updater checks the latest non-prerelease GitHub Release, asks before downloading, verifies GitHub's SHA-256 digest and launches the MSI. This requires internet access; the game itself works offline. A release must have a version tag such as `v0.1.1` and an MSI asset named exactly `KMSC-Adventure-Windows-x64.msi`. Increase the CMake project version on every release and keep the WiX upgrade GUID stable so the installer can upgrade earlier versions. An Actions artifact alone is not a GitHub Release and will not be seen by the updater. Publishing a release is a separate manual step.

To build locally on Windows, install Visual Studio 2022 with the Desktop development with C++ workload, CMake and WiX Toolset 3.11 or 3.14; then run `cmake -S . -B build/windows -A x64`, `cmake --build build/windows --config Release`, `ctest --test-dir build/windows -C Release --output-on-failure`, and `cpack --config build/windows/CPackConfig.cmake -C Release -G WIX -B build/installer`. The configure step downloads SDL3 and nlohmann/json.
