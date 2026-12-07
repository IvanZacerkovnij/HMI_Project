#pragma once

#include "enums/Alarms.h"
#include "scada/NodeRedConnection.h"
#include "types/AnalogMeasurement.h"

void PublishAnalogMeasurement(
    nodeRed_t* nodeRed, const AnalogMeasurement& measurement, Alarms alarm
);
