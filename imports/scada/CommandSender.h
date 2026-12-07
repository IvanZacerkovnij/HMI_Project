#pragma once

#include "scada/NodeRedConnection.h"
#include "types/CommandResult.h"

#include <optional>
#include <string>

[[nodiscard]] long SendCommandRequest(
    nodeRed_t* nodeRed, const std::optional<CommandResult>& result, std::string& response
);
