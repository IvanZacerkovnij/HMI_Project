#include "hardware/ModbusConnection.h"
#include "hardware/StationController.h"
#include "scada/NodeRedConnection.h"
#include "services/CommandService.h"
#include "services/DigitalAlarmService.h"
#include "services/LevelService.h"
#include "services/PressureService.h"

#include <chrono>
#include <csignal>
#include <thread>

namespace {

volatile std::sig_atomic_t stopping = 0;

void stop(int) {
    stopping = 1;
}

} // namespace

void clear_Modbus(modbus_t* modbus){
    modbus_close(modbus);
    modbus_free(modbus);
}

void clear_NodeRed(nodeRed_t* nodeRed){
    CloseNodeRedConnection(nodeRed);
}

void shutdown(modbus_t* modbus, nodeRed_t* nodeRed){
    clear_Modbus(modbus);
    clear_NodeRed(nodeRed);
}

int main() {
    std::signal(SIGINT, stop);
    std::signal(SIGTERM, stop);

    modbus_t* modbus = CreateConnection();
    if(modbus == nullptr) return 1;

    nodeRed_t* nodeRed = CreateNodeRedConnection();
    if(nodeRed == nullptr){
        clear_Modbus(modbus);
        return 1;
    }

    StationController station(modbus);
    DigitalAlarmService digitalAlarms(nodeRed);
    CommandService commands(nodeRed, station);
    constexpr auto commandPeriod = std::chrono::milliseconds{100};
    constexpr auto telemetryPeriod = std::chrono::seconds{1};
    auto nextTelemetry = std::chrono::steady_clock::now();
    std::optional<OutputStates> lastPublishedOutputs;
    std::optional<double> lastPublishedTarget;
    while (!stopping) {
        const auto cycleStart = std::chrono::steady_clock::now();
        const auto level = ReadLevel(station);
        const auto pressure = ReadPressure(station);
        const auto inputs = station.ReadDigitalInputs();
        const bool digitalAlarmActive = digitalAlarms.Sample(inputs);
        const auto outputs = station.Update(level.value, pressure.value, digitalAlarmActive);
        station.PollButtons(inputs);
        commands.Poll();
        digitalAlarms.PublishChanges();
        const auto target = station.PressureTarget();
        const bool telemetryDue = cycleStart >= nextTelemetry;
        if (telemetryDue || outputs != lastPublishedOutputs || target != lastPublishedTarget) {
            PublishPressure(pressure, target, outputs, nodeRed);
            lastPublishedOutputs = outputs;
            lastPublishedTarget = target;
        }
        if (telemetryDue) {
            PublishLevel(level, nodeRed);
            nextTelemetry = cycleStart + telemetryPeriod;
        }
        std::this_thread::sleep_until(cycleStart + commandPeriod);
    }

    (void)station.StopAll();
    shutdown(modbus, nodeRed);
    return 0;
}
