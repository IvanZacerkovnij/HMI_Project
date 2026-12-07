#include "services/LevelService.h"
#include "hardware/StationController.h"
#include "scada/AnalogMeasurementPublisher.h"

#include <cerrno>
#include <iostream>

AnalogReading ReadLevel(const StationController& station) {
    constexpr int ai2 = 1;
    constexpr int rawAt4mA = 400;
    constexpr int rawAt20mA = 2000;
    constexpr double fullScale = 100.0;

    const auto raw = station.ReadAnalogInput(ai2);
    if (!raw) {
        const int error = errno;
        std::cerr << "LT: " << modbus_strerror(error) << '\n';
        return {std::nullopt, Alarms::READ_FAILED};
    }
    if (*raw == 0)
        return {std::nullopt, Alarms::LT_WIRE_BREAK};
    if (*raw < rawAt4mA || *raw > rawAt20mA)
        return {std::nullopt, Alarms::OUT_OF_RANGE};

    const double level = (*raw - rawAt4mA) * fullScale / (rawAt20mA - rawAt4mA);
    return {level, Alarms::ALARM_NONE};
}

void PublishLevel(const AnalogReading& reading, nodeRed_t* nodeRed) {
    PublishAnalogMeasurement(nodeRed, {"level", reading.value.value_or(-1)}, reading.alarm);
}
