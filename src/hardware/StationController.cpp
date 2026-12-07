#include "hardware/StationController.h"
#include "hardware/AnalogInput.h"
#include "hardware/DigitalInput.h"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <unistd.h>
#include <utility>

namespace {

constexpr int mainOutput = 0;     // DO1
constexpr int drainOutput = 1;    // DO2
constexpr int pressureOutput = 2; // DO3
constexpr int ventOutput = 3;     // DO4
constexpr int waterButtonInput = 2;    // DI3
constexpr int pressureButtonInput = 3; // DI4
constexpr double emptyLevel = 0.0;
constexpr double fullLevel = 100.0;
constexpr double pressureTolerance = 0.05;
constexpr double minPressureTarget = 0.1;
constexpr double pressureLimit = 7.0;
constexpr double pressureStoppingMargin = 0.15;
constexpr double defaultPressureTarget = 5.0;
constexpr char pressureTargetPath[] = ".station-pressure-target";

bool ValidPressureTarget(double target) {
    return std::isfinite(target) && target >= minPressureTarget && target <= pressureLimit;
}

double LoadPressureTarget() {
    std::ifstream file(pressureTargetPath);
    double target{};
    if (file >> target && std::isfinite(target) && target >= minPressureTarget)
        return std::min(target, pressureLimit);
    return defaultPressureTarget;
}

bool SavePressureTarget(double target) {
    const auto temporaryTargetPath = std::string(pressureTargetPath) + "." + std::to_string(getpid()) + ".tmp";
    std::ofstream file(temporaryTargetPath);
    file.precision(std::numeric_limits<double>::max_digits10);
    file << target << '\n';
    file.close();
    if (file && std::rename(temporaryTargetPath.c_str(), pressureTargetPath) == 0)
        return true;

    std::remove(temporaryTargetPath.c_str());
    std::cerr << "Не вдалося зберегти уставку тиску\n";
    return false;
}

} // namespace

StationController::StationController(modbus_t* modbus)
    : modbus_(modbus), pressureTarget_(LoadPressureTarget()) {}

std::optional<bool> StationController::ReadDigitalInput(int address) const {
    return DigitalInput(modbus_, address).Read();
}

std::optional<InputStates> StationController::ReadDigitalInputs() const {
    return DigitalInput::ReadAll(modbus_);
}

std::optional<std::uint16_t> StationController::ReadAnalogInput(int address) const {
    return AnalogInput(modbus_, address).Read();
}

StationController::Result StationController::StartMain() const {
    if (fillingBlocked_ || !level_ || *level_ >= fullLevel)
        return Result::Blocked;
    return EnableOutput(mainOutput, {drainOutput, ventOutput});
}

StationController::Result StationController::StopMain() const {
    return WriteOutput(mainOutput, false);
}

StationController::Result StationController::OpenDrain() const {
    if (level_ && *level_ <= emptyLevel)
        return Result::Blocked;
    return EnableOutput(drainOutput, {mainOutput, pressureOutput, ventOutput});
}

StationController::Result StationController::CloseDrain() const {
    return WriteOutput(drainOutput, false);
}

StationController::Result StationController::EmergencyVent() {
    pressureMode_ = PressureMode::Stopped;
    const auto stopped = DisableOutputs({pressureOutput, mainOutput, drainOutput});
    if (stopped != Result::Applied)
        return stopped;

    const auto opened = EnableOutput(ventOutput, {mainOutput, pressureOutput, drainOutput});
    if (opened == Result::Applied)
        pressureMode_ = PressureMode::EmergencyVent;
    return opened;
}

StationController::Result StationController::FinishEmergencyVent() {
    if (pressureMode_ != PressureMode::EmergencyVent)
        return Result::Blocked;

    const auto closed = WriteOutput(ventOutput, false);
    if (closed == Result::Applied)
        pressureMode_ = PressureMode::Automatic;
    return closed;
}

StationController::Result StationController::StopAll() {
    pressureMode_ = PressureMode::Stopped;
    return DisableOutputs({mainOutput, pressureOutput, drainOutput, ventOutput});
}

StationController::Result StationController::SetPressure(double target) {
    if (!ValidPressureTarget(target))
        return Result::InvalidTarget;
    if (!CanStartPressure())
        return Result::Blocked;
    if (!SavePressureTarget(target))
        return Result::SettingsUnavailable;

    pressureTarget_ = target;
    return ResumePressure();
}

bool StationController::CanStartPressure() const {
    return !fillingBlocked_ && pressureMode_ != PressureMode::EmergencyVent;
}

StationController::Result StationController::ResumePressure() {
    if (!CanStartPressure())
        return Result::Blocked;

    pressureMode_ = PressureMode::Automatic;
    return Result::Applied;
}

std::optional<double> StationController::PressureTarget() const {
    if (pressureMode_ != PressureMode::Automatic)
        return std::nullopt;
    return pressureTarget_;
}

