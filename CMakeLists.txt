cmake_minimum_required(VERSION 3.14)
project(mcal VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find dependencies
find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
    message(STATUS "nlohmann_json not found, using bundled version")
endif()

# Library
add_library(mcal SHARED
    src/cal_param.cpp
    src/cal_registry.cpp
    src/cal_server.cpp
    src/cal_client.cpp
    src/cal_storage.cpp
    src/cal_validator.cpp
)

target_include_directories(mcal PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(mcal PUBLIC
    pthread
)

if(nlohmann_json_FOUND)
    target_link_libraries(mcal PUBLIC nlohmann_json::nlohmann_json)
else()
    # Fallback: include single header
    include(FetchContent)
    FetchContent_Declare(
        json
        URL https://github.com/nlohmann/json/releases/download/v3.11.2/json.tar.xz
    )
    FetchContent_MakeAvailable(json)
    target_link_libraries(mcal PUBLIC nlohmann_json::nlohmann_json)
endif()

# Tests
option(MCAL_BUILD_TESTS "Build mcal tests" ON)
if(MCAL_BUILD_TESTS)
    enable_testing()

    add_executable(test_cal_param test/test_cal_param.cpp)
    target_link_libraries(test_cal_param PRIVATE mcal)
    add_test(NAME test_cal_param COMMAND test_cal_param)

    add_executable(test_cal_registry test/test_cal_registry.cpp)
    target_link_libraries(test_cal_registry PRIVATE mcal)
    add_test(NAME test_cal_registry COMMAND test_cal_registry)

    add_executable(test_cal_storage test/test_cal_storage.cpp)
    target_link_libraries(test_cal_storage PRIVATE mcal)
    add_test(NAME test_cal_storage COMMAND test_cal_storage)

    add_executable(demo_mcal test/demo_mcal.cpp)
    target_link_libraries(demo_mcal PRIVATE mcal)
endif()

# Install
install(TARGETS mcal
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/mcal DESTINATION include)
