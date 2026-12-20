# IA-Deco — Geometry Dash 2.2091

Experimental Geode mod for **Geometry Dash 2.2091 on Android 64-bit (arm64)**.

## Current beta
- Editor shortcut uses the bundled Ozzy portrait.
- GRIEF-inspired and TIDAL WAVE-inspired preset cards use bundled reference images.
- The editor preview samples the current layout and calculates open-space decoration suggestions.
- The preview draws different schematic motifs for the two presets.
- The planner uses staggered passes and spacing checks to avoid a rigid single-grid pattern.
- GENERAR uses the same layout-aware plan as the preview and attempts to place up to 220 decorative objects.
- Original layout objects are checked for nearby overlap before placement.
- Density, effects and complexity settings are available.

## Important limitations
This is **not a real AI model** and the generated result is still a basic decoration prototype. The preview is schematic, not a complete rendered prediction of the final level. The selected object IDs and their in-game appearance still need testing on-device. Advanced backgrounds, layered structures, custom palettes, elaborate effects, progress/cancel UI and verified undo behavior are not complete. Do not describe this beta as professional or perfect decoration.

The presets are original interpretations of broad visual characteristics, not exact copies of either reference level.

## Build
- Game: Geometry Dash 2.2091.
- Platform: Android 64-bit (arm64).
- Geode SDK: 6.1.0 manifest; CI uses the Geode build action.
- Active branch: `gd-2.2091`.

## Next development steps
1. Test the Android package in Geometry Dash 2.2091.
2. Verify every decorative object ID visually and replace any unsuitable IDs.
3. Improve preview fidelity so the displayed motifs better represent generated objects.
4. Add layered background and structural decoration systems.
5. Add reliable undo/rollback, progress feedback and cancellation.
6. Test on-device before calling generation complete.
