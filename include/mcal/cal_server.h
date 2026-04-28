#pragma once

#include "cal_registry.h"
#include "cal_storage.h"
#include "cal_validator.h"
#include <memory>
#include <string>
#include <thread>
#include <atomic>

namespace moss {
namespace mcal {

class CalServer : public std::enable_shared_from_this<CalServer> {
public:
    static std::shared_ptr<CalServer> create(
        uint16_t service_id = 0x8001,
        uint16_t instance_id = 0x0001);

    CalServer(uint16_t service_id, uint16_t instance_id);
    ~CalServer();

    CalServer(const CalServer&) = delete;
    CalServer& operator=(const CalServer&) = delete;

    bool init();
    void start();
    void stop();
    void destroy();

    CalRegistry& registry();
    const CalRegistry& registry() const;

    bool load_from_file(const std::string& path);
    bool save_to_file(const std::string& path);
    bool enable_auto_save(const std::string& path, int interval_sec = 60);
    void disable_auto_save();

    void set_validator(std::shared_ptr<CalValidator> validator);

    uint16_t get_service_id() const { return service_id_; }
    uint16_t get_instance_id() const { return instance_id_; }
    bool is_running() const { return running_.load(); }

private:
    void auto_save_loop();
    void register_rpc_handlers();

    uint16_t service_id_;
    uint16_t instance_id_;
    std::unique_ptr<CalRegistry> registry_;
    std::unique_ptr<CalStorage> storage_;
    std::shared_ptr<CalValidator> validator_;
    std::atomic<bool> running_;
    std::atomic<bool> auto_save_enabled_;
    std::thread auto_save_thread_;
    std::string auto_save_path_;
    int auto_save_interval_sec_;
    std::mutex mutex_;
};

using CalServerPtr = std::shared_ptr<CalServer>;

}  // namespace mcal
}  // namespace moss
