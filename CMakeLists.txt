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

# ==================== 线程池模块 ====================

add_library(app_pool STATIC
    app/app_pool.cc
)

target_include_directories(app_pool
    PUBLIC
        app
        app/include
    PRIVATE
        thirdparty/log
)

target_link_libraries(app_pool
    PUBLIC Threads::Threads
    PRIVATE log
)

# ==================== MQTT 模块 ====================

find_package(PahoMqttCpp CONFIG REQUIRED)

add_library(app_mqtt STATIC
    app/app_mqtt.cc
)

target_include_directories(app_mqtt PUBLIC
    app
    app/include
    PRIVATE
        thirdparty/log
)

target_link_libraries(app_mqtt
    PUBLIC PahoMqttCpp::paho-mqttpp3
    PRIVATE log
)

# ==================== 设备模块 ====================
# 创建设备模块，静态库
add_library(app_device STATIC
    app/app_device.cc
)
# 设备模块头文件目录
target_include_directories(app_device PUBLIC
    app/include
    PRIVATE
        thirdparty/log
)
#声明依赖的模块
target_link_libraries(app_device
    PUBLIC app_common
    app_buffer
    app_message
    app_pool
    app_mqtt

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

# ==================== 线程池测试 ====================

add_executable(app_pool_test
    test/app_pool_test.cc
)

target_link_libraries(app_pool_test PRIVATE
    app_pool
)

add_test(NAME PoolTest COMMAND app_pool_test)

# ==================== MQTT 模块测试 ====================

add_executable(app_mqtt_test
    test/app_mqtt_test.cc
)

target_link_libraries(app_mqtt_test PRIVATE
    app_mqtt
    log
)

add_test(NAME MqttTest COMMAND app_mqtt_test)

# ==================== 设备模块测试 ====================

add_executable(app_device_test
    test/app_device_test.cc
)

target_include_directories(app_device_test PRIVATE
    thirdparty/log
)

target_link_libraries(app_device_test PRIVATE
    app_device
    log
)

add_test(NAME DeviceTest COMMAND app_device_test)
