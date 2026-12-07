#pragma once

#include "scada/NodeRedConnection.h"
#include "types/CommandResult.h"

#include <optional>

class StationController;
struct ReceivedCommand;

class CommandService {
public:
    CommandService(nodeRed_t* nodeRed, StationController& station);

    void Poll();

private:
    const char* Execute(const ReceivedCommand& received);

    nodeRed_t* nodeRed_;
    StationController& station_;
    std::optional<CommandResult> lastResult_;
    bool resultPending_ = false;
};
