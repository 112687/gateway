# ==================== 公共工具模块 ====================

add_library(app_common STATIC
    app_common.cc
)

target_include_directories(app_common PUBLIC
    .
    include
)

# ==================== 消息模块 ====================

add_library(app_message STATIC
    app_message.cc
)

target_include_directories(app_message PUBLIC
    .
    include
)

target_link_libraries(app_message PUBLIC
    app_common
    cjson
    log
)

# ==================== 缓冲区模块 ====================

add_library(app_buffer STATIC
    app_buffer.cc
)

target_include_directories(app_buffer PUBLIC
    .
    include
)

target_link_libraries(app_buffer
    PUBLIC
        Threads::Threads
    PRIVATE
        log
)

# ==================== 线程池模块 ====================

add_library(app_pool STATIC
    app_pool.cc
)

target_include_directories(app_pool PUBLIC
    .
    include
)

target_link_libraries(app_pool
    PUBLIC
        Threads::Threads
    PRIVATE
        log
)

# ==================== MQTT 模块 ====================

add_library(app_mqtt STATIC
    app_mqtt.cc
)

target_include_directories(app_mqtt PUBLIC
    .
    include
)

target_link_libraries(app_mqtt
    PUBLIC
        PahoMqttCpp::paho-mqttpp3
    PRIVATE
        log
)

# ==================== 设备模块 ====================

add_library(app_device STATIC
    app_device.cc
)

target_include_directories(app_device PUBLIC
    .
    include
)

target_link_libraries(app_device
    PUBLIC
        app_common
        app_buffer
        app_message
        app_pool
        app_mqtt
    PRIVATE
        log
)

# ==================== 运行管理模块 ====================

add_library(app_runner STATIC
    app_runner.cc
)

target_include_directories(app_runner PUBLIC
    .
    include
)

target_link_libraries(app_runner PRIVATE
    app_device
    app_pool
    app_mqtt
    log
    Threads::Threads
)

# TCP Server 模块
add_library(app_tcp_server STATIC app_tcp_server.cc)

target_include_directories(app_tcp_server PUBLIC include)

target_link_libraries(app_tcp_server PUBLIC Threads::Threads)


# TCP Client 模块
add_library(app_tcp_client STATIC app_tcp_client.cc)

target_include_directories(app_tcp_client PUBLIC include)

target_link_libraries(app_tcp_client PUBLIC Threads::Threads)



# ==================== 人脸特征库模块 ====================

add_library(app_face_database STATIC
    app_face_database.cc
)

target_include_directories(app_face_database PUBLIC
    include
)


# ==================== 人脸识别模块 ====================

if(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")

    add_library(app_face_recognizer STATIC
        app_face_recognizer.cc
    )

    target_include_directories(app_face_recognizer PUBLIC
        include
        ${RKNN_INCLUDE_DIR}
        ${OpenCV_INCLUDE_DIRS}
    )

    target_link_libraries(app_face_recognizer PUBLIC
        ${RKNN_LIBRARY}
        ${OpenCV_LIBS}
    )

endif()


# ==================== AppRunner AI 业务集成 ====================

if(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")

    target_link_libraries(app_runner PRIVATE
        app_tcp_server
        app_face_recognizer
        app_face_database
    )

    target_compile_definitions(app_runner PRIVATE
        ENABLE_FACE_RECOGNITION
    )

endif()