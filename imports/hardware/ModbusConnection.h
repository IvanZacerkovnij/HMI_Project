#pragma once

#include <modbus.h>

// Викликач закриває з'єднання через modbus_close() і звільняє його через modbus_free().
[[nodiscard]] modbus_t* CreateConnection();
