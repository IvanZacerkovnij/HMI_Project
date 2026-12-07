#pragma once

#include <string>

struct nodeRed_t;

// Викликач звільняє об'єкт через CloseNodeRedConnection().
[[nodiscard]] nodeRed_t* CreateNodeRedConnection();
void CloseNodeRedConnection(nodeRed_t* connection) noexcept;

// Повертає HTTP-статус або 0, якщо обмін не відбувся.
[[nodiscard]] long SendNodeRedData(
    nodeRed_t* connection, const std::string& json, std::string& response, const char* path = nullptr
);
