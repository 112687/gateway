#include "app_mqtt.h"
#include <log.h>
#include <utility>
#include <exception>

/**
 * @brief 构造函数
 * @param server_uri MQTT 服务器地址，如 "tcp://localhost:1883"
 * @param client_id 客户端唯一标识
 * @param publish_topic 发布消息的主题
 * @param subscribe_topic 订阅消息的主题
 * @param qos 服务质量等级（0、1、2），默认 1
 */
MqttClient::MqttClient(const string &server_uri,
                       const string &client_id,
                       const string &publish_topic,
                       const string &subscribe_topic,
                       int qos)
    : publish_topic_(publish_topic),
      subscribe_topic_(subscribe_topic),
      qos_(qos),
      client_(server_uri, client_id)
{
    // 检查配置参数
    if (publish_topic_.empty() || subscribe_topic_.empty() || qos < 0 || qos > 2)
    {
        throw invalid_argument("Invalid MQTT configuration");
    }
    // 设置心跳间隔
    conn_opts_.set_keep_alive_interval(60);
    // 清理会话
    conn_opts_.set_clean_session(true);
    // 设置超时时间
    conn_opts_.set_connect_timeout(10);
    // 注册回调函数
    client_.set_message_callback([this](mqtt::const_message_ptr msg)
                                 { on_message(msg); });
    log_info("MQTT client initialized");
}

/**
 * @brief 析构函数
 */
MqttClient::~MqttClient()
{// 析构函数中断开连接
    
    disconnect();
}

/**
 * @brief 连接 MQTT 服务器
 * @return 连接成功返回 true，失败返回 false
 */
bool MqttClient::connect()
{
    try
    { // 判断是否已连接
        if (!client_.is_connected())
        {
            // 连接服务器
            client_.connect(conn_opts_)->wait();
            log_info("MQTT client connected");
        }
        // 订阅主题
        client_.subscribe(subscribe_topic_, qos_)->wait();
        log_info("MQTT client subscribed to topic: %s", subscribe_topic_.c_str());
        // 订阅成功
        return true;
    }
    catch (const exception &e)
    {
        // 订阅失败
        log_error("MQTT client failed to subscribe to topic: %s", subscribe_topic_.c_str());
        return false;
    }
}

/**
 * @brief 断开与 MQTT 服务器的连接
 */
void MqttClient::disconnect()
{
    try
    {
        /* code */
        //判断客户端是否处于连接
        if (!client_.is_connected())
        {
            return;
            /* code */
        }
        // 断开连接
        client_.disconnect()->wait();
        log_info("MQTT client disconnected");
        
       }
    catch(const exception& e)
    {
        log_error("MQTT断开连接失败: %s", e.what());
    }
    
}

/**
 * @brief 向配置的发布主题发送消息
 * @param payload 消息内容
 * @return 发布成功返回 true，失败返回 false
 */
bool MqttClient::publish(const string &payload)
{
    try{
        // 发布消息
        if (!client_.is_connected())
        {
            log_error("MQTT client is not connected");
            return false;
        }
        //创建mqtt消息对象
        mqtt::message_ptr msg = mqtt::make_message(publish_topic_, payload);
        //设置服务质量等级
        msg->set_qos(qos_);
        // 发布消息
        client_.publish(msg)->wait();
        log_info("消息发布成功");
        // 发布成功
        return true;
    }
    catch(const exception& e)
    {
        log_error("MQTT发布消息失败: %s", e.what());
        return false;
    }
    
}

/**
 * @brief 注册消息接收回调函数
 * @param callback 回调函数，接收 topic 和 payload 两个参数
 */
void MqttClient::set_recv_callback(RecvCallback callback)
{
     // 加锁，保护回调函数
    lock_guard<mutex> lock(callback_mutex_);

    // 保存上层注册的回调函数
    recv_callback_ = callback;
}

/**
 * @brief 消息接收回调（供 async_client 内部调用）
 * @param msg 接收到的消息对象指针
 */
void MqttClient::on_message(mqtt::const_message_ptr msg)
{
    //判断消息是否有效
    if (!msg)
    {
        log_error("MQTT message is null");
        return;
    }
    try
    {
        //提取消息信息
        string payload = msg->get_payload_str();

        //定义局部回调函数
        RecvCallback callback;
        {
            //加索
            lock_guard<mutex> lock(callback_mutex_);
            //复制已经注册的回调函数
            callback = recv_callback_;
        }
        //判断回调函数是否有效
        if (callback)
        {
            // 执行业务回调函数
            callback(payload);
        }

    }
    catch(const std::exception& e)
    {
        log_error("MQTT消息处理失败: %s", e.what());
    }
    
    
}
