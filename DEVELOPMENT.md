# Development status

## Implemented and checked here

- CMake C++20 project; SDL3 renderer and a 1280x720 letterboxed logical canvas.
- Fixed 60 Hz simulation, AABB tile collision with motion substeps, walking, sprinting, acceleration, variable jump, coyote time, and jump buffering.
- Directory-discovered character configuration, six equal-stat slots, transparent PNG idle/portrait loading with fallback, and saved selection.
- Five editable prototype JSON layouts, coins, hazards, health, score, level goals and rudimentary progression; keyboard menu, pause and completion screens.
- Versioned JSON save with temporary-file replacement and malformed-save defaults.
- Headless Linux compilation, unit test for overlap, grounding, jumping and save recovery, and a dummy-video startup smoke test.

## Remaining work

This is a prototype, not a complete implementation of the brief. The engine is not yet a full reusable module suite. Missing work includes animation and asset manifests; real character photo integration; enemies, combat, bosses, checkpoints, moving and one-way platforms, secrets, power-ups and richer level design; full menus, UI components, settings, input rebinding, mouse/controller/touch; audio, particles, camera effects, and debug overlay; level editor; comprehensive save fields and tests; Android and iOS projects and packaging; Windows packaging; graphical Linux verification; performance work and full platform testing. Current levels differ only modestly, and the initial menu starts at the latest unlocked level. Existing art is primitive placeholder geometry.

## Verification limits and known issues

The current Linux environment lacks X11/Wayland development headers, so SDL was built with the dummy/offscreen backends and the application was smoke-tested with the dummy video and software renderer. This does not verify a visible window, hardware acceleration, gameplay interaction, or any other platform. Windows, Android and iOS have not been built or tested. Windows atomic replacement falls back to deleting the old save before rename, so interruption during that fallback can lose the save. Character/level discovery currently uses desktop filesystem paths and is not suitable for mobile package assets. Character selection layout assumes six cards. Save and input behavior need more coverage. No final art or music is included.

## Windows installer work

A Windows CI job builds a release MSI, runs engine tests and a dummy-video startup check, and uploads an artifact. CPack/WiX metadata names SeaDevs as manufacturer. A manual update utility checks versioned GitHub Releases and verifies GitHub's SHA-256 digest before running the MSI. An actual GitHub Release must be published separately for this to find updates. MSI signing and real interactive install, upgrade, uninstall, update and gameplay tests remain outstanding until performed on Windows; the manufacturer name does not establish a verified publisher identity.

## Version 0.1.1 work

- Main menu refreshed with mouse and keyboard navigation. F11 and a menu option toggle fullscreen.
- Windows executable is built as a GUI application to avoid opening a console. The app and installer icon uses the supplied character photograph on white.
- Character 01 uses byte-for-byte copies of the supplied transparent PNG for its idle sprite and portrait. Existing saves preserve the selected character.
- Windows interactive install/upgrade and fullscreen still require manual testing.

## Version 0.1.2 work

- Replaced continuous ground with floating sky islands across all five prototype levels and moved coins above safe platforms.
- Added a second midair jump, reset on landing, while retaining coyote time, jump buffering, and variable jump height.
- Added physics simulations that verify each level's coins can be reached from its platform and each gap can be crossed at walking speed, plus double-jump and landing regression checks. This is not a substitute for interactive playtesting.

## Version 0.1.3 work

- Added the supplied transparent PNG, unmodified, as Character 02's portrait and idle sprite. Its gameplay statistics remain identical to the other characters.
