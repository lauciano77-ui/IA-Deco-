#include "DecorationEngine.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <limits>
#include <utility>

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

    // Keep the original sample cloud: sorting only by X breaks vertical,
    // diagonal and curved structures. Local PCA estimates each contour tangent
    // from nearby points, so decoration follows the actual shape more naturally.
    std::vector<PreviewPoint> ordered = occupied;
    const auto estimateTangent = [&](size_t centerIndex) {
        const auto& center = ordered[centerIndex];
        struct Neighbor { float distance2; float dx; float dy; };
        std::vector<Neighbor> nearest;
        nearest.reserve(10);
        constexpr float radius2 = 18.f * 18.f;
        for (size_t j = 0; j < ordered.size(); ++j) {
            if (j == centerIndex) continue;
            const float dx = ordered[j].x - center.x;
            const float dy = ordered[j].y - center.y;
            const float d2 = dx * dx + dy * dy;
            if (d2 > radius2 || d2 < 0.01f) continue;
            nearest.push_back({d2, dx, dy});
        }
        if (nearest.size() > 10) {
            std::nth_element(nearest.begin(), nearest.begin() + 10, nearest.end(),
                [](const Neighbor& a, const Neighbor& b) {
                    return a.distance2 < b.distance2;
                });
            nearest.resize(10);
        }
        if (nearest.size() < 2) return std::pair<float, float>{1.f, 0.f};

        float meanX = 0.f, meanY = 0.f, weightSum = 0.f;
        for (const auto& n : nearest) {
            const float weight = 1.f / std::max(1.f, std::sqrt(n.distance2));
            meanX += n.dx * weight;
            meanY += n.dy * weight;
            weightSum += weight;
        }
        meanX /= weightSum;
        meanY /= weightSum;
        float xx = 0.f, yy = 0.f, xy = 0.f;
        for (const auto& n : nearest) {
            const float weight = 1.f / std::max(1.f, std::sqrt(n.distance2));
            const float dx = n.dx - meanX;
            const float dy = n.dy - meanY;
            xx += weight * dx * dx;
            yy += weight * dy * dy;
            xy += weight * dx * dy;
        }
        const float angle = 0.5f * std::atan2(2.f * xy, xx - yy);
        float tx = std::cos(angle);
        float ty = std::sin(angle);
        // Orient the principal axis toward the weighted local neighborhood.
        // This also stabilizes nearly vertical contours, where forcing tx >= 0
        // can randomly reverse the normal from one anchor to the next.
        const float direction = tx * meanX + ty * meanY;
        if (direction < -0.001f ||
            (std::fabs(direction) <= 0.001f &&
             (tx < -0.001f || (std::fabs(tx) <= 0.001f && ty < 0.f)))) {
            tx = -tx;
            ty = -ty;
        }
        return std::pair<float, float>{tx, ty};
    };

    const float worldWidth = std::max(1.f, options.layoutWidth);
    const float worldHeight = std::max(1.f, options.layoutHeight);
    // Tidal Wave uses tighter, flowing layers; Grief keeps more negative space.
    // Tidal Wave is built from connected, closely spaced contour bands.
    // The earlier wide spacing left isolated stamps and broken-looking arcs.
    const float spacing = (tidal ? 2.45f : 4.2f) + (1.f - density) * 1.2f;
    const float worldGap = (tidal ? 5.2f : 9.f) + (1.f - density) * 3.5f;
    const size_t stride = density > 0.72f ? 1u : density > 0.34f ? 2u : 3u;

    std::vector<PreviewPoint> suggestions;
    suggestions.reserve(std::min<size_t>(ordered.size() * 5u, 1200u));

    const auto tryAdd = [&](float x, float y, size_t,
                            std::vector<PreviewPoint>& output) {
        PreviewPoint candidate{
            std::clamp(x, 5.f, 219.f),
            std::clamp(y, 4.f, 70.f),
            0.f
        };
        // Apply deterministic variation before collision checks so the final
        // stored position is the same position that was actually validated.
        const float micro = std::sin(candidate.x * 0.31f + candidate.y * 0.17f) * 0.18f;
        candidate.y = std::clamp(candidate.y + micro, 4.f, 70.f);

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
        output.push_back(candidate);
    };

    for (size_t i = 0; i < ordered.size(); i += stride) {
        const auto& point = ordered[i];
        const auto tangent = estimateTangent(i);
        const float tangentX = tangent.first;
        const float tangentY = tangent.second;
        const float normalX = -tangentY;
        const float normalY = tangentX;

        // Derive every decorative phase from layout coordinates, not object
        // indices. This prevents the pattern from changing when the editor
        // enumerates the same layout in a different order.
        const float contourCoordinate = point.x * 0.82f + point.y * 0.18f;
        const float phase = contourCoordinate * (tidal ? 0.052f : 0.071f);
        const float wave = std::sin(phase) * (tidal ? 2.4f : 1.25f);
        const int rhythmCell = static_cast<int>(std::floor(
            contourCoordinate / (tidal ? 11.f : 14.f)
        ));
        const float baseOffset = std::clamp(point.radius, 0.f, 14.f) +
            (tidal ? 4.0f : 3.4f) + wave;

        // Hold each side for a short arc, then transition smoothly. This avoids
        // the tooth-like left/right alternation of the early prototype.
        const float sideWave = std::sin(phase * (tidal ? 0.57f : 0.73f) + 0.35f);
        // Tidal's outer contour changes sides gradually, producing a flowing
        // ribbon instead of abrupt left/right jumps between neighboring anchors.
        const float side = tidal
            ? std::clamp(sideWave * 1.35f, -1.f, 1.f)
            : (sideWave >= 0.f ? 1.f : -1.f);
        tryAdd(
            point.x + normalX * baseOffset * side + tangentX * wave * 0.35f,
            point.y + normalY * baseOffset * side + tangentY * wave * 0.35f,
            i, suggestions
        );

        // Opposing outer ribbon. Tidal uses a tighter cadence so the bands
        // read as one designed ocean structure rather than isolated stamps.
        if (complexity > 0.30f &&
            rhythmCell % (tidal ? 2 : 3) == 0) {
            const float outerOffset = baseOffset + (tidal ? 7.0f : 5.5f);
            tryAdd(
                point.x + normalX * outerOffset * -side,
                point.y + normalY * outerOffset * -side,
                i + 17u, suggestions
            );
        }

        // A fine inner ribbon runs close to the main contour. This is the
        // missing structural layer: it reinforces long flowing shapes instead
        // of adding another unrelated object far from the silhouette.
        if (tidal && complexity > 0.55f && rhythmCell % 2 == 0) {
            const float innerOffset = baseOffset + 3.6f;
            tryAdd(
                point.x + normalX * innerOffset * side + tangentX * wave * 0.22f,
                point.y + normalY * innerOffset * side + tangentY * wave * 0.22f,
                i + 41u, suggestions
            );
        }

        // A third, finer ocean ribbon adds depth at a slower cadence.
        if (tidal && complexity > 0.78f && rhythmCell % 4 == 0) {
            const float fineOffset = baseOffset + 10.0f;
            tryAdd(
                point.x + normalX * fineOffset * side + tangentX * wave * 0.55f,
                point.y + normalY * fineOffset * side + tangentY * wave * 0.55f,
                i + 47u, suggestions
            );
        }

        // Small bridge accents add rhythm between contour anchors at high detail.
        if (complexity > (tidal ? 0.58f : 0.72f) &&
            i + stride < ordered.size() &&
            rhythmCell % (tidal ? 2 : 4) == 0) {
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
        std::lround((tidal ? 220.f : 70.f) + density * (tidal ? 200.f : 150.f))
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
        const float coordinate = suggestions[i].x * 0.82f + suggestions[i].y * 0.18f;
        const float rhythm = coordinate * (tidal ? 0.052f : 0.071f);
        marks.push_back({
            suggestions[i],
            (tidal ? 3.1f : 2.2f) + complexity * (tidal ? 3.0f : 2.0f) + effects * 1.35f,
            rhythm,
            tidal
        });
    }
    return marks;
}

} // namespace iadeco
