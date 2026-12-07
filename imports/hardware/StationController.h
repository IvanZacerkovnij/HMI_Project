#pragma once

#include "types/InputStates.h"
#include "types/OutputStates.h"

#include <cstdint>
#include <initializer_list>
#include <modbus.h>
#include <optional>

class StationController {
public:
    enum class Result { Applied, Blocked, Unavailable, InvalidTarget, SettingsUnavailable };

    static constexpr double pressureFullScale = 10.0;

    explicit StationController(modbus_t* modbus);

    [[nodiscard]] std::optional<bool> ReadDigitalInput(int address) const;
    [[nodiscard]] std::optional<InputStates> ReadDigitalInputs() const;
    [[nodiscard]] std::optional<std::uint16_t> ReadAnalogInput(int address) const;

    [[nodiscard]] Result StartMain() const;
    [[nodiscard]] Result StopMain() const;
    [[nodiscard]] Result OpenDrain() const;
    [[nodiscard]] Result CloseDrain() const;
    [[nodiscard]] Result EmergencyVent();
    [[nodiscard]] Result FinishEmergencyVent();
    [[nodiscard]] Result StopAll();

    [[nodiscard]] Result SetPressure(double target);
    [[nodiscard]] std::optional<double> PressureTarget() const;
    [[nodiscard]] std::optional<OutputStates> Update(std::optional<double> level, std::optional<double> pressure,
                                                     bool digitalAlarmActive);
    void PollButtons(const std::optional<InputStates>& inputs);

private:
    enum class PressureMode { Automatic, Stopped, EmergencyVent };

    struct PushButton {
        bool Pressed(std::optional<bool> sample);

        std::optional<bool> previous;
        bool armed = false;
    };

    std::optional<OutputStates> ReadOutputs() const;
    Result WriteOutput(int address, bool enabled) const;
    Result EnableOutput(int address, std::initializer_list<int> requiredOff) const;
    Result DisableOutputs(std::initializer_list<int> addresses) const;
    [[nodiscard]] bool CanStartPressure() const;
    [[nodiscard]] Result ResumePressure();
    void RegulatePressure(const OutputStates& outputs) const;

    modbus_t* modbus_;
    std::optional<double> level_;
    std::optional<double> pressure_;
    double pressureTarget_;
    PressureMode pressureMode_ = PressureMode::Automatic;
    bool fillingBlocked_ = true;
    PushButton waterButton_;
    PushButton pressureButton_;
};
