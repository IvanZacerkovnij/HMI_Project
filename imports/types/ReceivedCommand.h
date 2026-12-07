#pragma once

#include "enums/Commands.h"

#include <cstdint>
#include <optional>

struct ReceivedCommand {
    std::uint64_t id;
    std::optional<Commands> command;
    std::optional<double> target = std::nullopt;
};
