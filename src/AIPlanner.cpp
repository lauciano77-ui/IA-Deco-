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
    std::array<unsigned int, 24> zoneCounts{};
    unsigned int edgeObjects = 0;
    unsigned int busiestZone = 0;
    for (const auto& point : points) {
        const int column = std::clamp(static_cast<int>(point.x / 224.f * 8.f), 0, 7);
        const int row = std::clamp(static_cast<int>(point.y / 76.f * 3.f), 0, 2);
        ++zoneCounts[static_cast<size_t>(row * 8 + column)];
        if (row == 0 || row == 2 || column == 0 || column == 7) {
            ++edgeObjects;
        }
    }

    for (const auto count : zoneCounts) {
        if (count > 0) ++result.occupiedZones;
        busiestZone = std::max(busiestZone, count);
    }

    result.coverage = static_cast<float>(result.occupiedZones) /
                      static_cast<float>(result.totalZones);
    result.concentration = points.empty() ? 0.f :
        static_cast<float>(busiestZone) / static_cast<float>(points.size());
    result.edgeCoverage = points.empty() ? 0.f :
        static_cast<float>(edgeObjects) / static_cast<float>(points.size());

    // Sparse layouts can receive more decoration, while highly concentrated
    // layouts need lower density to avoid piling details onto one small area.
    const float concentrationPenalty = std::clamp(
        (result.concentration - 0.12f) * 0.9f, 0.f, 0.22f
    );
    result.recommendedDensity = std::clamp(
        0.78f - result.coverage * 0.48f - concentrationPenalty,
        0.24f, 0.78f
    );

    if (result.objectCount < 12) {
        result.summary = "pocos objetos; agrega mas estructura para un analisis fiable";
    } else if (result.coverage < 0.30f) {
        result.summary = "layout concentrado; conviene rellenar zonas vacias";
    } else if (result.concentration > 0.22f) {
        result.summary = "layout concentrado en pocas zonas; se redujo la densidad para evitar acumulaciones";
    } else if (result.coverage > 0.72f) {
        result.summary = "layout extendido; conviene una decoracion mas controlada";
    } else if (result.edgeCoverage < 0.18f) {
        result.summary = "layout central; se priorizan detalles cerca de la estructura existente";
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

    // Simplify motifs when the layout is globally dense or locally clustered.
    if (analysis.coverage > 0.70f) {
        options.complexity = std::clamp(options.complexity * 0.90f, 0.f, 1.f);
    }
    if (analysis.concentration > 0.22f) {
        const float clusterPenalty = std::clamp(
            (analysis.concentration - 0.22f) * 1.4f, 0.f, 0.18f
        );
        options.complexity = std::clamp(
            options.complexity * (1.f - clusterPenalty), 0.f, 1.f
        );
    }
}

} // namespace iadeco
