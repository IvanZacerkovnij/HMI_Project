#pragma once

#include <cstdint>

struct CommandResult {
    std::uint64_t id;
    const char* status;
};
