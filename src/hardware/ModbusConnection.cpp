#include "hardware/ModbusConnection.h"

#include <cerrno>
#include <cstdint>
#include <iostream>

namespace {

constexpr int unitId = 1;

modbus_t* tryUsb() {
    constexpr char device[] = "/dev/cu.usbserial-1140";
    constexpr int baud = 9600;
    constexpr int ai1Address = 0;
    constexpr std::uint32_t responseTimeoutUs = 200000;

    modbus_t* connection = modbus_new_rtu(device, baud, 'N', 8, 1); // 8N1
    if (!connection) {
        const int error = errno;
        std::cerr << "Помилка створення контексту Modbus RTU: " << modbus_strerror(error) << '\n';
        return nullptr;
    }

    const bool opened = modbus_set_slave(connection, unitId) == 0 &&
                        modbus_set_response_timeout(connection, 0, responseTimeoutUs) == 0 &&
                        modbus_set_byte_timeout(connection, 0, 0) == 0 &&
                        modbus_connect(connection) == 0;

    std::uint16_t ai1{};
    const bool responded = opened && modbus_read_input_registers(connection, ai1Address, 1, &ai1) == 1;
    if (!responded) {
        const int error = errno;
        if (opened)
            modbus_close(connection);
        modbus_free(connection);
        std::cerr << "Не вдалося підключитися через USB " << device
                  << ": " << modbus_strerror(error) << '\n';
        return nullptr;
    }

    std::cout << "Підключено до Modbus RTU через USB " << device << '\n';
    return connection;
}

modbus_t* tryTcp() {
    constexpr char host[] = "127.0.0.1";
    constexpr int port = 5020;

    modbus_t* connection = modbus_new_tcp(host, port);
    if (!connection) {
        const int error = errno;
        std::cerr << "Помилка створення контексту Modbus TCP: " << modbus_strerror(error) << '\n';
        return nullptr;
    }

    if (modbus_set_slave(connection, unitId) == -1 || modbus_connect(connection) == -1) {
        const int error = errno;
        std::cerr << "Не вдалося підключитися до " << host << ':' << port
                  << ": " << modbus_strerror(error) << '\n';
        modbus_free(connection);
        return nullptr;
    }

    std::cout << "Підключено до Modbus TCP " << host << ':' << port << '\n';
    return connection;
}

} // namespace

modbus_t* CreateConnection() {
    if (modbus_t* connection = tryUsb())
        return connection;
    return tryTcp();
}
