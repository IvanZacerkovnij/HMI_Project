#include "scada/NodeRedConnection.h"

#include <curl/curl.h>
#include <iostream>
#include <new>

struct nodeRed_t {
    CURL* handle;
};

namespace {

constexpr char nodeRedUrl[] = "http://127.0.0.1:1880";
constexpr char exchangePath[] = "/station/exchange";
constexpr long timeoutMs = 500;

std::size_t appendResponse(char* data, std::size_t size, std::size_t count, void* target) noexcept {
    const auto bytes = size * count;
    try {
        static_cast<std::string*>(target)->append(data, bytes);
        return bytes;
    } catch (...) {
        return 0;
    }
}

} // namespace

nodeRed_t* CreateNodeRedConnection() {
    const auto result = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (result != CURLE_OK) {
        std::cerr << "Помилка ініціалізації libcurl: " << curl_easy_strerror(result) << '\n';
        return nullptr;
    }

    if (CURL* handle = curl_easy_init()) {
        if (auto* connection = new (std::nothrow) nodeRed_t{handle})
            return connection;
        curl_easy_cleanup(handle);
    }
    curl_global_cleanup();
    std::cerr << "Не вдалося створити контекст Node-RED\n";
    return nullptr;
}

void CloseNodeRedConnection(nodeRed_t* connection) noexcept {
    if (!connection)
        return;
    curl_easy_cleanup(connection->handle);
    curl_global_cleanup();
    delete connection;
}

long SendNodeRedData(nodeRed_t* connection, const std::string& json, std::string& response, const char* path) {
    if (!connection || (path && path[0] != '/')) {
        response.clear();
        return 0;
    }

    const std::string url = std::string(nodeRedUrl) + (path ? path : exchangePath);
    curl_slist* headers = curl_slist_append(nullptr, "Content-Type: application/json");
    if (!headers) {
        std::cerr << "Не вдалося створити HTTP-заголовок для Node-RED\n";
        response.clear();
        return 0;
    }

    CURL* handle = connection->handle;
    std::string body;
    const bool configured =
        curl_easy_setopt(handle, CURLOPT_URL, url.c_str()) == CURLE_OK &&
        curl_easy_setopt(handle, CURLOPT_TIMEOUT_MS, timeoutMs) == CURLE_OK &&
        curl_easy_setopt(handle, CURLOPT_HTTPHEADER, headers) == CURLE_OK &&
        curl_easy_setopt(handle, CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(json.size())) == CURLE_OK &&
        curl_easy_setopt(handle, CURLOPT_POSTFIELDS, json.c_str()) == CURLE_OK &&
        curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, appendResponse) == CURLE_OK &&
        curl_easy_setopt(handle, CURLOPT_WRITEDATA, &body) == CURLE_OK;

    auto result = configured ? curl_easy_perform(handle) : CURLE_FAILED_INIT;
    long status = 0;
    if (result == CURLE_OK)
        result = curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status);

    curl_easy_reset(handle);
    curl_slist_free_all(headers);

    if (result != CURLE_OK) {
        std::cerr << "Помилка обміну з Node-RED: " << curl_easy_strerror(result) << '\n';
        response.clear();
        return 0;
    }

    response.swap(body);
    return status;
}
