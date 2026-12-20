#pragma once

#include <string>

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
};

struct PresetInfo {
    const char* name;
    const char* description;
};

PresetInfo getPresetInfo(Style style);
std::string makePreviewDescription(const Options& options);

} // namespace iadeco
