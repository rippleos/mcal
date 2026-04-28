#pragma once

#include "cal_param.h"
#include <map>
#include <vector>
#include <mutex>
#include <functional>
#include <optional>

namespace moss {
namespace mcal {

class CalRegistry {
public:
    CalRegistry();
    ~CalRegistry();

    CalRegistry(const CalRegistry&) = delete;
    CalRegistry& operator=(const CalRegistry&) = delete;

    bool register_param(const CalParam& param);
    bool unregister_param(const std::string& key);

    bool has(const std::string& key) const;
    std::optional<CalParam> get(const std::string& key) const;
    std::vector<CalParam> get_all() const;
    std::vector<CalParam> get_by_group(const std::string& group) const;
    std::vector<std::string> get_groups() const;

    CalError set(const std::string& key, const CalValue& value,
                 const std::string& changed_by = "",
                 const std::string& reason = "");

    CalError reset(const std::string& key);
    void reset_all();

    bool lock(const std::string& key);
    bool unlock(const std::string& key);
    bool is_locked(const std::string& key) const;

    using ChangeCallback = std::function<void(const CalChange&)>;
    size_t add_watcher(const std::string& key, ChangeCallback cb);
    size_t add_global_watcher(ChangeCallback cb);
    void remove_watcher(size_t id);

    int64_t get_current_timestamp_us() const;

private:
    void notify_change(const CalChange& change);
    CalParam* get_internal(const std::string& key);

    std::map<std::string, CalParam> params_;
    std::map<std::string, std::vector<std::pair<size_t, ChangeCallback>>> watchers_;
    std::vector<std::pair<size_t, ChangeCallback>> global_watchers_;
    size_t next_watcher_id_;
    mutable std::mutex mutex_;
};

}  // namespace mcal
}  // namespace moss
