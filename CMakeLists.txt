cmake_minimum_required(VERSION 3.16)

project(GateWay LANGUAGES C CXX)

# ==================== C/C++ 标准 ====================

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

enable_testing()

# ==================== 第三方库 ====================

add_library(cjson STATIC
    thirdparty/json/cJSON.c
)

target_include_directories(cjson PUBLIC
    thirdparty
    thirdparty/json
)

add_library(log STATIC
    thirdparty/log/log.c
)

target_include_directories(log PUBLIC
    thirdparty
)

# ==================== 公共工具模块 ====================

add_library(app_common STATIC
    app/app_common.cc
)

target_include_directories(app_common PUBLIC
    app
    app/include
)

# ==================== 消息模块 ====================

add_library(app_message STATIC
    app/app_message.cc
)

target_include_directories(app_message PUBLIC
    app
    app/include
)

target_link_libraries(app_message PUBLIC
    app_common
    cjson
    log
)

# ==================== 缓冲区模块 ====================

add_library(app_buffer STATIC
    app/app_buffer.cc
)

target_include_directories(app_buffer PUBLIC
    app
    app/include
)

find_package(Threads REQUIRED)

target_link_libraries(app_buffer
    PUBLIC Threads::Threads
    PRIVATE log
)

# ==================== 公共工具测试 ====================

add_executable(app_common_test
    test/app_common_test.cc
)

target_link_libraries(app_common_test PRIVATE
    app_common
)

add_test(NAME CommonTest COMMAND app_common_test)

# ==================== 消息模块测试 ====================

add_executable(app_message_test
    test/app_message_test.cc
)

target_link_libraries(app_message_test PRIVATE
    app_message
)

add_test(NAME MessageTest COMMAND app_message_test)

# ==================== 缓冲区测试 ====================

add_executable(app_buffer_test
    test/app_buffer_test.cc
)

target_link_libraries(app_buffer_test PRIVATE
    app_buffer
)

add_test(NAME BufferTest COMMAND app_buffer_test)
