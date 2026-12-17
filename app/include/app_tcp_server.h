#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <atomic>
#include <thread>
#include <mutex>
#include <functional>
#include <fcntl.h>
class TcpServer
{
public:
    // 图片接收回调类型
    using ImageCallback =
        std::function<void(std::vector<uint8_t>)>;

    // 构造函数
    explicit TcpServer(
        const std::string& ip,
        uint16_t port
    );

    // 析构函数
    ~TcpServer();

    // 禁止拷贝
    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;

    // 启动服务端
    bool start();

    // 停止服务端
    void stop();

    // 注册图片接收回调（启动前调用）
    void set_image_callback(ImageCallback callback);


    // 向当前客户端返回人脸识别结果
bool send_result(
    const std::string &name,
    float similarity,
    bool matched);

    // 获取运行状态
    bool is_running() const;

private:
    // 初始化监听 Socket
    bool init_socket();

    // 接收线程执行函数
    void recv_loop();

    // 处理客户端连接
    void handle_client(int client_fd);

private:
    // 服务端配置
    std::string ip_;
    uint16_t port_;

    // Socket 文件描述符
    int server_fd_ = -1;
    int client_fd_ = -1;

    // 线程运行状态
    std::atomic<bool> running_{false};

    // 接收线程
    std::thread recv_thread_;

    // Socket 生命周期保护
    std::mutex socket_mutex_;

    // 图片接收回调
    ImageCallback image_callback_;
};