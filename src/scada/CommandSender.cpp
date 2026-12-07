#include "scada/CommandSender.h"

#include <nlohmann/json.hpp>

namespace {

constexpr char commandsPath[] = "/station/commands";
using Json = nlohmann::json;

} // namespace

long SendCommandRequest(
    nodeRed_t* nodeRed, const std::optional<CommandResult>& result, std::string& response
) {
    Json results = Json::array();
    if (result)
        results.push_back({{"id", result->id}, {"status", result->status}});

    const Json request{{"command_results", results}};
    return SendNodeRedData(nodeRed, request.dump(), response, commandsPath);
}
