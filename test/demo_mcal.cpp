#include <mcal/mcal.h>
#include <iostream>
#include <cassert>
#include <filesystem>

using namespace moss::mcal;

void print_separator(const std::string& title) {
    std::cout << "\n=== " << title << " ===\n\n";
}

void demo_param_types() {
    print_separator("参数类型演示");

    // INT 类型
    CalParam int_param;
    int_param.key = "camera.exposure_time";
    int_param.group = "camera";
    int_param.type = CalParamType::INT;
    int_param.value = int64_t(30000);
    int_param.default_value = int64_t(30000);
    int_param.description = "曝光时间 (微秒)";
    int_param.constraint.has_min = true;
    int_param.constraint.min_value = 1000;
    int_param.constraint.has_max = true;
    int_param.constraint.max_value = 100000;
    std::cout << "INT 参数: " << int_param.key << " = " << std::get<int64_t>(int_param.value) << "\n";

    // DOUBLE 类型
    CalParam double_param;
    double_param.key = "camera.gain";
    double_param.group = "camera";
    double_param.type = CalParamType::DOUBLE;
    double_param.value = 1.5;
    double_param.default_value = 1.0;
    double_param.description = "增益倍数";
    std::cout << "DOUBLE 参数: " << double_param.key << " = " << std::get<double>(double_param.value) << "\n";

    // DOUBLE_ARRAY 类型
    CalParam array_param;
    array_param.key = "camera.distortion";
    array_param.group = "camera";
    array_param.type = CalParamType::DOUBLE_ARRAY;
    array_param.value = std::vector<double>{-0.1, 0.05, 0.001, -0.002, 0.0};
    array_param.description = "畸变系数 [k1, k2, p1, p2, k3]";
    std::cout << "ARRAY 参数: " << array_param.key << " = [";
    auto& arr = std::get<std::vector<double>>(array_param.value);
    for (size_t i = 0; i < arr.size(); ++i) {
        std::cout << arr[i] << (i < arr.size() - 1 ? ", " : "");
    }
    std::cout << "]\n";

    // MATRIX 类型 (相机内参矩阵)
    CalParam matrix_param;
    matrix_param.key = "camera.intrinsic_matrix";
    matrix_param.group = "camera";
    matrix_param.type = CalParamType::MATRIX;
    matrix_param.value = std::vector<std::vector<double>>{
        {1000.5, 0, 640.0},
        {0, 1002.3, 512.0},
        {0, 0, 1}
    };
    matrix_param.description = "相机内参矩阵";
    std::cout << "MATRIX 参数: " << matrix_param.key << " (3x3)\n";
}

void demo_registry() {
    print_separator("注册表演示");

    CalRegistry registry;

    // 注册多个参数
    CalParam p1;
    p1.key = "camera.fx";
    p1.group = "camera";
    p1.type = CalParamType::DOUBLE;
    p1.value = 1000.5;
    p1.default_value = 1000.0;
    p1.constraint.has_min = true;
    p1.constraint.min_value = 100.0;
    p1.constraint.has_max = true;
    p1.constraint.max_value = 5000.0;

    CalParam p2;
    p2.key = "camera.fy";
    p2.group = "camera";
    p2.type = CalParamType::DOUBLE;
    p2.value = 1002.3;
    p2.default_value = 1000.0;

    CalParam p3;
    p3.key = "lidar.range_max";
    p3.group = "lidar";
    p3.type = CalParamType::DOUBLE;
    p3.value = 150.0;
    p3.default_value = 100.0;

    registry.register_param(p1);
    registry.register_param(p2);
    registry.register_param(p3);

    std::cout << "注册参数数量: " << registry.get_all().size() << "\n";

    // 按组查询
    auto camera_params = registry.get_by_group("camera");
    std::cout << "camera 组参数数量: " << camera_params.size() << "\n";

    // 修改参数
    std::cout << "\n修改 camera.fx: 1000.5 -> 1050.0\n";
    auto err = registry.set("camera.fx", 1050.0, "calibration_tool", "焦距校准");
    if (err == CalError::OK) {
        auto updated = registry.get("camera.fx");
        std::cout << "新值: " << std::get<double>(updated->value)
                  << ", 版本: " << updated->version << "\n";
    }

    // 测试约束
    std::cout << "\n测试约束 (尝试设置 10000.0，超出 max 5000.0):\n";
    err = registry.set("camera.fx", 10000.0);
    std::cout << "结果: " << cal_error_str(err) << "\n";

    // 锁定测试
    std::cout << "\n锁定参数 camera.fy 并尝试修改:\n";
    registry.lock("camera.fy");
    err = registry.set("camera.fy", 1100.0);
    std::cout << "结果: " << cal_error_str(err) << " (参数已锁定)\n";
}

