#pragma once

#include "types/ReceivedCommand.h"

#include <optional>
#include <string>

[[nodiscard]] std::optional<ReceivedCommand> ReceiveCommand(const std::string& response);
