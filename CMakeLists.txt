cmake_minimum_required(VERSION 3.16)

project(GateWay LANGUAGES C CXX)

# ==================== C/C++ 标准 ====================

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ==================== 输出目录 ====================

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# ==================== 外部依赖 ====================

find_package(Threads REQUIRED)
find_package(PahoMqttCpp CONFIG REQUIRED)

# ==================== 子模块 ====================

add_subdirectory(thirdparty)
add_subdirectory(app)

# ==================== 网关主程序 ====================

add_executable(gateway
    main.cc
)

target_link_libraries(gateway PRIVATE
    app_runner
)

# ==================== 测试模块 ====================

option(BUILD_TESTING "Build test programs" ON)

if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(test)
endif()