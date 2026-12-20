#include "DecorationEngine.hpp"

#include <algorithm>
#include <sstream>

namespace iadeco {

PresetInfo getPresetInfo(Style style) {
    switch (style) {
        case Style::TidalWaveInspired:
            return {
                "TIDAL WAVE-inspired",
                "Oceanic atmosphere, broad compositions, blue tones and flowing water-like effects."
            };
        case Style::GriefInspired:
        default:
            return {
                "GRIEF-inspired",
                "Dark atmosphere, strong contrast, dense details and dramatic effects."
            };
    }
}

std::string makePreviewDescription(const Options& options) {
    const auto preset = getPresetInfo(options.style);
    const auto clampPercent = [](float value) {
        return static_cast<int>(std::clamp(value, 0.0f, 1.0f) * 100.0f);
    };

    std::ostringstream out;
    out << preset.name << "\n"
        << preset.description << "\n\n"
        << "Density: " << clampPercent(options.density) << "%\n"
        << "Effects: " << clampPercent(options.effects) << "%\n"
        << "Complexity: " << clampPercent(options.complexity) << "%\n\n"
        << "Preview engine: not connected to the Geometry Dash editor yet.";
    return out.str();
}

} // namespace iadeco
