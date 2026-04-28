#include <mcal/mcal.h>
#include <cassert>
#include <iostream>
#include <vector>

using namespace moss::mcal;

void test_register_param() {
    std::cout << "Test: register param... ";

    CalRegistry registry;

    CalParam param;
    param.key = "camera.fx";
    param.group = "camera";
    param.type = CalParamType::DOUBLE;
    param.value = 1000.0;
    param.default_value = 1000.0;
    param.description = "Focal length X";

    assert(registry.register_param(param));
    assert(registry.has("camera.fx"));

    std::cout << "PASSED\n";
}

void test_register_duplicate() {
    std::cout << "Test: register duplicate... ";

    CalRegistry registry;

    CalParam param;
    param.key = "test.param";
    param.type = CalParamType::INT;
    param.value = int64_t(42);

    assert(registry.register_param(param));
    assert(!registry.register_param(param));

    std::cout << "PASSED\n";
}

void test_unregister_param() {
    std::cout << "Test: unregister param... ";

    CalRegistry registry;

    CalParam param;
    param.key = "test.param";
    param.type = CalParamType::INT;
    param.value = int64_t(1);

    registry.register_param(param);
    assert(registry.has("test.param"));

    assert(registry.unregister_param("test.param"));
    assert(!registry.has("test.param"));

    std::cout << "PASSED\n";
}

void test_get_param() {
    std::cout << "Test: get param... ";

    CalRegistry registry;

    CalParam param;
    param.key = "camera.fy";
    param.group = "camera";
    param.type = CalParamType::DOUBLE;
    param.value = 1002.5;
    param.default_value = 1000.0;

    registry.register_param(param);

    auto result = registry.get("camera.fy");
    assert(result.has_value());
    assert(result->key == "camera.fy");
    assert(result->group == "camera");
    assert(std::get<double>(result->value) == 1002.5);

    auto not_found = registry.get("nonexistent");
    assert(!not_found.has_value());

    std::cout << "PASSED\n";
}

void test_get_all() {
    std::cout << "Test: get all params... ";

    CalRegistry registry;

    CalParam p1;
    p1.key = "p1";
    p1.group = "g1";
    p1.type = CalParamType::INT;
    p1.value = int64_t(1);

    CalParam p2;
    p2.key = "p2";
    p2.group = "g2";
    p2.type = CalParamType::INT;
    p2.value = int64_t(2);

    registry.register_param(p1);
    registry.register_param(p2);

    auto all = registry.get_all();
    assert(all.size() == 2);

    std::cout << "PASSED\n";
}

void test_get_by_group() {
    std::cout << "Test: get by group... ";

    CalRegistry registry;

    CalParam p1;
    p1.key = "camera.fx";
    p1.group = "camera";
    p1.type = CalParamType::DOUBLE;
    p1.value = 1000.0;

    CalParam p2;
    p2.key = "camera.fy";
    p2.group = "camera";
    p2.type = CalParamType::DOUBLE;
    p2.value = 1000.0;

    CalParam p3;
    p3.key = "lidar.offset";
    p3.group = "lidar";
    p3.type = CalParamType::DOUBLE;
    p3.value = 0.5;

    registry.register_param(p1);
    registry.register_param(p2);
    registry.register_param(p3);

    auto camera_params = registry.get_by_group("camera");
    assert(camera_params.size() == 2);

    auto lidar_params = registry.get_by_group("lidar");
    assert(lidar_params.size() == 1);

    auto groups = registry.get_groups();
    assert(groups.size() == 2);

    std::cout << "PASSED\n";
}

void test_set_value() {
    std::cout << "Test: set value... ";

    CalRegistry registry;

    CalParam param;
    param.key = "test.value";
    param.type = CalParamType::DOUBLE;
    param.value = 100.0;
    param.default_value = 100.0;

    registry.register_param(param);

    auto err = registry.set("test.value", 150.0, "tester", "unit test");
    assert(err == CalError::OK);

    auto result = registry.get("test.value");
    assert(result.has_value());
    assert(std::get<double>(result->value) == 150.0);
    assert(result->version == 2);

    std::cout << "PASSED\n";
}

void test_set_locked_param() {
    std::cout << "Test: set locked param... ";

    CalRegistry registry;

    CalParam param;
    param.key = "test.locked";
    param.type = CalParamType::INT;
    param.value = int64_t(10);
    param.set_locked(true);

    registry.register_param(param);

    auto err = registry.set("test.locked", int64_t(20));
    assert(err == CalError::LOCKED);

    std::cout << "PASSED\n";
}

