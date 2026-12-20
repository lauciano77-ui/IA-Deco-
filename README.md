# IA-Deco — Geometry Dash 2.2091

Experimental Geode mod for **Geometry Dash 2.2091 on Android 64-bit (arm64)**.

## Target
- Game: Geometry Dash 2.2091.
- Geode SDK: latest stable SDK selected by the Android build workflow.
- Platform: Android 64-bit.
- Active development branch: `gd-2.2091`.
- This branch is the only active target for this project.

## Current prototype
- Geode mod structure and C++ decoration-engine module.
- A button on the main menu opens the IA-Deco prototype panel.
- **GRIEF-inspired:** dark atmosphere, strong contrast, dense details and dramatic effects.
- **TIDAL WAVE-inspired:** oceanic atmosphere, blue tones, broad compositions and flowing effects.
- Mod settings for preset, object density, effects intensity and complexity.
- Android arm64 build workflow.

The presets are original interpretations of broad visual characteristics, not exact copies of either level.

## Build status
The Android 64-bit workflow has completed successfully and produced a `.geode` package. Each new source change must be rebuilt and checked before its artifact is treated as current.

## Important limitations
This is still an early prototype. It does **not** yet read the selected editor layout, generate decoration objects, show a graphical preview, or provide a working GENERAR button. The current panel only displays the selected settings. The produced package is a test build, not the finished AI auto-decorator.

## Roadmap
1. Build and verify the 2.2091 Android package after every change.
2. Design the in-game style and settings interface.
3. Read the layout from the Geometry Dash editor without modifying it.
4. Generate a graphical preview of the selected layout.
5. Implement GENERAR with safe object placement.
6. Add cancel/undo support and test on Android arm64.