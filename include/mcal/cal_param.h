#pragma once

#include "types.h"
#include <string>
#include <variant>
#include <vector>
#include <cstdint>

namespace moss {
namespace mcal {

using CalValue = std::variant<
    int64_t,
    double,
    bool,
    std::string,
    std::vector<int64_t>,
    std::vector<double>,
    std::vector<std::vector<double>>
>;

struct CalParam {
    std::string key;
    std::string group;
    std::string description;
    CalParamType type;
    CalValue value;
    CalValue default_value;
    CalConstraint constraint;
    int64_t version;
    int64_t timestamp_us;
    CalStatus status;
    uint32_t flags;
    double confidence;
    std::string calibration_note;

    static constexpr uint32_t FLAG_LOCKED = 0x01;
    static constexpr uint32_t FLAG_READONLY = 0x02;

    CalParam()
        : type(CalParamType::INT)
        , value(int64_t(0))
        , default_value(int64_t(0))
        , version(0)
        , timestamp_us(0)
        , status(CalStatus::OK)
        , flags(0)
        , confidence(0.0) {}

    bool is_locked() const { return (flags & FLAG_LOCKED) != 0; }
    bool is_readonly() const { return (flags & FLAG_READONLY) != 0; }

    void set_locked(bool locked) {
        if (locked) flags |= FLAG_LOCKED;
        else flags &= ~FLAG_LOCKED;
    }

    void set_readonly(bool readonly) {
        if (readonly) flags |= FLAG_READONLY;
        else flags &= ~FLAG_READONLY;
    }

    bool validate() const;
    bool check_constraint(const CalValue& val) const;
};

struct CalChange {
    std::string key;
    CalValue old_value;
    CalValue new_value;
    int64_t old_version;
    int64_t new_version;
    int64_t timestamp_us;
    std::string changed_by;
    std::string reason;

    CalChange()
        : old_version(0)
        , new_version(0)
        , timestamp_us(0) {}
};

}  // namespace mcal
}  // namespace moss
