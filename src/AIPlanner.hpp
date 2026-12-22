#pragma once

#include "DecorationEngine.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace iadeco {

struct LayoutAnalysis {
    size_t objectCount = 0;
    int occupiedZones = 0;
    int totalZones = 24;
    float coverage = 0.f;
    float concentration = 0.f;
    float edgeCoverage = 0.f;
    float zoneImbalance = 0.f;
    float structuralLinearity = 0.f;
    float isolatedRatio = 0.f;
    float recommendedDensity = 0.5f;
    std::string summary;
};

// Offline deterministic analysis of the normalized editor layout (224 x 76).
LayoutAnalysis analyzeLayout(const std::vector<PreviewPoint>& points);

// Adjusts the planner's effective density and complexity; saved sliders stay unchanged.
void applyIntelligentTuning(Options& options, const LayoutAnalysis& analysis);

// Validate proposed anchors against layout geometry and refine spacing.
std::vector<PreviewPoint> reviewDecorationPlan(
    const std::vector<PreviewPoint>& occupied,
    const std::vector<PreviewPoint>& proposed,
    const Options& options
);

} // namespace iadeco