std::optional<OutputStates> StationController::Update(std::optional<double> level, std::optional<double> pressure,
                                                       bool digitalAlarmActive) {
    level_ = level;
    pressure_ = pressure;
    fillingBlocked_ = digitalAlarmActive || !level || !pressure;

    const auto outputs = ReadOutputs();
    if (!outputs) {
        if (fillingBlocked_)
            (void)DisableOutputs({mainOutput, pressureOutput});
        return std::nullopt;
    }

    auto current = *outputs;
    if (current[mainOutput] && (fillingBlocked_ || *level_ >= fullLevel)) {
        if (WriteOutput(mainOutput, false) == Result::Applied)
            current[mainOutput] = false;
    }
    if (current[drainOutput] && level_ && *level_ <= emptyLevel) {
        if (CloseDrain() == Result::Applied)
            current[drainOutput] = false;
    }

    if (pressureMode_ == PressureMode::Automatic) {
        RegulatePressure(current);
    } else {
        if (current[pressureOutput])
            WriteOutput(pressureOutput, false);
        if (current[ventOutput] && pressureMode_ != PressureMode::EmergencyVent)
            WriteOutput(ventOutput, false);
    }
    return outputs;
}

void StationController::RegulatePressure(const OutputStates& outputs) const {
    const double target = pressureTarget_;
    const double boostCutoff = std::min(target, pressureLimit - pressureStoppingMargin);
    const double ventThreshold = std::min(target * (1.0 + pressureTolerance), pressureLimit);
    const bool canAdjust = pressure_.has_value() && !outputs[drainOutput];
    const bool boost = canAdjust && !fillingBlocked_ && *pressure_ < boostCutoff &&
                       (outputs[pressureOutput] || *pressure_ < target * (1.0 - pressureTolerance));
    const bool vent = canAdjust && (*pressure_ > ventThreshold ||
                                   (outputs[ventOutput] && *pressure_ > target));

    const bool boostStopped = boost || !outputs[pressureOutput] || WriteOutput(pressureOutput, false) == Result::Applied;
    const bool ventClosed = vent || !outputs[ventOutput] || WriteOutput(ventOutput, false) == Result::Applied;
    if (!boostStopped || !ventClosed)
        return;

    if (boost && !outputs[pressureOutput])
        WriteOutput(pressureOutput, true);
    if (vent && !outputs[ventOutput]) {
        if (!outputs[mainOutput] || WriteOutput(mainOutput, false) == Result::Applied)
            WriteOutput(ventOutput, true);
    }
}

bool StationController::PushButton::Pressed(std::optional<bool> sample) {
    const bool stable = sample == previous;
    previous = sample;
    if (!sample) {
        armed = false;
        return false;
    }
    if (!stable)
        return false;
    if (!*sample) {
        armed = true;
        return false;
    }
    return std::exchange(armed, false);
}

void StationController::PollButtons(const std::optional<InputStates>& inputs) {
    const auto water = inputs ? std::optional{(*inputs)[waterButtonInput]} : std::nullopt;
    const auto pressure = inputs ? std::optional{(*inputs)[pressureButtonInput]} : std::nullopt;
    if (waterButton_.Pressed(water))
        (void)StartMain();
    if (pressureButton_.Pressed(pressure))
        (void)ResumePressure();
}

StationController::Result StationController::WriteOutput(int address, bool enabled) const {
    if (modbus_write_bit(modbus_, address, enabled) == 1)
        return Result::Applied;

    const int error = errno;
    std::cerr << "Modbus DO" << address + 1 << ": " << modbus_strerror(error) << '\n';
    return Result::Unavailable;
}

std::optional<OutputStates> StationController::ReadOutputs() const {
    std::array<std::uint8_t, std::tuple_size_v<OutputStates>> coils{};
    const int count = static_cast<int>(coils.size());
    if (modbus_read_bits(modbus_, mainOutput, count, coils.data()) != count) {
        const int error = errno;
        std::cerr << "Помилка читання виходів Modbus: " << modbus_strerror(error) << '\n';
        return std::nullopt;
    }
    OutputStates outputs{};
    std::transform(coils.begin(), coils.end(), outputs.begin(), [](std::uint8_t coil) { return coil != 0; });
    return outputs;
}

StationController::Result StationController::EnableOutput(int address, std::initializer_list<int> requiredOff) const {
    const auto outputs = ReadOutputs();
    if (!outputs)
        return Result::Unavailable;

    for (int output : requiredOff) {
        if ((*outputs)[output] != 0)
            return Result::Blocked;
    }
    return WriteOutput(address, true);
}

StationController::Result StationController::DisableOutputs(std::initializer_list<int> addresses) const {
    auto result = Result::Applied;
    for (int address : addresses) {
        if (WriteOutput(address, false) == Result::Unavailable)
            result = Result::Unavailable;
    }
    return result;
}
