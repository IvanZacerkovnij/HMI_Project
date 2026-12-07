#include "services/PressureService.h"
#include "hardware/StationController.h"
#include "scada/AnalogMeasurementPublisher.h"

#include <cerrno>
#include <iostream>

AnalogReading ReadPressure(const StationController& station) {
    constexpr int ai1 = 0;
    constexpr int rawAt4mA = 400;
    constexpr int rawAt20mA = 2000;
    const auto raw = station.ReadAnalogInput(ai1);
    if (!raw) {
        const int error = errno;
        std::cerr << "PT: " << modbus_strerror(error) << '\n';
        return {std::nullopt, Alarms::READ_FAILED};
    }
    if (*raw == 0)
        return {std::nullopt, Alarms::PT_WIRE_BREAK};
    if (*raw < rawAt4mA || *raw > rawAt20mA)
        return {std::nullopt, Alarms::OUT_OF_RANGE};

    const double pressure = (*raw - rawAt4mA) * StationController::pressureFullScale / (rawAt20mA - rawAt4mA);
    return {pressure, Alarms::ALARM_NONE};
}

void PublishPressure(const AnalogReading& reading, std::optional<double> target,
                     const std::optional<OutputStates>& outputs, nodeRed_t* nodeRed) {
    PublishAnalogMeasurement(nodeRed, {"pressure", reading.value.value_or(-1), target, outputs}, reading.alarm);
}