void demo_watcher() {
    print_separator("变更监听演示");

    CalRegistry registry;

    CalParam p;
    p.key = "sensor.offset";
    p.group = "sensor";
    p.type = CalParamType::DOUBLE;
    p.value = 0.0;

    registry.register_param(p);

    // 添加监听器
    registry.add_watcher("sensor.offset", [](const CalChange& change) {
        std::cout << "参数变更通知:\n";
        std::cout << "  key: " << change.key << "\n";
        std::cout << "  old: " << std::get<double>(change.old_value) << "\n";
        std::cout << "  new: " << std::get<double>(change.new_value) << "\n";
        std::cout << "  version: " << change.old_version << " -> " << change.new_version << "\n";
        std::cout << "  by: " << change.changed_by << "\n";
        std::cout << "  reason: " << change.reason << "\n";
    });

    std::cout << "修改参数 (触发监听器):\n";
    registry.set("sensor.offset", 0.5, "calibrator", "传感器偏移校准");
}

void demo_storage() {
    print_separator("存储演示");

    const std::string save_path = "/tmp/mcal_demo.json";

    // 创建并保存
    CalRegistry registry1;

    CalParam p1;
    p1.key = "camera.fx";
    p1.group = "camera";
    p1.type = CalParamType::DOUBLE;
    p1.value = 1000.5;
    p1.confidence = 0.95;

    CalParam p2;
    p2.key = "camera.distortion";
    p2.group = "camera";
    p2.type = CalParamType::DOUBLE_ARRAY;
    p2.value = std::vector<double>{-0.1, 0.05, 0.001, -0.002, 0.0};

    registry1.register_param(p1);
    registry1.register_param(p2);

    CalStorage storage;
    storage.save(save_path, registry1);
    std::cout << "保存到: " << save_path << "\n";

    // 加载
    CalRegistry registry2;
    storage.load(save_path, registry2);

    auto loaded = registry2.get("camera.fx");
    std::cout << "加载后: " << loaded->key << " = " << std::get<double>(loaded->value)
              << " (confidence: " << loaded->confidence << ")\n";

    // 版本管理
    std::cout << "\n版本管理:\n";
    storage.save_version(save_path, registry2, "v1.0.0");

    registry2.set("camera.fx", 1050.0);
    storage.save_version(save_path, registry2, "v1.0.1");

    auto versions = storage.list_versions(save_path);
    std::cout << "可用版本: ";
    for (const auto& v : versions) std::cout << v << " ";
    std::cout << "\n";

    // 清理
    std::filesystem::remove(save_path);
    std::filesystem::remove_all("/tmp/versions");
    std::filesystem::remove("/tmp/history.jsonl");
}

void demo_validator() {
    print_separator("验证器演示");

    CalValidator validator;

    // 注册自定义验证器
    validator.register_validator("camera.fx", [](const CalValue& val) -> CalError {
        double v = std::get<double>(val);
        if (v < 0) return CalError::CONSTRAINT_VIOLATION;
        if (v > 10000) return CalError::CONSTRAINT_VIOLATION;
        return CalError::OK;
    });

    std::cout << "验证 500.0: " << cal_error_str(validator.validate("camera.fx", 500.0)) << "\n";
    std::cout << "验证 -100.0: " << cal_error_str(validator.validate("camera.fx", -100.0)) << "\n";
    std::cout << "验证 20000.0: " << cal_error_str(validator.validate("camera.fx", 20000.0)) << "\n";
}

int main() {
    std::cout << "╔══════════════════════════════════════════════════╗\n";
    std::cout << "║        MCAL 在线标定模块 - 功能演示              ║\n";
    std::cout << "╚══════════════════════════════════════════════════╝\n";

    demo_param_types();
    demo_registry();
    demo_watcher();
    demo_storage();
    demo_validator();

    std::cout << "\n╔══════════════════════════════════════════════════╗\n";
    std::cout << "║              演示完成 ✅                         ║\n";
    std::cout << "╚══════════════════════════════════════════════════╝\n";

    return 0;
}
