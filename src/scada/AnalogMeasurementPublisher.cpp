#include "scada/AnalogMeasurementPublisher.h"

#include <iostream>
#include <nlohmann/json.hpp>

namespace {

constexpr char measurementsPath[] = "/station/measurements";

} // namespace

void PublishAnalogMeasurement(
    nodeRed_t* nodeRed, const AnalogMeasurement& measurement, Alarms alarm
) {
    nlohmann::json data{
        {"tag", measurement.tag},
        {"value", measurement.value},
        {"Alarm", ToText(alarm)}
    };
    if (measurement.target)
        data["target"] = *measurement.target;
    if (measurement.outputs)
        data["outputs"] = *measurement.outputs;

    std::string response;
    const long status = SendNodeRedData(nodeRed, data.dump(), response, measurementsPath);
    if (status != 204)
        std::cerr << measurement.tag << ": статус обміну з Node-RED " << status << " (очікувався 204)\n";
}
