#include "AIPlanner.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace iadeco {

LayoutAnalysis analyzeLayout(const std::vector<PreviewPoint>& points) {
    LayoutAnalysis result;
    result.objectCount = points.size();

    // Divide the normalized layout into 8 columns x 3 vertical bands.
    // This is a lightweight spatial heuristic that works offline on Android.
    std::array<bool, 24> occupied{};
    for (const auto& point : points) {
        const int column = std::clamp(static_cast<int>(point.x / 224.f * 8.f), 0, 7);
        const int row = std::clamp(static_cast<int>(point.y / 76.f * 3.f), 0, 2);
        occupied[static_cast<size_t>(row * 8 + column)] = true;
    }

    for (const bool zone : occupied) {
        if (zone) ++result.occupiedZones;
    }

    result.coverage = static_cast<float>(result.occupiedZones) /
                      static_cast<float>(result.totalZones);

    // Sparse layouts can safely receive more decoration candidates; dense
    // layouts get a lower target to reduce visual clutter and collisions.
    result.recommendedDensity = std::clamp(
        0.78f - result.coverage * 0.58f, 0.28f, 0.78f
    );

    if (result.objectCount < 12) {
        result.summary = "pocos objetos; agrega mas estructura para un analisis fiable";
    } else if (result.coverage < 0.30f) {
        result.summary = "layout concentrado; conviene rellenar zonas vacias";
    } else if (result.coverage > 0.72f) {
        result.summary = "layout extendido; conviene una decoracion mas controlada";
    } else {
        result.summary = "distribucion equilibrada; se pueden alternar detalles y espacios libres";
    }

    return result;
}

void applyIntelligentTuning(Options& options, const LayoutAnalysis& analysis) {
    const float userDensity = std::clamp(options.density, 0.f, 1.f);
    // Blend the user's choice with the layout-derived recommendation rather
    // than overriding their setting completely.
    options.density = std::clamp(
        userDensity * 0.65f + analysis.recommendedDensity * 0.35f,
        0.05f, 1.f
    );

    // Very dense layouts benefit from slightly simpler decoration motifs.
    if (analysis.coverage > 0.70f) {
        options.complexity = std::clamp(options.complexity * 0.90f, 0.f, 1.f);
    }
}

} // namespace iadeco
