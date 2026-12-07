#include "hardware/DigitalInput.h"

#include <algorithm>
#include <cstdint>

DigitalInput::DigitalInput(modbus_t* modbus, int address)
    : modbus_(modbus), address_(address) {}

std::optional<bool> DigitalInput::Read() const {
    std::uint8_t raw{};
    if (modbus_read_input_bits(modbus_, address_, 1, &raw) != 1)
        return std::nullopt;
    return raw != 0;
}

std::optional<InputStates> DigitalInput::ReadAll(modbus_t* modbus) {
    constexpr int firstInput = 0;
    std::array<std::uint8_t, std::tuple_size_v<InputStates>> bits{};
    const auto count = static_cast<int>(bits.size());
    if (modbus_read_input_bits(modbus, firstInput, count, bits.data()) != count)
        return std::nullopt;

    InputStates inputs{};
    std::transform(bits.begin(), bits.end(), inputs.begin(), [](std::uint8_t bit) { return bit != 0; });
    return inputs;
}
