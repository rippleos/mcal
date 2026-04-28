#include "mcal/cal_storage.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <nlohmann/json.hpp>

namespace moss {
namespace mcal {

namespace fs = std::filesystem;
using json = nlohmann::json;

CalStorage::CalStorage() {}

CalStorage::~CalStorage() {}

bool CalStorage::save(const std::string& path, const CalRegistry& registry) {
    json j;
    j["version"] = MCAL_VERSION;

    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    j["timestamp_us"] = std::chrono::duration_cast<std::chrono::microseconds>(duration).count();

    auto params = registry.get_all();
    json groups = json::object();

    for (const auto& param : params) {
        if (groups.find(param.group) == groups.end()) {
            groups[param.group] = json::object();
            groups[param.group]["params"] = json::object();
        }

        json p;
        p["type"] = cal_type_str(param.type);

        switch (param.type) {
            case CalParamType::INT:
                p["value"] = std::get<int64_t>(param.value);
                break;
            case CalParamType::DOUBLE:
                p["value"] = std::get<double>(param.value);
                break;
            case CalParamType::BOOL:
                p["value"] = std::get<bool>(param.value);
                break;
            case CalParamType::STRING:
                p["value"] = std::get<std::string>(param.value);
                break;
            case CalParamType::INT_ARRAY:
                p["value"] = std::get<std::vector<int64_t>>(param.value);
                break;
            case CalParamType::DOUBLE_ARRAY:
                p["value"] = std::get<std::vector<double>>(param.value);
                break;
            case CalParamType::MATRIX: {
                auto& mat = std::get<std::vector<std::vector<double>>>(param.value);
                json flat = json::array();
                for (const auto& row : mat) {
                    for (double v : row) {
                        flat.push_back(v);
                    }
                }
                p["value"] = flat;
                p["shape"] = {static_cast<int>(mat.size()),
                              mat.empty() ? 0 : static_cast<int>(mat[0].size())};
                break;
            }
        }

        p["description"] = param.description;
        p["version"] = param.version;
        p["confidence"] = param.confidence;

        if (param.constraint.has_min || param.constraint.has_max) {
            json c = json::object();
            if (param.constraint.has_min) c["min"] = param.constraint.min_value;
            if (param.constraint.has_max) c["max"] = param.constraint.max_value;
            p["constraint"] = c;
        }

        groups[param.group]["params"][param.key] = p;
    }

    j["groups"] = groups;

    std::ofstream file(path);
    if (!file.is_open()) {
        return false;
    }

    file << j.dump(2);
    return true;
}

bool CalStorage::load(const std::string& path, CalRegistry& registry) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }

    json j;
    try {
        file >> j;
    } catch (const json::parse_error&) {
        return false;
    }

    if (!j.contains("groups")) {
        return false;
    }

    for (const auto& [group_name, group_data] : j["groups"].items()) {
        if (!group_data.contains("params")) continue;

        for (const auto& [key, param_data] : group_data["params"].items()) {
            CalParam param;
            param.key = key;
            param.group = group_name;

            std::string type_str = param_data["type"];
            if (type_str == "int") param.type = CalParamType::INT;
            else if (type_str == "double") param.type = CalParamType::DOUBLE;
            else if (type_str == "bool") param.type = CalParamType::BOOL;
            else if (type_str == "string") param.type = CalParamType::STRING;
            else if (type_str == "int_array") param.type = CalParamType::INT_ARRAY;
            else if (type_str == "double_array") param.type = CalParamType::DOUBLE_ARRAY;
            else if (type_str == "matrix") param.type = CalParamType::MATRIX;

            switch (param.type) {
                case CalParamType::INT:
                    param.value = param_data["value"].get<int64_t>();
                    break;
                case CalParamType::DOUBLE:
                    param.value = param_data["value"].get<double>();
                    break;
                case CalParamType::BOOL:
                    param.value = param_data["value"].get<bool>();
                    break;
                case CalParamType::STRING:
                    param.value = param_data["value"].get<std::string>();
                    break;
                case CalParamType::INT_ARRAY:
                    param.value = param_data["value"].get<std::vector<int64_t>>();
                    break;
                case CalParamType::DOUBLE_ARRAY:
                    param.value = param_data["value"].get<std::vector<double>>();
                    break;
                case CalParamType::MATRIX: {
                    auto flat = param_data["value"].get<std::vector<double>>();
                    auto shape = param_data["shape"].get<std::vector<int>>();
                    std::vector<std::vector<double>> mat(shape[0], std::vector<double>(shape[1]));
                    for (int i = 0; i < shape[0]; ++i) {
                        for (int j = 0; j < shape[1]; ++j) {
                            mat[i][j] = flat[i * shape[1] + j];
                        }
                    }
                    param.value = mat;
                    break;
                }
            }

            if (param_data.contains("description")) {
                param.description = param_data["description"].get<std::string>();
            }
            if (param_data.contains("version")) {
                param.version = param_data["version"].get<int64_t>();
            }
            if (param_data.contains("confidence")) {
                param.confidence = param_data["confidence"].get<double>();
            }
            if (param_data.contains("constraint")) {
                auto& c = param_data["constraint"];
                if (c.contains("min")) {
                    param.constraint.has_min = true;
                    param.constraint.min_value = c["min"].get<double>();
                }
                if (c.contains("max")) {
                    param.constraint.has_max = true;
                    param.constraint.max_value = c["max"].get<double>();
                }
            }

            registry.register_param(param);
        }
    }

    return true;
}

