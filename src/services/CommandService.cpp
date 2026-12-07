#include "services/CommandService.h"
#include "hardware/StationController.h"
#include "scada/CommandReceiver.h"
#include "scada/CommandSender.h"

#include <iostream>

namespace {

const char* ToStatus(StationController::Result result) {
    switch (result) {
    case StationController::Result::Applied: return "accepted";
    case StationController::Result::Blocked: return "blocked";
    case StationController::Result::Unavailable: return "unavailable";
    case StationController::Result::InvalidTarget: return "invalid_target";
    case StationController::Result::SettingsUnavailable: return "settings_unavailable";
    }
    return "unavailable";
}

} // namespace

CommandService::CommandService(nodeRed_t* nodeRed, StationController& station)
    : nodeRed_(nodeRed), station_(station) {}

void CommandService::Poll() {
    std::string response;
    const long status = SendCommandRequest(nodeRed_, resultPending_ ? lastResult_ : std::nullopt, response);
    if (status == 204) {
        resultPending_ = false;
        return;
    }
    if (status != 200) {
        std::cerr << "Команди: статус обміну з Node-RED " << status << '\n';
        return;
    }

    const auto received = ReceiveCommand(response);
    if (!received)
        return;

    resultPending_ = true;
    if (lastResult_ && lastResult_->id == received->id)
        return;

    lastResult_ = CommandResult{received->id, Execute(*received)};
}

const char* CommandService::Execute(const ReceivedCommand& received) {
    if (!received.command)
        return "unknown_command";

    switch (*received.command) {
    case Commands::START_MAIN: return ToStatus(station_.StartMain());
    case Commands::STOP_MAIN: return ToStatus(station_.StopMain());
    case Commands::OPEN_DRAIN: return ToStatus(station_.OpenDrain());
    case Commands::CLOSE_DRAIN: return ToStatus(station_.CloseDrain());
    case Commands::CLOSE_VENT: return ToStatus(station_.FinishEmergencyVent());
    case Commands::EMERGENCY_VENT: return ToStatus(station_.EmergencyVent());
    case Commands::SET_PRESSURE:
        return received.target ? ToStatus(station_.SetPressure(*received.target)) : "invalid_target";
    case Commands::STOP_ALL:
    case Commands::EMERGENCY_STOP:
        return ToStatus(station_.StopAll());
    case Commands::ACK_ALARM:
        // Node-RED marks the alarm events covered by this command in its journal.
        return "accepted";
    case Commands::MANUAL_MODE:
    case Commands::AUTO_MODE:
    case Commands::RESET_ALARM:
        return "not_implemented";
    }
    return "unknown_command";
}
