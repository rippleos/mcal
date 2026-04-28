#include "mcal/cal_server.h"
#include "mcal/cal_storage.h"
#include <fstream>

namespace moss {
namespace mcal {

CalServerPtr CalServer::create(uint16_t service_id, uint16_t instance_id) {
    return std::make_shared<CalServer>(service_id, instance_id);
}

CalServer::CalServer(uint16_t service_id, uint16_t instance_id)
    : service_id_(service_id)
    , instance_id_(instance_id)
    , registry_(std::make_unique<CalRegistry>())
    , storage_(std::make_unique<CalStorage>())
    , running_(false)
    , auto_save_enabled_(false)
    , auto_save_interval_sec_(60) {}

CalServer::~CalServer() {
    stop();
    destroy();
}

bool CalServer::init() {
    return true;
}

void CalServer::start() {
    if (running_.exchange(true)) {
        return;
    }
}

void CalServer::stop() {
    if (!running_.exchange(false)) {
        return;
    }

    disable_auto_save();
}

void CalServer::destroy() {
    if (auto_save_enabled_.load()) {
        disable_auto_save();
    }
}

CalRegistry& CalServer::registry() {
    return *registry_;
}

const CalRegistry& CalServer::registry() const {
    return *registry_;
}

bool CalServer::load_from_file(const std::string& path) {
    return storage_->load(path, *registry_);
}

bool CalServer::save_to_file(const std::string& path) {
    return storage_->save(path, *registry_);
}

bool CalServer::enable_auto_save(const std::string& path, int interval_sec) {
    if (auto_save_enabled_.exchange(true)) {
        return true;
    }

    auto_save_path_ = path;
    auto_save_interval_sec_ = interval_sec;
    auto_save_thread_ = std::thread(&CalServer::auto_save_loop, this);

    return true;
}

void CalServer::disable_auto_save() {
    if (!auto_save_enabled_.exchange(false)) {
        return;
    }

    if (auto_save_thread_.joinable()) {
        auto_save_thread_.join();
    }
}

void CalServer::set_validator(std::shared_ptr<CalValidator> validator) {
    validator_ = std::move(validator);
}

void CalServer::auto_save_loop() {
    while (auto_save_enabled_.load()) {
        std::this_thread::sleep_for(std::chrono::seconds(auto_save_interval_sec_));

        if (!auto_save_enabled_.load()) {
            break;
        }

        if (!auto_save_path_.empty()) {
            save_to_file(auto_save_path_);
        }
    }
}

void CalServer::register_rpc_handlers() {
}

}  // namespace mcal
}  // namespace moss
