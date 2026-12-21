#include "AIPlanner.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace iadeco {

LayoutAnalysis analyzeLayout(const std::vector<PreviewPoint>& points) {
    LayoutAnalysis result;

    // Divide the normalized editor layout into 8 columns x 3 vertical bands.
    // Ignore invalid coordinates so malformed objects cannot corrupt the analysis.
    std::array<unsigned int, 24> zoneCounts{};
    unsigned int edgeObjects = 0;
    unsigned int busiestZone = 0;

    for (const auto& point : points) {
        if (!std::isfinite(point.x) || !std::isfinite(point.y)) continue;

        ++result.objectCount;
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
    result.concentration = result.objectCount == 0 ? 0.f :
        static_cast<float>(busiestZone) / static_cast<float>(result.objectCount);
    result.edgeCoverage = result.objectCount == 0 ? 0.f :
        static_cast<float>(edgeObjects) / static_cast<float>(result.objectCount);

    // Ozi balances three signals: how much of the canvas is occupied,
    // whether objects pile up in one zone, and whether the layout hugs its edges.
    const float concentrationPenalty = std::clamp(
        (result.concentration - 0.12f) * 0.9f, 0.f, 0.22f
    );
    const float edgePenalty = std::clamp(
        (result.edgeCoverage - 0.62f) * 0.16f, 0.f, 0.07f
    );
    result.recommendedDensity = std::clamp(
        0.78f - result.coverage * 0.48f - concentrationPenalty - edgePenalty,
        0.24f, 0.78f
    );

    if (result.objectCount < 12) {
        result.summary = "pocos objetos validos; el analisis tiene precision limitada";
    } else if (result.coverage < 0.30f) {
        result.summary = "layout disperso; hay muchas zonas libres para decorar";
    } else if (result.concentration > 0.22f) {
        result.summary = "hay acumulacion en pocas zonas; se limita la densidad";
    } else if (result.coverage > 0.72f) {
        result.summary = "layout muy extendido; se recomienda decoracion controlada";
    } else if (result.edgeCoverage > 0.72f) {
        result.summary = "estructura cercana a los bordes; se reduce la decoracion exterior";
    } else if (result.edgeCoverage < 0.18f) {
        result.summary = "layout central; se priorizan detalles junto a la estructura";
    } else {
        result.summary = "distribucion equilibrada; se alternan detalles y espacios libres";
    }

    return result;
}

void applyIntelligentTuning(Options& options, const LayoutAnalysis& analysis) {
    const float userDensity = std::clamp(options.density, 0.f, 1.f);
    const float userComplexity = std::clamp(options.complexity, 0.f, 1.f);

    // Respect the user's slider while allowing Ozi to make a measured adjustment.
    options.density = std::clamp(
        userDensity * 0.65f + analysis.recommendedDensity * 0.35f,
        0.05f, 1.f
    );
    options.complexity = userComplexity;

    // Very small layouts get a gentler first pass; dense or clustered layouts
    // get simpler motifs to reduce visual clutter.
    if (analysis.objectCount < 12) {
        options.density = std::min(options.density, 0.48f);
        options.complexity *= 0.82f;
    }
    if (analysis.coverage > 0.70f) {
        options.complexity *= 0.90f;
    }
    if (analysis.concentration > 0.22f) {
        const float clusterPenalty = std::clamp(
            (analysis.concentration - 0.22f) * 1.4f, 0.f, 0.18f
        );
        options.complexity *= (1.f - clusterPenalty);
    }
    if (analysis.edgeCoverage > 0.72f) {
        options.complexity *= 0.92f;
    }

    options.complexity = std::clamp(options.complexity, 0.f, 1.f);
}

} // namespace iadeco
