#pragma once

#include "scada/NodeRedConnection.h"
#include "types/AnalogReading.h"

class StationController;

AnalogReading ReadLevel(const StationController& station);
void PublishLevel(const AnalogReading& reading, nodeRed_t* nodeRed);
