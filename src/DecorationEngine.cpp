#include "DecorationEngine.hpp"

#include <algorithm>
#include <cmath>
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
        << "Object density: " << clampPercent(options.density) << "%\n"
        << "Effects intensity: " << clampPercent(options.effects) << "%\n"
        << "Complexity: " << clampPercent(options.complexity) << "%\n\n"
        << "This is a settings preview only. The editor layout reader and decoration generator are not implemented yet.";
    return out.str();
}

std::vector<PreviewPoint> buildDecorationPlan(
    const std::vector<PreviewPoint>& occupied,
    const Options& options
) {
    const float density = std::clamp(options.density, 0.f, 1.f);
    const float complexity = std::clamp(options.complexity, 0.f, 1.f);
    const float minimumDistance = 16.f - density * 9.f;
    const int rows = 3 + static_cast<int>(complexity * 3.f);
    const int columns = 8 + static_cast<int>(complexity * 6.f);
    const float horizontalStep = 224.f / static_cast<float>(columns - 1);
    const float verticalStep = 76.f / static_cast<float>(rows - 1);

    std::vector<PreviewPoint> suggestions;
    suggestions.reserve(static_cast<size_t>(rows * columns));

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            const PreviewPoint candidate{
                18.f + static_cast<float>(column) * horizontalStep,
                18.f + static_cast<float>(row) * verticalStep
            };

            bool hasNearbyObject = false;
            for (const auto& point : occupied) {
                const float dx = point.x - candidate.x;
                const float dy = point.y - candidate.y;
                if (std::sqrt(dx * dx + dy * dy) < minimumDistance) {
                    hasNearbyObject = true;
                    break;
                }
            }

            if (!hasNearbyObject) {
                suggestions.push_back(candidate);
            }
        }
    }

    return suggestions;
}

} // namespace iadeco
