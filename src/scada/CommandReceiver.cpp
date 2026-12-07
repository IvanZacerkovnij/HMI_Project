#include "scada/CommandReceiver.h"
#include "enums/Commands.h"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {

constexpr std::uint64_t maxCommandId = 9007199254740991;

} // namespace

std::optional<ReceivedCommand> ReceiveCommand(const std::string& response) {
    const auto reply = nlohmann::json::parse(response, nullptr, false);
    const auto commands = reply.find("commands");
    if (commands == reply.end() || !commands->is_array() || commands->size() != 1 ||
        !commands->front().is_object()) {
        std::cerr << "Некоректна відповідь Node-RED з командою\n";
        return std::nullopt;
    }

    const auto& entry = commands->front();
    const auto id = entry.find("id");
    const auto name = entry.find("command");
    if (id == entry.end() || !id->is_number_unsigned() || *id == 0 || *id > maxCommandId ||
        name == entry.end() || !name->is_string()) {
        std::cerr << "Некоректний ID або назва команди Node-RED\n";
        return std::nullopt;
    }

    ReceivedCommand received{id->get<std::uint64_t>(), ParseCommand(name->get_ref<const std::string&>())};
    if (received.command == Commands::SET_PRESSURE) {
        const auto target = entry.find("target");
        if (target != entry.end() && target->is_number()) {
            const double value = target->get<double>();
            if (std::isfinite(value))
                received.target = value;
        }
    }
    return received;
}
