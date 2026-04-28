#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <variant>

namespace moss {
namespace mcal {

constexpr const char* MCAL_VERSION = "1.0.0";

enum class CalParamType : uint8_t {
    INT = 0,
    DOUBLE = 1,
    BOOL = 2,
    STRING = 3,
    INT_ARRAY = 4,
    DOUBLE_ARRAY = 5,
    MATRIX = 6
};

inline const char* cal_type_str(CalParamType type) {
    switch (type) {
        case CalParamType::INT: return "int";
        case CalParamType::DOUBLE: return "double";
        case CalParamType::BOOL: return "bool";
        case CalParamType::STRING: return "string";
        case CalParamType::INT_ARRAY: return "int_array";
        case CalParamType::DOUBLE_ARRAY: return "double_array";
        case CalParamType::MATRIX: return "matrix";
        default: return "unknown";
    }
}

struct CalConstraint {
    bool has_min;
    bool has_max;
    double min_value;
    double max_value;
    std::vector<int> matrix_shape;

    CalConstraint() : has_min(false), has_max(false),
                      min_value(0), max_value(0) {}
};

enum class CalStatus : uint8_t {
    OK = 0,
    OUT_OF_RANGE = 1,
    INVALID = 2,
    LOCKED = 3
};

enum class CalError {
    OK = 0,
    PARAM_NOT_FOUND = 1,
    INVALID_VALUE = 2,
    CONSTRAINT_VIOLATION = 3,
    VERSION_MISMATCH = 4,
    STORAGE_ERROR = 5,
    RPC_ERROR = 6,
    LOCKED = 7,
};

inline const char* cal_error_str(CalError err) {
    switch (err) {
        case CalError::OK: return "OK";
        case CalError::PARAM_NOT_FOUND: return "Parameter not found";
        case CalError::INVALID_VALUE: return "Invalid value";
        case CalError::CONSTRAINT_VIOLATION: return "Constraint violation";
        case CalError::VERSION_MISMATCH: return "Version mismatch";
        case CalError::STORAGE_ERROR: return "Storage error";
        case CalError::RPC_ERROR: return "RPC error";
        case CalError::LOCKED: return "Parameter locked";
        default: return "Unknown error";
    }
}

}  // namespace mcal
}  // namespace moss
