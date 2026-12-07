#pragma once

#include "scada/NodeRedConnection.h"
#include "types/AnalogReading.h"
#include "types/OutputStates.h"

class StationController;

AnalogReading ReadPressure(const StationController& station);
void PublishPressure(const AnalogReading& reading, std::optional<double> target,
                     const std::optional<OutputStates>& outputs, nodeRed_t* nodeRed);
