#include "app_device.h"
#include "app_mqtt.h"
#include "app_pool.h"
#include "log.h"

#include <iostream>
#include <thread>
#include <chrono>

using namespace std;

int main()
{
    // 1. 初始化线程池，创建5个工作线程
    ThreadPool pool(5, 100);

    // 2. 初始化 MQTT 客户端
    MqttClient mqtt(
        "ws://127.0.0.1:1883",
        "gateway_device_test",
        "gateway_to_remote",
        "remote_to_gateway",
        1
    );

    // 3. 连接 MQTT 服务器
    if (!mqtt.connect())
    {
        log_error("MQTT 连接失败");
        return -1;
    }

    // 4. 初始化设备
    Device device("/home/wfh/桌面/GateWay/test_dev_file", mqtt, pool);

    // 5. 启动设备
    if (!device.start())
    {
        log_error("设备启动失败");
        return -1;
    }

    log_info("设备测试程序启动成功");

    // 6. 保持程序运行，等待测试消息
    cout << "按 Enter 键结束测试..." << endl;
    cin.get();

    // 7. 停止设备
    device.stop();

    // 8. 断开 MQTT 连接
    mqtt.disconnect();

    return 0;
}