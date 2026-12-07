#include "app_mqtt.h"
#include "log/log.h"
#include <thread>
#include <chrono>
#include <string>

using namespace std;

// 接收消息的回调函数
void app_mqtt_recv(const string& json)
{
    log_debug("收到的远程消息数据: %s", json.c_str());
}

int main()
{
    // 创建MQTT客户端
    MqttClient client(
        "ws://127.0.0.1:1883", 
        "gateway_test",
        "gateway_to_remote",
        "remote_to_gateway",
        1
    );

    // 注册接收的回调函数
    client.set_recv_callback(app_mqtt_recv);

    // 连接服务器并订阅主题
    if (!client.connect())
    {
        log_error("MQTT连接失败，退出测试");
        return 1;
    }

    // 发送数据
    string json = R"({"conn_type":1,"id":"5858","msg":"61626364"})";

    if (!client.publish(json))
    {
        log_error("MQTT发送消息失败");
        return 1;
    }

    // 休眠50秒，等待接收远程消息
    this_thread::sleep_for(chrono::seconds(50));

    // 断开连接
    client.disconnect();

    return 0;
}