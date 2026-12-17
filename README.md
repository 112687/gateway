# GateWay · 嵌入式 Linux 智能网关

GateWay 是一个用 C++17 编写的 Linux 智能网关，支持 **Luckfox 与 RK3588 协同完成人脸识别**。Luckfox 通过 TCP 发送人脸 JPEG，RK3588 在本地提取特征、比对人脸库，并通过同一连接回传结果。网关还在本地设备与 MQTT 服务之间双向转发消息。

| 构建预设 | 目标平台 | 生成的程序 |
| --- | --- | --- |
| `native` | Linux x86_64 | MQTT 网关、模块测试、TCP 收发示例 |
| `arm64` | RK3588 / AArch64 | 集成人脸识别的 MQTT 网关、模块测试、TCP 收发示例 |
| `arm32` | Luckfox / ARM32 | 发送人脸图片的 `tcp_client` 和接收图片的 `tcp_server` 示例 |

## Luckfox 与 RK3588 如何协同识别人脸

```mermaid
sequenceDiagram
    participant L as Luckfox（tcp_client）
    participant G as RK3588（gateway）
    participant N as RK3588 NPU
    participant D as 本地人脸特征库
    L->>G: 建立 TCP 连接（端口 8080）
    L->>G: 发送已裁剪的人脸 JPEG
    G->>G: OpenCV 解码、缩放至 112 × 112 并归一化
    G->>N: 通过 RKNN 运行 ArcFace
    N-->>G: 返回 128 维人脸特征
    G->>D: 按余弦相似度检索
    D-->>G: 返回匹配结果
    G-->>L: 回传标识、相似度和匹配标志
    Note over L: 当前示例仅发送图片，未读取回包
```

[Luckfox 示例客户端](test/test_tcp/tcp_client.cc) 从指定路径读取图片，单张上限为 5 MiB。请提前裁剪好人脸，示例中没有摄像头采集或人脸检测步骤。

[RK3588 网关](app/app_runner.cc) 对每张图片执行一次识别。最高余弦相似度达到当前阈值 `0.3` 时，返回特征库中的对应标识，否则返回 `unknown`。图片和识别结果都走 TCP，MQTT 负责独立的设备消息通信。

