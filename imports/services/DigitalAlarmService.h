#pragma once

#include "enums/Alarms.h"
#include "scada/NodeRedConnection.h"
#include "types/DigitalAlarmContact.h"
#include "types/InputStates.h"

#include <array>
#include <optional>

class DigitalAlarmService {
public:
    explicit DigitalAlarmService(nodeRed_t* nodeRed);

    [[nodiscard]] bool Sample(const std::optional<InputStates>& inputs);
    void PublishChanges();

private:
    static constexpr std::array contacts_{
        DigitalAlarmContact{0, true, "leakage", Alarms::LEAKAGE},
        DigitalAlarmContact{1, true, "overpressure", Alarms::OVERPRESSURE}
    };

    nodeRed_t* nodeRed_;
    std::array<Alarms, contacts_.size()> alarms_{};
    std::array<std::optional<Alarms>, contacts_.size()> confirmed_{};
};
