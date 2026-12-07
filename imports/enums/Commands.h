#pragma once

#include <optional>
#include <string_view>
#include <utility>

enum class Commands {
    START_MAIN,
    STOP_MAIN,
    STOP_ALL,
    EMERGENCY_STOP,
    EMERGENCY_VENT,

    OPEN_DRAIN,
    CLOSE_DRAIN,
    CLOSE_VENT,

    MANUAL_MODE,
    AUTO_MODE,
    SET_PRESSURE,

    ACK_ALARM,
    RESET_ALARM
};

constexpr std::optional<Commands> ParseCommand(std::string_view name) noexcept {
    constexpr std::pair<std::string_view, Commands> commandNames[]{
        {"START_MAIN", Commands::START_MAIN},
        {"STOP_MAIN", Commands::STOP_MAIN},
        {"STOP_ALL", Commands::STOP_ALL},
        {"EMERGENCY_STOP", Commands::EMERGENCY_STOP},
        {"EMERGENCY_VENT", Commands::EMERGENCY_VENT},
        {"OPEN_DRAIN", Commands::OPEN_DRAIN},
        {"CLOSE_DRAIN", Commands::CLOSE_DRAIN},
        {"CLOSE_VENT", Commands::CLOSE_VENT},
        {"MANUAL_MODE", Commands::MANUAL_MODE},
        {"AUTO_MODE", Commands::AUTO_MODE},
        {"SET_PRESSURE", Commands::SET_PRESSURE},
        {"ACK_ALARM", Commands::ACK_ALARM},
        {"RESET_ALARM", Commands::RESET_ALARM}
    };

    for (const auto& [text, command] : commandNames) {
        if (name == text)
            return command;
    }
    return std::nullopt;
}