void test_set_constraint_violation() {
    std::cout << "Test: set constraint violation... ";

    CalRegistry registry;

    CalParam param;
    param.key = "test.constrained";
    param.type = CalParamType::DOUBLE;
    param.value = 50.0;
    param.constraint.has_min = true;
    param.constraint.min_value = 0.0;
    param.constraint.has_max = true;
    param.constraint.max_value = 100.0;

    registry.register_param(param);

    auto err = registry.set("test.constrained", 150.0);
    assert(err == CalError::CONSTRAINT_VIOLATION);

    err = registry.set("test.constrained", 75.0);
    assert(err == CalError::OK);

    std::cout << "PASSED\n";
}

void test_set_nonexistent() {
    std::cout << "Test: set nonexistent param... ";

    CalRegistry registry;

    auto err = registry.set("nonexistent", int64_t(1));
    assert(err == CalError::PARAM_NOT_FOUND);

    std::cout << "PASSED\n";
}

void test_reset() {
    std::cout << "Test: reset param... ";

    CalRegistry registry;

    CalParam param;
    param.key = "test.reset";
    param.type = CalParamType::DOUBLE;
    param.value = 100.0;
    param.default_value = 50.0;

    registry.register_param(param);

    registry.set("test.reset", 200.0);
    auto result = registry.get("test.reset");
    assert(std::get<double>(result->value) == 200.0);

    auto err = registry.reset("test.reset");
    assert(err == CalError::OK);

    result = registry.get("test.reset");
    assert(std::get<double>(result->value) == 50.0);

    std::cout << "PASSED\n";
}

void test_lock_unlock() {
    std::cout << "Test: lock/unlock... ";

    CalRegistry registry;

    CalParam param;
    param.key = "test.lockable";
    param.type = CalParamType::INT;
    param.value = int64_t(1);

    registry.register_param(param);

    assert(!registry.is_locked("test.lockable"));

    assert(registry.lock("test.lockable"));
    assert(registry.is_locked("test.lockable"));

    assert(registry.unlock("test.lockable"));
    assert(!registry.is_locked("test.lockable"));

    std::cout << "PASSED\n";
}

void test_watcher() {
    std::cout << "Test: watcher... ";

    CalRegistry registry;

    CalParam param;
    param.key = "test.watched";
    param.type = CalParamType::INT;
    param.value = int64_t(10);

    registry.register_param(param);

    bool callback_called = false;
    CalChange last_change;

    auto id = registry.add_watcher("test.watched", [&](const CalChange& change) {
        callback_called = true;
        last_change = change;
    });

    registry.set("test.watched", int64_t(20), "tester", "testing");

    assert(callback_called);
    assert(last_change.key == "test.watched");
    assert(std::get<int64_t>(last_change.old_value) == 10);
    assert(std::get<int64_t>(last_change.new_value) == 20);
    assert(last_change.changed_by == "tester");
    assert(last_change.reason == "testing");

    registry.remove_watcher(id);

    std::cout << "PASSED\n";
}

void test_global_watcher() {
    std::cout << "Test: global watcher... ";

    CalRegistry registry;

    CalParam p1;
    p1.key = "p1";
    p1.type = CalParamType::INT;
    p1.value = int64_t(1);

    CalParam p2;
    p2.key = "p2";
    p2.type = CalParamType::INT;
    p2.value = int64_t(2);

    registry.register_param(p1);
    registry.register_param(p2);

    std::vector<std::string> changed_keys;

    registry.add_global_watcher([&](const CalChange& change) {
        changed_keys.push_back(change.key);
    });

    registry.set("p1", int64_t(10));
    registry.set("p2", int64_t(20));

    assert(changed_keys.size() == 2);
    assert(changed_keys[0] == "p1");
    assert(changed_keys[1] == "p2");

    std::cout << "PASSED\n";
}

int main() {
    std::cout << "=== MCAL Registry Tests ===\n\n";

    test_register_param();
    test_register_duplicate();
    test_unregister_param();
    test_get_param();
    test_get_all();
    test_get_by_group();
    test_set_value();
    test_set_locked_param();
    test_set_constraint_violation();
    test_set_nonexistent();
    test_reset();
    test_lock_unlock();
    test_watcher();
    test_global_watcher();

    std::cout << "\n=== All tests passed! ===\n";
    return 0;
}
