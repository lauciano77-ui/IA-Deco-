#include "DecorationEngine.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <limits>

namespace iadeco {

PresetInfo getPresetInfo(Style style) {
    switch (style) {
        case Style::TidalWaveInspired:
            return {
                "TIDAL WAVE-inspired",
                "Oceanic flow, layered cyan-blue structures, controlled glow and wave-like accents."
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
        << "Contour-led composition: decoration follows the actual layout instead of filling its rectangular bounds.";
    return out.str();
}

std::vector<PreviewPoint> buildDecorationPlan(
    const std::vector<PreviewPoint>& occupied,
    const Options& options
) {
    const float density = std::clamp(options.density, 0.f, 1.f);
    const float complexity = std::clamp(options.complexity, 0.f, 1.f);
    const bool tidal = options.style == Style::TidalWaveInspired;
    if (occupied.size() < 2) return {};

    // Work in spatial order. Editor insertion order is not guaranteed to follow
    // the visible contour, so using it directly creates arbitrary tangents.
    std::vector<PreviewPoint> ordered = occupied;
    std::sort(ordered.begin(), ordered.end(),
        [](const PreviewPoint& a, const PreviewPoint& b) {
            if (std::fabs(a.x - b.x) > 0.01f) return a.x < b.x;
            return a.y < b.y;
        });

    const float worldWidth = std::max(1.f, options.layoutWidth);
    const float worldHeight = std::max(1.f, options.layoutHeight);
    const float spacing = 4.2f + (1.f - density) * 1.8f;
    const float worldGap = 9.f + (1.f - density) * 5.f;
    const size_t stride = density > 0.72f ? 1u : density > 0.34f ? 2u : 3u;

    std::vector<PreviewPoint> suggestions;
    suggestions.reserve(std::min<size_t>(ordered.size() * 3u, 660u));

    const auto tryAdd = [&](float x, float y, size_t sourceIndex,
                            std::vector<PreviewPoint>& output) {
        PreviewPoint candidate{
            std::clamp(x, 5.f, 219.f),
            std::clamp(y, 4.f, 70.f),
            0.f
        };

        bool anchored = false;
        for (const auto& point : ordered) {
            const float dx = candidate.x - point.x;
            const float dy = candidate.y - point.y;
            const float distanceSquared = dx * dx + dy * dy;
            const float radius = std::clamp(point.radius, 0.f, 14.f);
            if (distanceSquared < (radius + 2.0f) * (radius + 2.0f)) {
                return;
            }
            const float anchorRange = radius + (tidal ? 15.f : 13.f);
            if (distanceSquared <= anchorRange * anchorRange) anchored = true;
        }
        if (!anchored) return;

        for (const auto& existing : output) {
            const float dx = candidate.x - existing.x;
            const float dy = candidate.y - existing.y;
            const float worldDx = dx * worldWidth / 204.f;
            const float worldDy = dy * worldHeight / 64.f;
            if (dx * dx + dy * dy < spacing * spacing ||
                worldDx * worldDx + worldDy * worldDy < worldGap * worldGap) {
                return;
            }
        }
        // Stable tiny offset breaks up repeated stamps without random placement.
        const float micro = std::sin(static_cast<float>(sourceIndex) * 1.73f) * 0.28f;
        candidate.y = std::clamp(candidate.y + micro, 4.f, 70.f);
        output.push_back(candidate);
    };

    for (size_t i = 0; i < ordered.size(); i += stride) {
        const auto& point = ordered[i];
        const size_t before = i > 0 ? i - 1 : i;
        const size_t after = std::min(i + 1, ordered.size() - 1);
        float tangentX = ordered[after].x - ordered[before].x;
        float tangentY = ordered[after].y - ordered[before].y;
        float tangentLength = std::sqrt(tangentX * tangentX + tangentY * tangentY);

        if (tangentLength < 0.01f) {
            tangentX = 1.f;
            tangentY = 0.f;
            tangentLength = 1.f;
        }
        tangentX /= tangentLength;
        tangentY /= tangentLength;
        const float normalX = -tangentY;
        const float normalY = tangentX;

        const float phase = static_cast<float>(i) * (tidal ? 0.19f : 0.37f);
        const float wave = std::sin(phase) * (tidal ? 2.4f : 1.25f);
        const float baseOffset = std::clamp(point.radius, 0.f, 14.f) +
            (tidal ? 4.0f : 3.4f) + wave;

        // Main contour layer: alternating sides preserve a readable silhouette.
        const float side = (i / stride) % 2 == 0 ? 1.f : -1.f;
        tryAdd(
            point.x + normalX * baseOffset * side + tangentX * wave * 0.35f,
            point.y + normalY * baseOffset * side + tangentY * wave * 0.35f,
            i, suggestions
        );

        // Secondary flowing ribbon. It is less frequent so the result keeps
        // hierarchy and negative space rather than becoming a field of dots.
        if (complexity > 0.30f && (i / stride) % 3 == 0) {
            const float outerOffset = baseOffset + (tidal ? 7.0f : 5.5f);
            tryAdd(
                point.x + normalX * outerOffset * -side,
                point.y + normalY * outerOffset * -side,
                i + 17u, suggestions
            );
        }

        // Small bridge accents add rhythm between contour anchors at high detail.
        if (complexity > 0.72f && i + stride < ordered.size() &&
            (i / stride) % 4 == 0) {
            const auto& next = ordered[std::min(i + stride, ordered.size() - 1)];
            const float midX = (point.x + next.x) * 0.5f;
            const float midY = (point.y + next.y) * 0.5f;
            tryAdd(
                midX + normalX * (baseOffset + 2.5f) * side,
                midY + normalY * (baseOffset + 2.5f) * side,
                i + 31u, suggestions
            );
        }
    }

    // Keep the contour's left-to-right rhythm for consistent cluster generation.
    std::sort(suggestions.begin(), suggestions.end(),
        [](const PreviewPoint& a, const PreviewPoint& b) {
            if (std::fabs(a.x - b.x) > 0.01f) return a.x < b.x;
            return a.y < b.y;
        });

    const size_t maxSuggestions = static_cast<size_t>(
        std::lround(70.f + density * 150.f)
    );
    if (suggestions.size() > maxSuggestions) suggestions.resize(maxSuggestions);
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
        const float rhythm = static_cast<float>(i) * (tidal ? 0.43f : 0.91f);
        marks.push_back({
            suggestions[i],
            (tidal ? 2.8f : 2.2f) + complexity * (tidal ? 2.6f : 2.0f) + effects * 1.2f,
            rhythm,
            tidal
        });
    }
    return marks;
}

} // namespace iadeco
