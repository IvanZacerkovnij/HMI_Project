#pragma once

#include "types/InputStates.h"

#include <modbus.h>
#include <optional>

class DigitalInput {
public:
    DigitalInput(modbus_t* modbus, int address);

    [[nodiscard]] std::optional<bool> Read() const;
    [[nodiscard]] static std::optional<InputStates> ReadAll(modbus_t* modbus);

private:
    modbus_t* modbus_;
    int address_;
};
