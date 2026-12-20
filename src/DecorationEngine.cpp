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
        << "Layout-aware preview: suggested decoration positions are calculated from the objects in the current editor layout.";
    return out.str();
}

std::vector<PreviewPoint> buildDecorationPlan(
    const std::vector<PreviewPoint>& occupied,
    const Options& options
) {
    const float density = std::clamp(options.density, 0.f, 1.f);
    const float complexity = std::clamp(options.complexity, 0.f, 1.f);
    const bool tidal = options.style == Style::TidalWaveInspired;

    // GRIEF favors a tighter, more regular detail grid. TIDAL WAVE uses
    // slightly wider spacing and a subtle wave-shaped planning rhythm.
    const float minimumDistance = tidal
        ? 18.f - density * 8.f
        : 16.f - density * 9.f;
    const int rows = (tidal ? 3 : 4) + static_cast<int>(complexity * 2.f);
    const int columns = (tidal ? 7 : 8) + static_cast<int>(complexity * (tidal ? 5.f : 6.f));
    // Preview coordinates use a fixed 224 x 76 logical canvas.
    // Keep every suggestion inside that canvas so marks cannot spill out
    // of the miniature preview on narrow mobile screens.
    const float horizontalStep = 204.f / static_cast<float>(columns - 1);
    const float verticalStep = 54.f / static_cast<float>(rows - 1);

    std::vector<PreviewPoint> suggestions;
    suggestions.reserve(static_cast<size_t>(rows * columns));

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            const float waveOffset = tidal
                ? std::sin(static_cast<float>(column) * 0.72f + static_cast<float>(row) * 0.55f) * 2.8f
                : 0.f;
            const PreviewPoint candidate{
                10.f + static_cast<float>(column) * horizontalStep,
                8.f + static_cast<float>(row) * verticalStep + waveOffset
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

std::vector<PreviewMark> buildPreviewMarks(
    const std::vector<PreviewPoint>& suggestions,
    const Options& options
) {
    const float complexity = std::clamp(options.complexity, 0.f, 1.f);
    const float effects = std::clamp(options.effects, 0.f, 1.f);
    const bool tidal = options.style == Style::TidalWaveInspired;

    std::vector<PreviewMark> marks;
    marks.reserve(suggestions.size());
    for (size_t i = 0; i < suggestions.size(); ++i) {
        const float rhythm = static_cast<float>(i) * (tidal ? 0.58f : 1.17f);
        marks.push_back({
            suggestions[i],
            (tidal ? 2.4f : 2.0f) + complexity * (tidal ? 2.2f : 1.8f) + effects,
            rhythm,
            tidal
        });
    }
    return marks;
}

} // namespace iadeco
