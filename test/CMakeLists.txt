# ==================== 公共工具测试 ====================

add_executable(app_common_test
    app_common_test.cc
)

target_link_libraries(app_common_test PRIVATE
    app_common
)

add_test(NAME CommonTest COMMAND app_common_test)

# ==================== 消息模块测试 ====================

add_executable(app_message_test
    app_message_test.cc
)

target_link_libraries(app_message_test PRIVATE
    app_message
)

add_test(NAME MessageTest COMMAND app_message_test)

# ==================== 缓冲区测试 ====================

add_executable(app_buffer_test
    app_buffer_test.cc
)

target_link_libraries(app_buffer_test PRIVATE
    app_buffer
)

add_test(NAME BufferTest COMMAND app_buffer_test)

# ==================== 线程池测试 ====================

add_executable(app_pool_test
    app_pool_test.cc
)

target_link_libraries(app_pool_test PRIVATE
    app_pool
)

add_test(NAME PoolTest COMMAND app_pool_test)

# ==================== MQTT 模块测试 ====================

add_executable(app_mqtt_test
    app_mqtt_test.cc
)

target_link_libraries(app_mqtt_test PRIVATE
    app_mqtt
    log
)

# ==================== 设备模块测试 ====================

add_executable(app_device_test
    app_device_test.cc
)

target_link_libraries(app_device_test PRIVATE
    app_device
    log
)


add_subdirectory(test_tcp)