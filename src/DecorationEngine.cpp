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

    // A denser layout gets more candidate positions and a smaller safety gap.
    // Two staggered passes avoid the rigid single-grid look of the first beta.
    const int rows = (tidal ? 5 : 6) + static_cast<int>(complexity * 3.f);
    const int columns = (tidal ? 11 : 12) + static_cast<int>(complexity * 7.f);
    const float stepX = 204.f / static_cast<float>(columns - 1);
    const float stepY = 54.f / static_cast<float>(rows - 1);
    // The preview canvas is normalized (224x76), so world-unit-sized
    // margins here would reject almost every candidate on dense layouts.
    const float objectClearance = 5.5f - density * 1.5f;
    // Density now changes the spacing between decoration candidates as well
    // as the final cap, so low/medium/high settings produce visibly different
    // plans instead of merely changing a mostly unreachable upper limit.
    const float candidateClearance = 5.0f - density * 1.5f;
    const float worldGap = 34.f - density * 12.f;
    const float worldWidth = std::max(1.f, options.layoutWidth);
    const float worldHeight = std::max(1.f, options.layoutHeight);
    // Add staggered composition layers progressively with density.
    // The same planner is consumed by preview and generation.
    const int passes = 1 + static_cast<int>(std::lround(density * 2.f));

    std::vector<PreviewPoint> suggestions;
    suggestions.reserve(static_cast<size_t>(rows * columns * passes));

    for (int pass = 0; pass < passes; ++pass) {
        for (int row = 0; row < rows; ++row) {
            for (int column = 0; column < columns; ++column) {
                const float seed = static_cast<float>(
                    row * 97 + column * 31 + pass * 53
                );
                // Controlled offsets create deliberate motifs, not random scatter.
                // Stronger, multi-frequency offsets soften the underlying
                // candidate lattice while remaining deterministic on-device.
                const float jitterX = (
                    std::sin(seed * 1.37f) * 0.72f +
                    std::sin(seed * 0.37f) * 0.28f
                ) * stepX * (tidal ? 0.105f : 0.125f);
                const float jitterY = (
                    std::cos(seed * 0.91f) * 0.68f +
                    std::sin(seed * 0.53f) * 0.32f
                ) * stepY * (tidal ? 0.12f : 0.10f);
                const float wave = tidal
                    ? std::sin(static_cast<float>(column) * 0.42f +
                               static_cast<float>(row) * 0.72f +
                               static_cast<float>(pass) * 0.85f) * stepY * 0.30f
                    : std::sin(static_cast<float>(column) * 0.82f +
                               static_cast<float>(row) * 0.54f) * stepY * 0.16f;

                const float stagger = pass == 1 ? stepX * 0.46f : 0.f;
                PreviewPoint candidate{
                    std::clamp(10.f + static_cast<float>(column) * stepX +
                               stagger + jitterX, 8.f, 216.f),
                    std::clamp(8.f + static_cast<float>(row) * stepY +
                               jitterY + wave, 8.f, 68.f)
                };

                // Pull each candidate slightly toward its nearest real layout
                // object. This makes the plan follow diagonal, stepped and
                // irregular structures instead of decorating their bounding box.
                float nearestDistanceSquared = std::numeric_limits<float>::max();
                float secondDistanceSquared = std::numeric_limits<float>::max();
                const PreviewPoint* nearestPoint = nullptr;
                const PreviewPoint* secondPoint = nullptr;
                for (const auto& point : occupied) {
                    const float dx = point.x - candidate.x;
                    const float dy = point.y - candidate.y;
                    const float distanceSquared = dx * dx + dy * dy;
                    if (distanceSquared < nearestDistanceSquared) {
                        secondDistanceSquared = nearestDistanceSquared;
                        secondPoint = nearestPoint;
                        nearestDistanceSquared = distanceSquared;
                        nearestPoint = &point;
                    } else if (distanceSquared < secondDistanceSquared) {
                        secondDistanceSquared = distanceSquared;
                        secondPoint = &point;
                    }
                }
                if (nearestPoint) {
                    const float pull = tidal ? 0.18f : 0.24f;
                    candidate.x += (nearestPoint->x - candidate.x) * pull;
                    candidate.y += (nearestPoint->y - candidate.y) * pull;

                    // Build a local contour from nearby layout points. Projecting
                    // candidates onto this segment creates connected visual flow
                    // along slopes and curves instead of isolated grid placements.
                    if (secondPoint && secondDistanceSquared < 32.f * 32.f) {
                        const float tangentX = secondPoint->x - nearestPoint->x;
                        const float tangentY = secondPoint->y - nearestPoint->y;
                        const float tangentLengthSquared =
                            tangentX * tangentX + tangentY * tangentY;
                        if (tangentLengthSquared > 0.001f) {
                            const float tangentLength = std::sqrt(tangentLengthSquared);
                            const float projection = std::clamp(
                                ((candidate.x - nearestPoint->x) * tangentX +
                                 (candidate.y - nearestPoint->y) * tangentY) /
                                    tangentLengthSquared,
                                0.f, 1.f
                            );
                            const float contourX = nearestPoint->x + tangentX * projection;
                            const float contourY = nearestPoint->y + tangentY * projection;
                            const float contourBlend = tidal ? 0.38f : 0.24f;
                            candidate.x += (contourX - candidate.x) * contourBlend;
                            candidate.y += (contourY - candidate.y) * contourBlend;

                            // A restrained normal offset gives the contour depth:
                            // Tidal uses a smooth wave; Grief uses sharper alternation.
                            const float side = std::sin(
                                seed * (tidal ? 0.16f : 0.31f) +
                                projection * (tidal ? 5.2f : 3.4f)
                            );
                            const float bend = (tidal ? 3.0f : 2.1f) * side;
                            candidate.x += (-tangentY / tangentLength) * bend;
                            candidate.y += ( tangentX / tangentLength) * bend;
                        }
                    }
                }

                bool blocked = false;
                bool anchoredToLayout = false;
                for (const auto& point : occupied) {
                    const float dx = point.x - candidate.x;
                    const float dy = point.y - candidate.y;
                    const float distanceSquared = dx * dx + dy * dy;
                    const float radius = std::clamp(point.radius, 0.f, 14.f);
                    const float footprint = objectClearance + radius;
                    // Keep every decoration tied to an existing layout object.
                    // This avoids filling large empty areas inside the layout's
                    // rectangular bounds on irregular or diagonal structures.
                    const float anchorRange = 18.f + radius;
                    if (distanceSquared <= anchorRange * anchorRange) {
                        anchoredToLayout = true;
                    }
                    if (distanceSquared < footprint * footprint) {
                        blocked = true;
                        break;
                    }
                }
                if (blocked || !anchoredToLayout) continue;

                for (const auto& point : suggestions) {
                    const float dx = point.x - candidate.x;
                    const float dy = point.y - candidate.y;
                    const float worldDx = dx * worldWidth / 204.f;
                    const float worldDy = dy * worldHeight / 64.f;
                    if (dx * dx + dy * dy < candidateClearance * candidateClearance ||
                        worldDx * worldDx + worldDy * worldDy < worldGap * worldGap) {
                        blocked = true;
                        break;
                    }
                }
                if (!blocked) suggestions.push_back(candidate);
            }
        }
    }

    // Keep preview and generation identical while making the density control
    // affect the actual number of generated placements. The upper bound keeps
    // editor generation responsive on Android devices.
    std::sort(suggestions.begin(), suggestions.end(),
        [](const PreviewPoint& a, const PreviewPoint& b) {
            if (a.y == b.y) return a.x < b.x;
            return a.y < b.y;
        });
    // Hard ceiling for Android editor responsiveness. The cap is shared by
    // preview and generation because both consume this exact plan.
    const size_t maxSuggestions = static_cast<size_t>(
        std::lround(80.f + density * 140.f)
    );
    if (suggestions.size() > maxSuggestions) {
        suggestions.resize(maxSuggestions);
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
