#include "services/DigitalAlarmService.h"

#include <cstddef>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {

constexpr char alertsPath[] = "/station/unpredictAlert";

} // namespace

DigitalAlarmService::DigitalAlarmService(nodeRed_t* nodeRed) : nodeRed_(nodeRed) {}

bool DigitalAlarmService::Sample(const std::optional<InputStates>& inputs) {
    if (!inputs) {
        alarms_.fill(Alarms::READ_FAILED);
        return true;
    }

    bool alarmActive = false;
    for (std::size_t i = 0; i < contacts_.size(); ++i) {
        const auto& contact = contacts_[i];
        const bool active = (*inputs)[contact.address] == contact.activeHigh;
        alarms_[i] = active ? contact.alarm : Alarms::ALARM_NONE;
        alarmActive = alarmActive || active;
    }
    return alarmActive;
}

void DigitalAlarmService::PublishChanges() {
    for (std::size_t i = 0; i < contacts_.size(); ++i) {
        const auto& contact = contacts_[i];
        const auto alarm = alarms_[i];
        auto& confirmed = confirmed_[i];
        if (confirmed == alarm)
            continue;

        const nlohmann::json data{
            {"tag", contact.tag},
            {"active", alarm != Alarms::ALARM_NONE},
            {"Alarm", ToText(alarm)}
        };
        std::string response;
        const long status = SendNodeRedData(nodeRed_, data.dump(), response, alertsPath);
        if (status == 204) {
            confirmed = alarm;
        } else {
            confirmed.reset();
            std::cerr << contact.tag << ": статус обміну з Node-RED " << status << " (очікувався 204)\n";
        }
    }
}
