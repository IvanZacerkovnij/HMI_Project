#pragma once

#include "enums/Alarms.h"

#include <optional>

struct AnalogReading {
    std::optional<double> value;
    Alarms alarm;
};
