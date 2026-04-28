#pragma once

#include "cal_param.h"
#include <string>
#include <map>
#include <functional>
#include <vector>
#include <memory>

namespace moss {
namespace mcal {

class CalValidator {
public:
    virtual ~CalValidator() = default;

    virtual CalError validate(const std::string& key, const CalValue& value);

    virtual CalError validate_group(const std::string& group,
                                    const std::map<std::string, CalValue>& params);

    struct ValidationReport {
        std::string group;
        bool passed;
        std::vector<std::string> errors;
        std::vector<std::string> warnings;
        double overall_confidence;
        int64_t timestamp_us;

        ValidationReport() : passed(true), overall_confidence(0.0), timestamp_us(0) {}
    };

    virtual ValidationReport generate_report(const std::string& group);

    using ValidatorFunc = std::function<CalError(const CalValue&)>;
    void register_validator(const std::string& key, ValidatorFunc func);

    using GroupValidatorFunc = std::function<CalError(const std::map<std::string, CalValue>&)>;
    void register_group_validator(const std::string& group, GroupValidatorFunc func);

    bool has_validator(const std::string& key) const;
    bool has_group_validator(const std::string& group) const;

protected:
    std::map<std::string, ValidatorFunc> validators_;
    std::map<std::string, GroupValidatorFunc> group_validators_;
};

using CalValidatorPtr = std::shared_ptr<CalValidator>;

}  // namespace mcal
}  // namespace moss
