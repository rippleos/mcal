#include <mcal/mcal.h>
#include <cassert>
#include <iostream>
#include <fstream>
#include <filesystem>

using namespace moss::mcal;

namespace fs = std::filesystem;

void test_save_and_load() {
    std::cout << "Test: save and load... ";

    const std::string test_file = "/tmp/mcal_test_save.json";

    CalRegistry registry1;

    CalParam p1;
    p1.key = "camera.fx";
    p1.group = "camera";
    p1.type = CalParamType::DOUBLE;
    p1.value = 1000.5;
    p1.default_value = 1000.0;
    p1.description = "Focal length X";
    p1.confidence = 0.95;
    p1.constraint.has_min = true;
    p1.constraint.min_value = 100.0;
    p1.constraint.has_max = true;
    p1.constraint.max_value = 5000.0;

    CalParam p2;
    p2.key = "camera.distortion";
    p2.group = "camera";
    p2.type = CalParamType::DOUBLE_ARRAY;
    p2.value = std::vector<double>{-0.1, 0.05, 0.001, -0.002, 0.0};
    p2.default_value = std::vector<double>{0, 0, 0, 0, 0};
    p2.description = "Distortion coefficients";

    registry1.register_param(p1);
    registry1.register_param(p2);

    CalStorage storage;
    assert(storage.save(test_file, registry1));

    CalRegistry registry2;
    assert(storage.load(test_file, registry2));

    auto loaded_p1 = registry2.get("camera.fx");
    assert(loaded_p1.has_value());
    assert(loaded_p1->group == "camera");
    assert(std::abs(std::get<double>(loaded_p1->value) - 1000.5) < 0.001);
    assert(loaded_p1->description == "Focal length X");
    assert(std::abs(loaded_p1->confidence - 0.95) < 0.01);
    assert(loaded_p1->constraint.has_min);
    assert(loaded_p1->constraint.min_value == 100.0);

    auto loaded_p2 = registry2.get("camera.distortion");
    assert(loaded_p2.has_value());
    auto& arr = std::get<std::vector<double>>(loaded_p2->value);
    assert(arr.size() == 5);
    assert(std::abs(arr[0] - (-0.1)) < 0.001);

    fs::remove(test_file);

    std::cout << "PASSED\n";
}

void test_version_save_load() {
    std::cout << "Test: version save/load... ";

    const std::string base_path = "/tmp/mcal_test_version.json";
    const std::string version_name = "v1.0.0";

    CalRegistry registry;

    CalParam p;
    p.key = "test.param";
    p.group = "test";
    p.type = CalParamType::INT;
    p.value = int64_t(42);

    registry.register_param(p);

    CalStorage storage;
    assert(storage.save_version(base_path, registry, version_name));

    auto versions = storage.list_versions(base_path);
    assert(std::find(versions.begin(), versions.end(), version_name) != versions.end());

    CalRegistry loaded_registry;
    assert(storage.load_version(base_path, version_name, loaded_registry));

    auto loaded = loaded_registry.get("test.param");
    assert(loaded.has_value());
    assert(std::get<int64_t>(loaded->value) == 42);

    assert(storage.delete_version(base_path, version_name));

    fs::remove(base_path);
    fs::remove_all("/tmp/versions");

    std::cout << "PASSED\n";
}

void test_history() {
    std::cout << "Test: history... ";

    const std::string base_path = "/tmp/mcal_test_history.json";

    CalStorage storage;

    CalChange change1;
    change1.key = "test.param";
    change1.old_value = int64_t(10);
    change1.new_value = int64_t(20);
    change1.old_version = 1;
    change1.new_version = 2;
    change1.changed_by = "tester";
    change1.reason = "test change 1";

    CalChange change2;
    change2.key = "test.param";
    change2.old_value = int64_t(20);
    change2.new_value = int64_t(30);
    change2.old_version = 2;
    change2.new_version = 3;
    change2.changed_by = "tester";
    change2.reason = "test change 2";

    storage.append_history(base_path, change1);
    storage.append_history(base_path, change2);

    auto history = storage.get_history(base_path, "test.param", 10);
    assert(history.size() == 2);

    assert(std::get<int64_t>(history[0].new_value) == 30);
    assert(std::get<int64_t>(history[1].new_value) == 20);

    fs::remove("/tmp/history.jsonl");

    std::cout << "PASSED\n";
}

void test_exists() {
    std::cout << "Test: exists... ";

    const std::string test_file = "/tmp/mcal_test_exists.json";

    CalStorage storage;
    assert(!storage.exists(test_file));

    std::ofstream file(test_file);
    file << "{}";
    file.close();

    assert(storage.exists(test_file));

    fs::remove(test_file);

    std::cout << "PASSED\n";
}

void test_matrix_save_load() {
    std::cout << "Test: matrix save/load... ";

    const std::string test_file = "/tmp/mcal_test_matrix.json";

    CalRegistry registry;

    CalParam p;
    p.key = "extrinsic.matrix";
    p.group = "lidar";
    p.type = CalParamType::MATRIX;
    p.value = std::vector<std::vector<double>>{
        {1, 0, 0, 0.1},
        {0, 1, 0, 0.2},
        {0, 0, 1, 0.3},
        {0, 0, 0, 1}
    };
    p.description = "Extrinsic matrix";

    registry.register_param(p);

    CalStorage storage;
    assert(storage.save(test_file, registry));

    CalRegistry loaded;
    assert(storage.load(test_file, loaded));

    auto loaded_p = loaded.get("extrinsic.matrix");
    assert(loaded_p.has_value());

    auto& mat = std::get<std::vector<std::vector<double>>>(loaded_p->value);
    assert(mat.size() == 4);
    assert(mat[0].size() == 4);
    assert(std::abs(mat[0][3] - 0.1) < 0.001);
    assert(std::abs(mat[1][3] - 0.2) < 0.001);

    fs::remove(test_file);

    std::cout << "PASSED\n";
}

int main() {
    std::cout << "=== MCAL Storage Tests ===\n\n";

    test_save_and_load();
    test_version_save_load();
    test_history();
    test_exists();
    test_matrix_save_load();

    std::cout << "\n=== All tests passed! ===\n";
    return 0;
}
