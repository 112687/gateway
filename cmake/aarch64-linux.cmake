# 目标平台
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

# 交叉编译器
set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)

# pkg-config 目标架构搜索路径
set(ENV{PKG_CONFIG_PATH} "")
set(ENV{PKG_CONFIG_LIBDIR}
    "/usr/lib/aarch64-linux-gnu/pkgconfig:/usr/share/pkgconfig"
)

# Paho MQTT
set(PahoMqttCpp_DIR
    /usr/lib/aarch64-linux-gnu/cmake/PahoMqttCpp
)

# OpenSSL
set(OPENSSL_SSL_LIBRARY
    /usr/lib/aarch64-linux-gnu/libssl.so
)

set(OPENSSL_CRYPTO_LIBRARY
    /usr/lib/aarch64-linux-gnu/libcrypto.so
)