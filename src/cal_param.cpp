#include "mcal/cal_param.h"
#include <cmath>

namespace moss {
namespace mcal {

bool CalParam::validate() const {
    return check_constraint(value);
}

bool CalParam::check_constraint(const CalValue& val) const {
    if (!constraint.has_min && !constraint.has_max) {
        return true;
    }

    double num_val = 0.0;
    bool is_numeric = false;

    if (std::holds_alternative<int64_t>(val)) {
        num_val = static_cast<double>(std::get<int64_t>(val));
        is_numeric = true;
    } else if (std::holds_alternative<double>(val)) {
        num_val = std::get<double>(val);
        is_numeric = true;
    }

    if (is_numeric) {
        if (constraint.has_min && num_val < constraint.min_value) {
            return false;
        }
        if (constraint.has_max && num_val > constraint.max_value) {
            return false;
        }
    }

    return true;
}

}  // namespace mcal
}  // namespace moss
