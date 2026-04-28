#pragma once

#include "cal_param.h"
#include <memory>
#include <string>
#include <future>
#include <map>
#include <functional>
#include <optional>

namespace moss {
namespace mcal {

class CalClient {
public:
    static std::shared_ptr<CalClient> create(
        uint16_t service_id = 0x8001,
        uint16_t instance_id = 0x0001);

    CalClient(uint16_t service_id, uint16_t instance_id);
    ~CalClient();

    CalClient(const CalClient&) = delete;
    CalClient& operator=(const CalClient&) = delete;

    bool connect();
    void disconnect();
    bool is_connected() const;

    std::optional<CalParam> get(const std::string& key);
    std::future<std::optional<CalParam>> async_get(const std::string& key);
    std::vector<CalParam> list_all();
    std::vector<CalParam> list_by_group(const std::string& group);

    CalError set(const std::string& key, const CalValue& value,
                 const std::string& reason = "");
    std::future<CalError> async_set(const std::string& key,
                                     const CalValue& value,
                                     const std::string& reason = "");

    CalError reset(const std::string& key);

    CalError set_batch(const std::map<std::string, CalValue>& params,
                       const std::string& reason = "");

    using ChangeCallback = std::function<void(const CalChange&)>;
    size_t subscribe(const std::string& key, ChangeCallback cb);
    void unsubscribe(size_t subscription_id);

    template<typename T>
    std::optional<T> get_value(const std::string& key);

    template<typename T>
    CalError set_value(const std::string& key, const T& value,
                       const std::string& reason = "");

    uint16_t get_service_id() const { return service_id_; }
    uint16_t get_instance_id() const { return instance_id_; }

private:
    uint16_t service_id_;
    uint16_t instance_id_;
    bool connected_;
    std::mutex mutex_;
};

using CalClientPtr = std::shared_ptr<CalClient>;

template<typename T>
std::optional<T> CalClient::get_value(const std::string& key) {
    auto param = get(key);
    if (!param) return std::nullopt;

    if constexpr (std::is_same_v<T, int64_t>) {
        if (param->type == CalParamType::INT) {
            return std::get<int64_t>(param->value);
        }
    } else if constexpr (std::is_same_v<T, double>) {
        if (param->type == CalParamType::DOUBLE) {
            return std::get<double>(param->value);
        }
    } else if constexpr (std::is_same_v<T, bool>) {
        if (param->type == CalParamType::BOOL) {
            return std::get<bool>(param->value);
        }
    } else if constexpr (std::is_same_v<T, std::string>) {
        if (param->type == CalParamType::STRING) {
            return std::get<std::string>(param->value);
        }
    } else if constexpr (std::is_same_v<T, std::vector<int64_t>>) {
        if (param->type == CalParamType::INT_ARRAY) {
            return std::get<std::vector<int64_t>>(param->value);
        }
    } else if constexpr (std::is_same_v<T, std::vector<double>>) {
        if (param->type == CalParamType::DOUBLE_ARRAY) {
            return std::get<std::vector<double>>(param->value);
        }
    }
    return std::nullopt;
}

template<typename T>
CalError CalClient::set_value(const std::string& key, const T& value,
                               const std::string& reason) {
    CalValue cal_val;
    if constexpr (std::is_same_v<T, int64_t>) {
        cal_val = value;
    } else if constexpr (std::is_same_v<T, double>) {
        cal_val = value;
    } else if constexpr (std::is_same_v<T, bool>) {
        cal_val = value;
    } else if constexpr (std::is_same_v<T, std::string>) {
        cal_val = value;
    } else if constexpr (std::is_same_v<T, std::vector<int64_t>>) {
        cal_val = value;
    } else if constexpr (std::is_same_v<T, std::vector<double>>) {
        cal_val = value;
    } else {
        return CalError::INVALID_VALUE;
    }
    return set(key, cal_val, reason);
}

}  // namespace mcal
}  // namespace moss