**如何查看结果**　网关会在 RK3588 端打印匹配信息并发送结果帧。[协议层](app/include/app_tcp_protocol.h) 已提供 `protocol::recv_result()`，当前仓库的 `tcp_client` 尚未调用它，因此 Luckfox 终端只显示发送信息。双板运行步骤见[双板联调](#双板联调)。

## MQTT 设备通信

- **设备上报**　网关从设备文件读取二进制帧，写入上行缓冲区。线程池取出消息，转换为 JSON 后发布到 MQTT。
- **远程控制**　网关收到 MQTT 指令后，将 JSON 还原为二进制帧，经下行缓冲区写回设备。

## 本机快速开始

以下命令在项目根目录执行。本机验证环境为 Ubuntu 22.04、GCC 11 和 CMake 3.22.1。

### 编译与测试

```sh
sudo apt install build-essential cmake libssl-dev libpaho-mqtt-dev libpaho-mqttpp-dev
cmake --preset native
cmake --build --preset native -j 4
ctest --test-dir build-native --output-on-failure
```

CTest 包含通用工具、消息转换、缓冲区和线程池四项测试。测试通过后，可运行 `./build-native/app_message_test` 查看一条消息在 JSON 和二进制格式之间的转换结果。

### 试传一张图片

无需启动 MQTT 服务或准备模型。先在终端 1 启动示例服务端，再在终端 2 连接它。

```sh
# 终端 1
./build-native/tcp_server 127.0.0.1
```

```sh
# 终端 2
./build-native/tcp_client 127.0.0.1
```

在客户端提示符下输入一张不超过 5 MiB 的 JPEG 图片路径。服务端会显示接收字节数，并在当前目录保存为 `received_1.jpg`。重启服务端后，编号从 1 开始，已有同名文件会被覆盖。先在客户端输入 `exit`，再在服务端输入 `exit`。

> [示例服务端](test/test_tcp/tcp_server.cc) 只保存图片。要测试人脸识别，请在 RK3588 上运行 `gateway`。

### 启动 MQTT 网关

1. 启动 MQTT Broker，在 [app/app_runner.cc](app/app_runner.cc) 中设置连接地址、端口和客户端 ID。使用 `ws://` 时，请确认对应端口支持 WebSocket。
2. 确保当前目录下的 `test_dev_file` 存在且可读写。这个普通文件用于模拟设备，接入实际设备时需修改 `Device` 的文件路径。
3. 重新编译并启动网关。程序先连接 MQTT，再打开设备。按 Ctrl+C 退出。

```sh
cmake --build --preset native -j 4
./build-native/gateway
```

| 消息方向 | 默认主题 | QoS |
| --- | --- | --- |
| 网关发布设备数据 | `gateway_to_remote` | 1 |
| 网关订阅远程指令 | `remote_to_gateway` | 1 |

[消息模块](app/app_message.cc) 用十六进制字符串表示设备标识和消息内容。例如，设备标识为 `XX`、消息内容为 `abcd` 时，对应的 JSON 如下。

```json
{"conn_type":1,"id":"5858","msg":"61626364"}
```

对应的二进制帧为 `01 02 04 58 58 61 62 63 64`。前三个字节依次表示连接类型、设备标识长度和消息长度，后面依次为设备标识和消息内容。

## 交叉编译与部署

### RK3588 网关

先在 [ARM64 工具链配置](cmake/aarch64-linux.cmake) 中确认 AArch64 交叉编译器及目标架构的 Paho MQTT、OpenSSL 库路径。检查以下依赖，并在 [AppRunner](app/app_runner.cc) 中配置 MQTT、设备路径和开发板本机的 TCP 监听地址。默认监听端口为 `8080`。

| 依赖 | 构建时查找的位置 |
| --- | --- |
| RKNN Runtime | `thirdparty/rknn/include/` 和 `thirdparty/rknn/lib/librknnrt.so` |
| OpenCV 的 core、imgproc、imgcodecs 模块 | `thirdparty/opencv-linux-aarch64/share/OpenCV/` |

```sh
cmake --preset arm64
cmake --build --preset arm64 -j 4
```

将 `build-arm64/gateway` 部署到开发板，确保所需动态库可加载。在板端按以下结构准备运行目录。

```text
gateway
test_dev_file
models/arcface.rknn
database/face_database_onnx.txt
```

- [模型转换脚本](script/convert_arcface.py) 使用 RKNN 工具将 `models/arcface.onnx` 转为 RK3588 使用的模型。
- [特征库转换脚本](script/convert_database.py) 读取 `database/face_database_onnx.npz` 中的 `names` 和 `features`。输出文本每行包含一个无空白字符的标识和 128 个特征值，以空格分隔。
- 请使用获授权的模型和样本，真实人脸图片与特征库请保留在本地。

### Luckfox 客户端

将 [ARM32 工具链配置](cmake/luckfox-arm32.cmake) 中的 `TOOLCHAIN_DIR` 改为本机 Luckfox SDK 的工具链目录。

```sh
cmake --preset arm32
cmake --build --preset arm32 -j 4
```

将 `build-arm32/tcp_client` 和一张已裁剪的人脸 JPEG 复制到 Luckfox。

### 双板联调

1. **确认两板网络互通。** 以下示例沿用 [AppRunner](app/app_runner.cc) 中的监听地址 `192.168.50.1:8080`。如果 RK3588 的 IP 不同，请在编译前修改 `TcpServer` 的绑定地址，并在 Luckfox 上使用相同的目标 IP。
2. **先启动 RK3588。** 启动 MQTT Broker 后，在 RK3588 的运行目录执行 `./gateway`。网关依次连接 MQTT、打开设备、加载模型和特征库。看到 `Face Server started` 后再连接客户端。
3. **再从 Luckfox 发送图片。** 在客户端所在目录执行 `./tcp_client 192.168.50.1`。出现 `Input image path` 提示后，输入 Luckfox 上的图片路径，例如 `./face.jpg`。
4. **在 RK3588 上检查结果。** 特征提取成功后，查看日志中的 `Face`、`Similarity` 和 `Matched`。Luckfox 上的 `Sent` 只表示图片已发出。若网关打印 `Face extraction failed`，请检查 JPEG 解码及模型推理日志。

#### TCP 帧格式

双方使用[同一套协议](app/include/app_tcp_protocol.h)。帧头共 12 字节，由三个网络字节序的 32 位整数组成，依次表示标识 `FACE`、消息类型和负载字节数。

| 方向 | 类型 | 负载示例 | 大小上限 |
| --- | --- | --- | --- |
| Luckfox → RK3588 | `1`（IMAGE） | JPEG 二进制数据 | 5 MiB |
| RK3588 → Luckfox | `2`（RESULT） | `person_01 0.820000 1` | 1024 字节 |

结果帧的三个字段依次为标识、余弦相似度和匹配标志（`1` 表示匹配，`0` 表示未匹配）。客户端接入回包处理时，应在每次发送图片后从同一连接读取一帧结果。

## 源码与笔记

- [main.cc](main.cc) 和 [AppRunner](app/app_runner.cc) 管理程序启动与退出。
- [Device](app/app_device.cc)、[线程池](app/app_pool.cc) 和 [缓冲区](app/app_buffer.cc) 负责设备读写和异步任务调度。
- [人脸特征提取](app/app_face_recognizer.cc) 和 [特征库匹配](app/app_face_database.cc) 实现板端识别。
- [早期 C 版本学习笔记](app/gcc/README.md) 记录了 Makefile、串口、蓝牙、OTA 和守护进程等内容。当前 CMake 网关目标未集成这些旧版模块。
