#include "mcal/cal_client.h"

namespace moss {
namespace mcal {

std::shared_ptr<CalClient> CalClient::create(uint16_t service_id, uint16_t instance_id) {
    return std::make_shared<CalClient>(service_id, instance_id);
}

CalClient::CalClient(uint16_t service_id, uint16_t instance_id)
    : service_id_(service_id)
    , instance_id_(instance_id)
    , connected_(false) {}

CalClient::~CalClient() {
    disconnect();
}

bool CalClient::connect() {
    std::lock_guard<std::mutex> lock(mutex_);
    connected_ = true;
    return true;
}

void CalClient::disconnect() {
    std::lock_guard<std::mutex> lock(mutex_);
    connected_ = false;
}

bool CalClient::is_connected() const {
    return connected_;
}

std::optional<CalParam> CalClient::get(const std::string& key) {
    (void)key;
    return std::nullopt;
}

std::future<std::optional<CalParam>> CalClient::async_get(const std::string& key) {
    return std::async(std::launch::async, [this, key]() {
        return get(key);
    });
}

std::vector<CalParam> CalClient::list_all() {
    return {};
}

std::vector<CalParam> CalClient::list_by_group(const std::string& group) {
    (void)group;
    return {};
}

CalError CalClient::set(const std::string& key, const CalValue& value,
                        const std::string& reason) {
    (void)key;
    (void)value;
    (void)reason;
    return CalError::RPC_ERROR;
}

std::future<CalError> CalClient::async_set(const std::string& key,
                                           const CalValue& value,
                                           const std::string& reason) {
    return std::async(std::launch::async, [this, key, value, reason]() {
        return set(key, value, reason);
    });
}

CalError CalClient::reset(const std::string& key) {
    (void)key;
    return CalError::RPC_ERROR;
}

CalError CalClient::set_batch(const std::map<std::string, CalValue>& params,
                              const std::string& reason) {
    (void)params;
    (void)reason;
    return CalError::RPC_ERROR;
}

size_t CalClient::subscribe(const std::string& key, ChangeCallback cb) {
    (void)key;
    (void)cb;
    return 0;
}

void CalClient::unsubscribe(size_t subscription_id) {
    (void)subscription_id;
}

}  // namespace mcal
}  // namespace moss
