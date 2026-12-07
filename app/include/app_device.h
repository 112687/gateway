#if !defined(DEVICE_H)
#define DEVICE_H

#include "app_buffer.h"
#include "app_message.h"
#include "app_pool.h"
#include "app_mqtt.h"
#include "app_common.h"
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <functional>
#include <mutex>
#include <chrono>
#include <cstddef>

using namespace std;

class Device
{
public:
    using process_callback = function<bool(vector<char> &)>;

    Device(
        const string &filename,
        MqttClient &mqtt_client,
        ThreadPool &pool,
        size_t buffer_size = 1024);

    ~Device();

    bool start();

    void stop();

    // 设置读后处理回调函数
    void set_post_callback(process_callback callback);

    // 设置写后处理回调函数
    void set_pre_callback(process_callback callback);

    // 禁止拷贝
    Device(const Device &) = delete;
    Device &operator=(const Device &) = delete;

private:
    // 设备读取线程
    void read_loop();
    // 向MQTT服务器发送消息线程
    void send_task();
    // 向下位机写入数据的任务
    void write_task();
    // 接受MQTT服务器消息的回调函数
    void recevice_msg_callback(const string &json);

private:
    // 设备文件路径
    string filename_;

    // 文件描述符
    int fd_ = -1;

    // MQTT客户端
    MqttClient &mqtt_;

    // 线程池
    ThreadPool &pool_;

    // 消息转换对象
    AppMessage message_;
    //公共对象
    AppCommon common_;

    // 上行、下行缓冲区
    Buffer up_buffer_;
    Buffer down_buffer_;

    // 设备读取线程
    thread read_thread_;

    // 设备运行状态
    atomic<bool> running_{false};

    // 上行任务互斥锁
    mutex send_mutex_;

    // 下行任务互斥锁
    mutex write_mutex_;

    // 上一次写入设备的时间
    chrono::steady_clock::time_point last_write_time_{};

    // 读后处理回调
    process_callback post_read_;    //由下位机模块实现后处理回调函数

    // 写前处理回调
    process_callback pre_write_;    //由下位机模块实现前处理回调函数
};

#endif // DEVICE_H
