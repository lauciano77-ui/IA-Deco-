#include "AIPlanner.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace iadeco {

LayoutAnalysis analyzeLayout(const std::vector<PreviewPoint>& points) {
    LayoutAnalysis result;
    std::array<unsigned int, 24> zoneCounts{};
    unsigned int edgeObjects = 0;
    unsigned int busiestZone = 0;
    double sumX = 0.0, sumY = 0.0;
    double sumXX = 0.0, sumYY = 0.0, sumXY = 0.0;
    std::vector<PreviewPoint> valid;
    valid.reserve(points.size());

    for (const auto& point : points) {
        if (!std::isfinite(point.x) || !std::isfinite(point.y)) continue;

        ++result.objectCount;
        valid.push_back(point);
        sumX += point.x; sumY += point.y;
        sumXX += static_cast<double>(point.x) * point.x;
        sumYY += static_cast<double>(point.y) * point.y;
        sumXY += static_cast<double>(point.x) * point.y;
        const int column = std::clamp(static_cast<int>(point.x / 224.f * 8.f), 0, 7);
        const int row = std::clamp(static_cast<int>(point.y / 76.f * 3.f), 0, 2);
        ++zoneCounts[static_cast<size_t>(row * 8 + column)];

        // Count only points close to the actual outer boundary. The first
        // version treated whole top/bottom grid bands as edges, which could
        // overestimate edge crowding on tall layouts.
        if (point.x <= 18.f || point.x >= 206.f ||
            point.y <= 12.f || point.y >= 64.f) {
            ++edgeObjects;
        }
    }

    unsigned int occupiedObjects = 0;
    float occupiedZoneMean = 0.f;
    for (const auto count : zoneCounts) {
        if (count > 0) {
            ++result.occupiedZones;
            occupiedObjects += count;
            occupiedZoneMean += static_cast<float>(count);
        }
        busiestZone = std::max(busiestZone, count);
    }

    // Estimate whether the layout has a dominant geometric flow. This is a
    // lightweight covariance analysis, not a learned model: it helps Ozi
    // choose between continuous contour detail and a more restrained pattern.
    if (result.objectCount > 2) {
        const double n = static_cast<double>(result.objectCount);
        const double mx = sumX / n, my = sumY / n;
        const double xx = std::max(0.0, sumXX / n - mx * mx);
        const double yy = std::max(0.0, sumYY / n - my * my);
        const double xy = sumXY / n - mx * my;
        const double trace = xx + yy;
        const double discriminant = std::sqrt(std::max(0.0,
            (xx - yy) * (xx - yy) + 4.0 * xy * xy));
        result.structuralLinearity = trace > 0.001
            ? static_cast<float>(std::clamp(discriminant / trace, 0.0, 1.0)) : 0.f;
    }

    // Count isolated anchors so the planner does not blindly add dense ribbons
    // around disconnected pieces of a layout.
    if (valid.size() > 1) {
        unsigned int isolated = 0;
        for (size_t i = 0; i < valid.size(); ++i) {
            bool hasNeighbor = false;
            for (size_t j = 0; j < valid.size(); ++j) {
                if (i == j) continue;
                const float dx = valid[i].x - valid[j].x;
                const float dy = valid[i].y - valid[j].y;
                if (dx * dx + dy * dy <= 12.f * 12.f) {
                    hasNeighbor = true;
                    break;
                }
            }
            if (!hasNeighbor) ++isolated;
        }
        result.isolatedRatio = static_cast<float>(isolated) / static_cast<float>(valid.size());
    }

    result.coverage = static_cast<float>(result.occupiedZones) /
                      static_cast<float>(result.totalZones);
    result.concentration = result.objectCount == 0 ? 0.f :
        static_cast<float>(busiestZone) / static_cast<float>(result.objectCount);
    result.edgeCoverage = result.objectCount == 0 ? 0.f :
        static_cast<float>(edgeObjects) / static_cast<float>(result.objectCount);

    // Measure unevenness only across occupied zones. Empty space is already
    // represented by coverage, so it must not inflate this second signal.
    if (result.occupiedZones > 1 && occupiedObjects > 0) {
        occupiedZoneMean /= static_cast<float>(result.occupiedZones);
        float variance = 0.f;
        for (const auto count : zoneCounts) {
            if (count == 0) continue;
            const float delta = static_cast<float>(count) - occupiedZoneMean;
            variance += delta * delta;
        }
        variance /= static_cast<float>(result.occupiedZones);
        result.zoneImbalance = std::clamp(
            std::sqrt(variance) / std::max(1.f, occupiedZoneMean), 0.f, 1.f
        );
    }

    const float concentrationPenalty = std::clamp(
        (result.concentration - 0.12f) * 0.9f, 0.f, 0.22f
    );
    const float edgePenalty = std::clamp(
        (result.edgeCoverage - 0.62f) * 0.16f, 0.f, 0.07f
    );
    const float imbalancePenalty = result.zoneImbalance * 0.055f;
    const float isolationPenalty = result.isolatedRatio * 0.10f;
    result.recommendedDensity = std::clamp(
        0.78f - result.coverage * 0.48f - concentrationPenalty -
        edgePenalty - imbalancePenalty - isolationPenalty,
        0.24f, 0.78f
    );

    if (result.objectCount < 12) {
        result.summary = "pocos objetos validos; el analisis tiene precision limitada";
    } else if (result.coverage < 0.30f) {
        result.summary = "layout disperso; hay muchas zonas libres para decorar";
    } else if (result.concentration > 0.22f || result.zoneImbalance > 0.68f) {
        result.summary = "distribucion irregular; Ozi reduce la carga en zonas saturadas";
    } else if (result.isolatedRatio > 0.55f) {
        result.summary = "piezas separadas; Ozi evita unirlas con decoracion excesiva";
    } else if (result.structuralLinearity > 0.72f) {
        result.summary = "flujo estructural claro; Ozi prioriza capas que siguen la forma";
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


std::vector<PreviewPoint> reviewDecorationPlan(
    const std::vector<PreviewPoint>& occupied,
    const std::vector<PreviewPoint>& proposed,
    const Options& options
) {
    const bool tidal = options.style == Style::TidalWaveInspired;
    const float minSpacing = tidal ? 3.0f : 4.8f;
    const float anchorReach = tidal ? 20.f : 17.f;
    const float worldWidth = std::max(1.f, options.layoutWidth);
    const float worldHeight = std::max(1.f, options.layoutHeight);
    std::vector<PreviewPoint> accepted;
    accepted.reserve(proposed.size());

    for (const auto& candidate : proposed) {
        if (!std::isfinite(candidate.x) || !std::isfinite(candidate.y)) continue;
        bool attached = false;
        bool blocked = false;
        // Review 1: reject collisions with original geometry; require proximity
        // to at least one real layout object so no decoration floats in empty space.
        for (const auto& source : occupied) {
            const float dx = candidate.x - source.x;
            const float dy = candidate.y - source.y;
            const float d2 = dx * dx + dy * dy;
            const float radius = std::clamp(source.radius, 0.f, 14.f);
            if (d2 < (radius + 1.65f) * (radius + 1.65f)) {
                blocked = true;
                break;
            }
            if (d2 <= (radius + anchorReach) * (radius + anchorReach)) attached = true;
        }
        if (blocked || !attached) continue;

        // Review 2: suppress near-duplicate anchors in both normalized and
        // world-space units, preserving the planner's deterministic order.
        for (const auto& prior : accepted) {
            const float dx = candidate.x - prior.x;
            const float dy = candidate.y - prior.y;
            const float wx = dx * worldWidth / 204.f;
            const float wy = dy * worldHeight / 64.f;
            if (dx * dx + dy * dy < minSpacing * minSpacing ||
                wx * wx + wy * wy < minSpacing * minSpacing) {
                blocked = true;
                break;
            }
        }
        if (!blocked) accepted.push_back(candidate);
    }
    return accepted;
}

void applyIntelligentTuning(Options& options, const LayoutAnalysis& analysis) {
    const float userDensity = std::clamp(options.density, 0.f, 1.f);
    const float userComplexity = std::clamp(options.complexity, 0.f, 1.f);

    options.density = std::clamp(
        userDensity * 0.65f + analysis.recommendedDensity * 0.35f,
        0.05f, 1.f
    );
    options.complexity = userComplexity;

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

    // Unevenly populated zones receive simpler decoration, while balanced
    // layouts keep the user's chosen complexity.
    const float imbalancePenalty = std::clamp(
        (analysis.zoneImbalance - 0.35f) * 0.22f, 0.f, 0.14f
    );
    options.complexity *= (1.f - imbalancePenalty);

    if (analysis.edgeCoverage > 0.72f) {
        options.complexity *= 0.92f;
    }
    // Coherent long structures can support richer contour layers. Disconnected
    // layouts get less density so decoration does not become visual noise.
    if (analysis.structuralLinearity > 0.72f && analysis.objectCount >= 20) {
        options.complexity = std::min(1.f, options.complexity +
            (analysis.structuralLinearity - 0.72f) * 0.18f);
    }
    if (analysis.isolatedRatio > 0.35f) {
        const float isolationPenalty = std::clamp(
            (analysis.isolatedRatio - 0.35f) * 0.30f, 0.f, 0.16f);
        options.density *= (1.f - isolationPenalty);
        options.complexity *= (1.f - isolationPenalty * 0.5f);
    }
    options.complexity = std::clamp(options.complexity, 0.f, 1.f);
}

} // namespace iadeco
