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


option(BUILD_TCP_ONLY "Build TCP test programs only" OFF)

if(BUILD_TCP_ONLY)
    find_package(Threads REQUIRED)

    add_library(app_tcp_server STATIC
        app/app_tcp_server.cc
    )

    target_include_directories(app_tcp_server PUBLIC
        app/include
    )

    target_link_libraries(app_tcp_server PUBLIC
        Threads::Threads
    )

    add_library(app_tcp_client STATIC
        app/app_tcp_client.cc
    )

    target_include_directories(app_tcp_client PUBLIC
        app/include
    )

    target_link_libraries(app_tcp_client PUBLIC
        Threads::Threads
    )

    add_subdirectory(test/test_tcp)

    return()
endif()

# ==================== 外部依赖 ====================

find_package(Threads REQUIRED)
find_package(PahoMqttCpp CONFIG REQUIRED)

# ==================== ARM64 AI 依赖 ====================

if(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")

    set(THIRDPARTY_DIR
        "${CMAKE_SOURCE_DIR}/thirdparty"
    )

    # RKNN
    set(RKNN_DIR
        "${THIRDPARTY_DIR}/rknn"
    )

    set(RKNN_INCLUDE_DIR
        "${RKNN_DIR}/include"
    )

    set(RKNN_LIBRARY
        "${RKNN_DIR}/lib/librknnrt.so"
    )

    # OpenCV
    set(OpenCV_DIR
        "${THIRDPARTY_DIR}/opencv-linux-aarch64/share/OpenCV"
    )

    find_package(OpenCV REQUIRED
        COMPONENTS core imgproc imgcodecs
        NO_CMAKE_FIND_ROOT_PATH
    )

    message(STATUS "RKNN library: ${RKNN_LIBRARY}")
    message(STATUS "OpenCV version: ${OpenCV_VERSION}")
    message(STATUS "OpenCV libraries: ${OpenCV_LIBS}")

endif()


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