#pragma once

#include "cal_param.h"
#include "cal_registry.h"
#include <string>
#include <vector>

namespace moss {
namespace mcal {

class CalStorage {
public:
    CalStorage();
    ~CalStorage();

    bool save(const std::string& path, const CalRegistry& registry);
    bool load(const std::string& path, CalRegistry& registry);

    bool save_version(const std::string& path, const CalRegistry& registry,
                      const std::string& version_name);
    std::vector<std::string> list_versions(const std::string& path);
    bool load_version(const std::string& path, const std::string& version_name,
                      CalRegistry& registry);
    bool delete_version(const std::string& path, const std::string& version_name);

    bool rollback(const std::string& path, int steps, CalRegistry& registry);
    bool rollback_to_version(const std::string& path,
                             const std::string& version_name,
                             CalRegistry& registry);

    bool append_history(const std::string& path, const CalChange& change);
    std::vector<CalChange> get_history(const std::string& path,
                                       const std::string& key = "",
                                       int max_entries = 100);

    bool exists(const std::string& path) const;

private:
    std::string get_version_path(const std::string& base_path,
                                  const std::string& version_name) const;
    std::string get_history_path(const std::string& base_path) const;
    std::string get_versions_dir(const std::string& base_path) const;
};

}  // namespace mcal
}  // namespace moss
