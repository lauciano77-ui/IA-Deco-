#pragma once

#include <string>
#include <vector>

namespace iadeco {

enum class Style {
    GriefInspired,
    TidalWaveInspired
};

struct Options {
    Style style = Style::GriefInspired;
    float density = 0.5f;
    float effects = 0.5f;
    float complexity = 0.5f;
    // World-space layout bounds used to keep preview and generation spacing consistent.
    float layoutWidth = 0.f;
    float layoutHeight = 0.f;
};

struct PresetInfo {
    const char* name;
    const char* description;
};

struct PreviewPoint {
    float x;
    float y;
    float radius = 0.f;
};

// A style-specific motif used by the visual preview. It is a blueprint only;
// it is not a serialized Geometry Dash object.
struct PreviewMark {
    PreviewPoint position;
    float size;
    float phase;
    bool flowing;
};

PresetInfo getPresetInfo(Style style);
std::string makePreviewDescription(const Options& options);

// Returns schematic positions for decoration suggestions. This function is
// read-only and never creates or changes Geometry Dash objects.
std::vector<PreviewPoint> buildDecorationPlan(
    const std::vector<PreviewPoint>& occupied,
    const Options& options
);

std::vector<PreviewMark> buildPreviewMarks(
    const std::vector<PreviewPoint>& suggestions,
    const Options& options
);

} // namespace iadeco
