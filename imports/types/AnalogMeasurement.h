#pragma once

#include "types/OutputStates.h"

#include <optional>

struct AnalogMeasurement {
    const char* tag;
    double value = -1;
    std::optional<double> target = std::nullopt;
    std::optional<OutputStates> outputs = std::nullopt;
};
