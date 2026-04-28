#include <mcal/mcal.h>
#include <cassert>
#include <iostream>

using namespace moss::mcal;

void test_default_param() {
    std::cout << "Test: default param construction... ";

    CalParam param;
    assert(param.type == CalParamType::INT);
    assert(param.version == 0);
    assert(param.status == CalStatus::OK);
    assert(!param.is_locked());
    assert(!param.is_readonly());

    std::cout << "PASSED\n";
}

void test_lock_flags() {
    std::cout << "Test: lock flags... ";

    CalParam param;
    assert(!param.is_locked());

    param.set_locked(true);
    assert(param.is_locked());
    assert(param.flags & CalParam::FLAG_LOCKED);

    param.set_locked(false);
    assert(!param.is_locked());

    param.set_readonly(true);
    assert(param.is_readonly());
    assert(param.flags & CalParam::FLAG_READONLY);

    std::cout << "PASSED\n";
}

void test_int_value() {
    std::cout << "Test: int value... ";

    CalParam param;
    param.type = CalParamType::INT;
    param.value = int64_t(42);
    param.default_value = int64_t(0);

    assert(std::holds_alternative<int64_t>(param.value));
    assert(std::get<int64_t>(param.value) == 42);

    std::cout << "PASSED\n";
}

void test_double_value() {
    std::cout << "Test: double value... ";

    CalParam param;
    param.type = CalParamType::DOUBLE;
    param.value = 3.14159;
    param.default_value = 0.0;

    assert(std::holds_alternative<double>(param.value));
    assert(std::abs(std::get<double>(param.value) - 3.14159) < 0.0001);

    std::cout << "PASSED\n";
}

void test_string_value() {
    std::cout << "Test: string value... ";

    CalParam param;
    param.type = CalParamType::STRING;
    param.value = std::string("hello");
    param.default_value = std::string("");

    assert(std::holds_alternative<std::string>(param.value));
    assert(std::get<std::string>(param.value) == "hello");

    std::cout << "PASSED\n";
}

void test_array_value() {
    std::cout << "Test: array value... ";

    CalParam param;
    param.type = CalParamType::DOUBLE_ARRAY;
    param.value = std::vector<double>{1.0, 2.0, 3.0, 4.0, 5.0};
    param.default_value = std::vector<double>{};

    assert(std::holds_alternative<std::vector<double>>(param.value));
    auto& arr = std::get<std::vector<double>>(param.value);
    assert(arr.size() == 5);
    assert(arr[0] == 1.0);
    assert(arr[4] == 5.0);

    std::cout << "PASSED\n";
}

void test_matrix_value() {
    std::cout << "Test: matrix value... ";

    CalParam param;
    param.type = CalParamType::MATRIX;
    param.value = std::vector<std::vector<double>>{
        {1, 0, 0, 0.1},
        {0, 1, 0, 0.2},
        {0, 0, 1, 0.3},
        {0, 0, 0, 1}
    };
    param.default_value = std::vector<std::vector<double>>{};

    assert(std::holds_alternative<std::vector<std::vector<double>>>(param.value));
    auto& mat = std::get<std::vector<std::vector<double>>>(param.value);
    assert(mat.size() == 4);
    assert(mat[0].size() == 4);
    assert(mat[0][0] == 1.0);
    assert(mat[3][3] == 1.0);

    std::cout << "PASSED\n";
}

void test_constraint_no_limit() {
    std::cout << "Test: constraint without limits... ";

    CalParam param;
    param.constraint.has_min = false;
    param.constraint.has_max = false;

    assert(param.check_constraint(int64_t(100)));
    assert(param.check_constraint(double(-1000.0)));

    std::cout << "PASSED\n";
}

void test_constraint_min_max() {
    std::cout << "Test: constraint min/max... ";

    CalParam param;
    param.type = CalParamType::DOUBLE;
    param.constraint.has_min = true;
    param.constraint.min_value = 0.0;
    param.constraint.has_max = true;
    param.constraint.max_value = 100.0;

    assert(param.check_constraint(double(50.0)));
    assert(param.check_constraint(double(0.0)));
    assert(param.check_constraint(double(100.0)));
    assert(!param.check_constraint(double(-1.0)));
    assert(!param.check_constraint(double(101.0)));

    std::cout << "PASSED\n";
}

void test_constraint_only_min() {
    std::cout << "Test: constraint only min... ";

    CalParam param;
    param.type = CalParamType::DOUBLE;
    param.constraint.has_min = true;
    param.constraint.min_value = 10.0;
    param.constraint.has_max = false;

    assert(param.check_constraint(double(10.0)));
    assert(param.check_constraint(double(10000.0)));
    assert(!param.check_constraint(double(9.9)));

    std::cout << "PASSED\n";
}

void test_validate() {
    std::cout << "Test: validate... ";

    CalParam param;
    param.type = CalParamType::DOUBLE;
    param.value = 50.0;
    param.constraint.has_min = true;
    param.constraint.min_value = 0.0;
    param.constraint.has_max = true;
    param.constraint.max_value = 100.0;

    assert(param.validate());

    param.value = 150.0;
    assert(!param.validate());

    std::cout << "PASSED\n";
}

int main() {
    std::cout << "=== MCAL Param Tests ===\n\n";

    test_default_param();
    test_lock_flags();
    test_int_value();
    test_double_value();
    test_string_value();
    test_array_value();
    test_matrix_value();
    test_constraint_no_limit();
    test_constraint_min_max();
    test_constraint_only_min();
    test_validate();

    std::cout << "\n=== All tests passed! ===\n";
    return 0;
}
