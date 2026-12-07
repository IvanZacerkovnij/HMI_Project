#pragma once

#include <cstdint>
#include <modbus.h>
#include <optional>

class AnalogInput {
public:
    AnalogInput(modbus_t* modbus, int address);

    [[nodiscard]] std::optional<std::uint16_t> Read() const;

private:
    modbus_t* modbus_;
    int address_;
};
