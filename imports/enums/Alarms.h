#pragma once

enum class Alarms {
    ALARM_NONE = 0,
    LT_WIRE_BREAK = 1,
    PT_WIRE_BREAK = 2,
    READ_FAILED = 3,
    OUT_OF_RANGE = 4,
    LEAKAGE = 5,
    OVERPRESSURE = 6
};

constexpr const char* ToText(Alarms alarm) noexcept {
    switch (alarm) {
    case Alarms::ALARM_NONE: return "ALARM_NONE";
    case Alarms::LT_WIRE_BREAK: return "LT_WIRE_BREAK";
    case Alarms::PT_WIRE_BREAK: return "PT_WIRE_BREAK";
    case Alarms::READ_FAILED: return "READ_FAILED";
    case Alarms::OUT_OF_RANGE: return "OUT_OF_RANGE";
    case Alarms::LEAKAGE: return "LEAKAGE";
    case Alarms::OVERPRESSURE: return "OVERPRESSURE";
    }
    return "";
}
