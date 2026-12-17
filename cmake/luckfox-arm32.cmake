set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(TOOLCHAIN_DIR
    "/home/wfh/Luckfox-pico-max/luckfox-pico/tools/linux/toolchain/arm-rockchip830-linux-uclibcgnueabihf"
)

set(CMAKE_C_COMPILER
    "${TOOLCHAIN_DIR}/bin/arm-rockchip830-linux-uclibcgnueabihf-gcc"
)

set(CMAKE_CXX_COMPILER
    "${TOOLCHAIN_DIR}/bin/arm-rockchip830-linux-uclibcgnueabihf-g++"
)