#include "hardware/AnalogInput.h"

AnalogInput::AnalogInput(modbus_t* modbus, int address)
    : modbus_(modbus), address_(address) {}

std::optional<std::uint16_t> AnalogInput::Read() const {
    std::uint16_t raw{};
    if (modbus_read_input_registers(modbus_, address_, 1, &raw) != 1)
        return std::nullopt;
    return raw;
}
