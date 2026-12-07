#if !defined(APP_MQTT_H)
#define APP_MQTT_H
#include <mqtt/async_client.h>
#include <string>
#include <functional>
#include <mutex>

using namespace std;


class MqttClient
{
public:
    // 消息接收回调类型
    using RecvCallback = function<void(const string&)>;

    // 构造函数
    MqttClient(const string& server_uri,
               const string& client_id,
               const string& publish_topic,
               const string& subscribe_topic,
               int qos = 1);

    // 析构函数
    ~MqttClient();

    // 连接服务器并订阅主题
    bool connect();

    // 断开连接
    void disconnect();

    // 发布消息
    bool publish(const string& payload);

    // 注册消息接收回调
    void set_recv_callback(RecvCallback callback);

    // 禁止拷贝
    MqttClient(const MqttClient&) = delete;
    MqttClient& operator=(const MqttClient&) = delete;

private:
    // 处理接收到的消息
    void on_message(mqtt::const_message_ptr msg);

private:
    string publish_topic_;       // 发布主题
    string subscribe_topic_;     // 订阅主题
    int qos_;                         // 服务质量等级

    RecvCallback recv_callback_;      // 消息接收回调
    mutex callback_mutex_;       // 保护回调函数

    mqtt::connect_options conn_opts_; // 连接配置
    mqtt::async_client client_;       // MQTT客户端
};



#endif // APP_MQTT_H
