# IA-Deco — Geometry Dash 2.2091

Experimental Geode mod for **Geometry Dash 2.2091 on Android 64-bit (arm64)**.

## Target
- Game: Geometry Dash 2.2091 only.
- Platform: Android 64-bit (arm64).
- Active development branch: `gd-2.2091`.

## Current prototype
- Geode mod structure and C++ decoration-planning module.
- Editor button that opens/closes a compact layout mini-map.
- Read-only scan of the objects in the currently open editor layout.
- Approximate layout bounds and a simplified schematic of existing objects.
- A reusable, read-only decoration planner separated from the editor drawing code.
- Suggested open-space markers: density controls spacing, complexity controls grid detail, and effects controls marker strength.
- Two visual directions:
  - **GRIEF-inspired:** dark atmosphere, strong contrast, dense details and dramatic effects.
  - **TIDAL WAVE-inspired:** oceanic atmosphere, blue tones, broad compositions and flowing effects.
- Settings for preset, object density, effects intensity and complexity.
- Android arm64 build workflow.

The presets are original interpretations of broad visual characteristics, not exact copies of either level.

## Preview legend
- Round dots represent sampled objects already present in the layout.
- Small crosses represent possible decoration areas suggested by the planner.
- The mini-map is schematic and is not a pixel-accurate rendering of the level.

## Safety and current limitations
The current editor preview is **read-only**: it does not move, delete, or add objects to the player's level. The open-space markers are planning suggestions, not generated decoration. The **GENERAR** action, actual decoration-object placement, reliable rollback/undo, and AI-based analysis are not implemented yet. Do not treat this prototype as a finished auto-decorator.

## Development roadmap
1. Keep the Android 2.2091 arm64 build green.
2. Improve the in-game preview and make layout analysis more reliable.
3. Verify decorative object serialization, creation and undo/redo behavior against the 2.2091 SDK.
4. Implement controlled decoration placement with rollback protection.
5. Add a real GENERAR workflow with progress and cancellation.
6. Test on-device before calling any generation feature complete.
