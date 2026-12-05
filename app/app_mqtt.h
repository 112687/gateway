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
    // 消息接收回调函数类型
    using RecvCallback = std::function<void(
        const std::string& topic,
        const std::string& payload)>;

    // 构造函数
    MqttClient(const std::string& server_uri,
               const std::string& client_id,
               const std::string& publish_topic,
               const std::string& subscribe_topic,
               int qos = 1);

    // 析构函数
    ~MqttClient();

    // 连接服务器
    bool connect();

    // 断开连接
    void disconnect();

    // 发布消息
    bool publish(const std::string& payload);

    // 订阅配置中的主题
    bool subscribe();

    // 注册消息接收回调
    void set_recv_callback(RecvCallback callback);

    // 查询连接状态
    bool is_connected() const;

    // 禁止拷贝
    MqttClient(const MqttClient&) = delete;
    MqttClient& operator=(const MqttClient&) = delete;

private:
    // 处理连接成功事件
    void on_connected(const std::string& cause);

    // 处理连接丢失事件
    void on_connection_lost(const std::string& cause);

    // 处理接收到的消息
    void on_message(mqtt::const_message_ptr msg);

private:
    // 发布和订阅配置
    std::string publish_topic_;
    std::string subscribe_topic_;
    int qos_;

    // 消息接收回调
    RecvCallback recv_callback_;
    std::mutex callback_mutex_;

    // MQTT 连接配置
    mqtt::connect_options conn_opts_;

    // MQTT 客户端对象
    mqtt::async_client client_;
};


#endif // APP_MQTT_H
