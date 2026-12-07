#include "app_runner.h"
#include "app_pool.h"
#include "app_mqtt.h"
#include "app_device.h"
#include "log.h"

#include <thread>
#include <chrono>
#include <exception>

using namespace std;
atomic<bool> AppRunner::running_ = false;

int AppRunner::run()
{
    running_ = true;
    // 注册系统退出信号处理函数
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    try
    {
        // 初始化线程
        ThreadPool pool(5, 100);

        // 初始化MQTT客户端
        MqttClient client(
            "ws://127.0.0.1:1883",
            "gateway_test",
            "gateway_to_remote",
            "remote_to_gateway",
            1);
        // 连接MQTT服务器
        if (!client.connect())
        {
            log_error("MQTT连接失败，退出测试");
            return -1;
        }
        // 初始化设备
        Device device("/home/wfh/桌面/GateWay/test_dev_file", client, pool, 1024);

        if (!device.start())
        {
            log_error("start device failed");
            return -1;
        }

        log_info("start device success");

        while (running_)
        {
            this_thread::sleep_for(chrono::seconds(1));
        }
        log_info("stopping device success");
        device.stop();

        log_info("stop device success");
        // 断开MQTT连接
        client.disconnect();

        // 退出成功
        log_info("exit success");
        return 0;
    }
    catch (const std::exception &e)
    {
        log_error("exit failed:%s", e.what());
        return -1;
    }
}

void AppRunner::signal_handler(int signum)
{
    running_ = false;
}