bool CalStorage::save_version(const std::string& path, const CalRegistry& registry,
                              const std::string& version_name) {
    std::string version_path = get_version_path(path, version_name);
    fs::create_directories(fs::path(version_path).parent_path());
    return save(version_path, registry);
}

std::vector<std::string> CalStorage::list_versions(const std::string& path) {
    std::vector<std::string> versions;
    std::string versions_dir = get_versions_dir(path);

    if (!fs::exists(versions_dir)) {
        return versions;
    }

    for (const auto& entry : fs::directory_iterator(versions_dir)) {
        if (entry.path().extension() == ".json") {
            versions.push_back(entry.path().stem().string());
        }
    }

    std::sort(versions.begin(), versions.end());
    return versions;
}

bool CalStorage::load_version(const std::string& path, const std::string& version_name,
                              CalRegistry& registry) {
    std::string version_path = get_version_path(path, version_name);
    return load(version_path, registry);
}

bool CalStorage::delete_version(const std::string& path, const std::string& version_name) {
    std::string version_path = get_version_path(path, version_name);
    return fs::remove(version_path);
}

bool CalStorage::rollback(const std::string& path, int steps, CalRegistry& registry) {
    auto versions = list_versions(path);
    if (versions.empty() || steps <= 0 || static_cast<size_t>(steps) > versions.size()) {
        return false;
    }

    std::string target_version = versions[versions.size() - steps];
    return load_version(path, target_version, registry);
}

bool CalStorage::rollback_to_version(const std::string& path,
                                     const std::string& version_name,
                                     CalRegistry& registry) {
    return load_version(path, version_name, registry);
}

bool CalStorage::append_history(const std::string& path, const CalChange& change) {
    std::string history_path = get_history_path(path);

    json j;
    j["key"] = change.key;
    j["old_version"] = change.old_version;
    j["new_version"] = change.new_version;
    j["timestamp_us"] = change.timestamp_us;
    j["changed_by"] = change.changed_by;
    j["reason"] = change.reason;

    auto value_to_json = [](const CalValue& val) -> json {
        if (std::holds_alternative<int64_t>(val)) {
            return json{{"type", "int"}, {"value", std::get<int64_t>(val)}};
        } else if (std::holds_alternative<double>(val)) {
            return json{{"type", "double"}, {"value", std::get<double>(val)}};
        } else if (std::holds_alternative<bool>(val)) {
            return json{{"type", "bool"}, {"value", std::get<bool>(val)}};
        } else if (std::holds_alternative<std::string>(val)) {
            return json{{"type", "string"}, {"value", std::get<std::string>(val)}};
        } else if (std::holds_alternative<std::vector<int64_t>>(val)) {
            return json{{"type", "int_array"}, {"value", std::get<std::vector<int64_t>>(val)}};
        } else if (std::holds_alternative<std::vector<double>>(val)) {
            return json{{"type", "double_array"}, {"value", std::get<std::vector<double>>(val)}};
        }
        return json{{"type", "unknown"}, {"value", nullptr}};
    };

    j["old_value"] = value_to_json(change.old_value);
    j["new_value"] = value_to_json(change.new_value);

    std::ofstream file(history_path, std::ios::app);
    if (!file.is_open()) {
        return false;
    }

    file << j.dump() << "\n";
    return true;
}

std::vector<CalChange> CalStorage::get_history(const std::string& path,
                                               const std::string& key,
                                               int max_entries) {
    std::vector<CalChange> history;
    std::string history_path = get_history_path(path);

    std::ifstream file(history_path);
    if (!file.is_open()) {
        return history;
    }

    std::string line;
    std::vector<std::string> lines;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }

    int count = 0;
    for (auto it = lines.rbegin(); it != lines.rend() && count < max_entries; ++it, ++count) {
        try {
            json j = json::parse(*it);

            if (!key.empty() && j["key"].get<std::string>() != key) {
                continue;
            }

            CalChange change;
            change.key = j["key"].get<std::string>();
            change.old_version = j["old_version"].get<int64_t>();
            change.new_version = j["new_version"].get<int64_t>();
            change.timestamp_us = j["timestamp_us"].get<int64_t>();
            change.changed_by = j["changed_by"].get<std::string>();
            change.reason = j["reason"].get<std::string>();

            auto json_to_value = [](const json& jv) -> CalValue {
                std::string type = jv["type"].get<std::string>();
                if (type == "int") return jv["value"].get<int64_t>();
                if (type == "double") return jv["value"].get<double>();
                if (type == "bool") return jv["value"].get<bool>();
                if (type == "string") return jv["value"].get<std::string>();
                if (type == "int_array") return jv["value"].get<std::vector<int64_t>>();
                if (type == "double_array") return jv["value"].get<std::vector<double>>();
                return int64_t(0);
            };

            if (j.contains("old_value")) {
                change.old_value = json_to_value(j["old_value"]);
            }
            if (j.contains("new_value")) {
                change.new_value = json_to_value(j["new_value"]);
            }

            history.push_back(change);
        } catch (const json::parse_error&) {
            continue;
        }
    }

    return history;
}

bool CalStorage::exists(const std::string& path) const {
    return fs::exists(path);
}

std::string CalStorage::get_version_path(const std::string& base_path,
                                         const std::string& version_name) const {
    return get_versions_dir(base_path) + "/" + version_name + ".json";
}

std::string CalStorage::get_history_path(const std::string& base_path) const {
    fs::path p(base_path);
    return (p.parent_path() / "history.jsonl").string();
}

std::string CalStorage::get_versions_dir(const std::string& base_path) const {
    fs::path p(base_path);
    return (p.parent_path() / "versions").string();
}

}  // namespace mcal
}  // namespace moss
