#include "mcal/cal_registry.h"
#include <chrono>
#include <algorithm>

namespace moss {
namespace mcal {

CalRegistry::CalRegistry() : next_watcher_id_(1) {}

CalRegistry::~CalRegistry() {}

bool CalRegistry::register_param(const CalParam& param) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (params_.find(param.key) != params_.end()) {
        return false;
    }

    CalParam p = param;
    p.version = 1;
    p.timestamp_us = get_current_timestamp_us();
    params_[param.key] = p;
    return true;
}

bool CalRegistry::unregister_param(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    return params_.erase(key) > 0;
}

bool CalRegistry::has(const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return params_.find(key) != params_.end();
}

std::optional<CalParam> CalRegistry::get(const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = params_.find(key);
    if (it == params_.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<CalParam> CalRegistry::get_all() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<CalParam> result;
    result.reserve(params_.size());
    for (const auto& [key, param] : params_) {
        result.push_back(param);
    }
    return result;
}

std::vector<CalParam> CalRegistry::get_by_group(const std::string& group) const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<CalParam> result;
    for (const auto& [key, param] : params_) {
        if (param.group == group) {
            result.push_back(param);
        }
    }
    return result;
}

std::vector<std::string> CalRegistry::get_groups() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> groups;
    for (const auto& [key, param] : params_) {
        if (std::find(groups.begin(), groups.end(), param.group) == groups.end()) {
            groups.push_back(param.group);
        }
    }
    return groups;
}

CalError CalRegistry::set(const std::string& key, const CalValue& value,
                          const std::string& changed_by,
                          const std::string& reason) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = params_.find(key);
    if (it == params_.end()) {
        return CalError::PARAM_NOT_FOUND;
    }

    CalParam& param = it->second;

    if (param.is_locked()) {
        return CalError::LOCKED;
    }

    if (!param.check_constraint(value)) {
        return CalError::CONSTRAINT_VIOLATION;
    }

    CalChange change;
    change.key = key;
    change.old_value = param.value;
    change.new_value = value;
    change.old_version = param.version;
    change.new_version = param.version + 1;
    change.timestamp_us = get_current_timestamp_us();
    change.changed_by = changed_by;
    change.reason = reason;

    param.value = value;
    param.version = change.new_version;
    param.timestamp_us = change.timestamp_us;
    param.status = CalStatus::OK;

    notify_change(change);

    return CalError::OK;
}

CalError CalRegistry::reset(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);

    auto it = params_.find(key);
    if (it == params_.end()) {
        return CalError::PARAM_NOT_FOUND;
    }

    CalParam& param = it->second;

    if (param.is_locked()) {
        return CalError::LOCKED;
    }

    CalChange change;
    change.key = key;
    change.old_value = param.value;
    change.new_value = param.default_value;
    change.old_version = param.version;
    change.new_version = param.version + 1;
    change.timestamp_us = get_current_timestamp_us();
    change.changed_by = "system";
    change.reason = "reset to default";

    param.value = param.default_value;
    param.version = change.new_version;
    param.timestamp_us = change.timestamp_us;

    notify_change(change);

    return CalError::OK;
}

void CalRegistry::reset_all() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [key, param] : params_) {
        if (!param.is_locked()) {
            param.value = param.default_value;
            param.version++;
            param.timestamp_us = get_current_timestamp_us();
        }
    }
}

bool CalRegistry::lock(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = params_.find(key);
    if (it == params_.end()) {
        return false;
    }
    it->second.set_locked(true);
    return true;
}

bool CalRegistry::unlock(const std::string& key) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = params_.find(key);
    if (it == params_.end()) {
        return false;
    }
    it->second.set_locked(false);
    return true;
}

bool CalRegistry::is_locked(const std::string& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = params_.find(key);
    if (it == params_.end()) {
        return false;
    }
    return it->second.is_locked();
}

size_t CalRegistry::add_watcher(const std::string& key, ChangeCallback cb) {
    std::lock_guard<std::mutex> lock(mutex_);
    size_t id = next_watcher_id_++;
    watchers_[key].emplace_back(id, std::move(cb));
    return id;
}

size_t CalRegistry::add_global_watcher(ChangeCallback cb) {
    std::lock_guard<std::mutex> lock(mutex_);
    size_t id = next_watcher_id_++;
    global_watchers_.emplace_back(id, std::move(cb));
    return id;
}

void CalRegistry::remove_watcher(size_t id) {
    std::lock_guard<std::mutex> lock(mutex_);

    for (auto& [key, vec] : watchers_) {
        vec.erase(std::remove_if(vec.begin(), vec.end(),
            [id](const auto& p) { return p.first == id; }), vec.end());
    }

    global_watchers_.erase(
        std::remove_if(global_watchers_.begin(), global_watchers_.end(),
            [id](const auto& p) { return p.first == id; }),
        global_watchers_.end());
}

int64_t CalRegistry::get_current_timestamp_us() const {
    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    return std::chrono::duration_cast<std::chrono::microseconds>(duration).count();
}

void CalRegistry::notify_change(const CalChange& change) {
    for (const auto& [id, cb] : global_watchers_) {
        cb(change);
    }

    auto it = watchers_.find(change.key);
    if (it != watchers_.end()) {
        for (const auto& [id, cb] : it->second) {
            cb(change);
        }
    }
}

CalParam* CalRegistry::get_internal(const std::string& key) {
    auto it = params_.find(key);
    return it != params_.end() ? &it->second : nullptr;
}

}  // namespace mcal
}  // namespace moss
