#include "mcal/cal_validator.h"
#include <chrono>

namespace moss {
namespace mcal {

CalError CalValidator::validate(const std::string& key, const CalValue& value) {
    auto it = validators_.find(key);
    if (it != validators_.end()) {
        return it->second(value);
    }
    return CalError::OK;
}

CalError CalValidator::validate_group(const std::string& group,
                                      const std::map<std::string, CalValue>& params) {
    auto it = group_validators_.find(group);
    if (it != group_validators_.end()) {
        return it->second(params);
    }
    return CalError::OK;
}

CalValidator::ValidationReport CalValidator::generate_report(const std::string& group) {
    ValidationReport report;
    report.group = group;
    report.passed = true;
    report.overall_confidence = 1.0;

    auto now = std::chrono::system_clock::now();
    auto duration = now.time_since_epoch();
    report.timestamp_us = std::chrono::duration_cast<std::chrono::microseconds>(duration).count();

    return report;
}

void CalValidator::register_validator(const std::string& key, ValidatorFunc func) {
    validators_[key] = std::move(func);
}

void CalValidator::register_group_validator(const std::string& group, GroupValidatorFunc func) {
    group_validators_[group] = std::move(func);
}

bool CalValidator::has_validator(const std::string& key) const {
    return validators_.find(key) != validators_.end();
}

bool CalValidator::has_group_validator(const std::string& group) const {
    return group_validators_.find(group) != group_validators_.end();
}

}  // namespace mcal
}  // namespace moss
