#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <mutex>

class TcpClient
{
public:
    // 构造函数
    explicit TcpClient(
        const std::string& ip,
        uint16_t port
    );

    // 析构函数
    ~TcpClient();

    // 禁止拷贝
    TcpClient(const TcpClient&) = delete;
    TcpClient& operator=(const TcpClient&) = delete;

    // 连接服务端
    bool connect();

    // 断开连接
    void disconnect();

    // 发送图片
    bool send_image(
        const std::vector<uint8_t>& image
    );

    // 获取连接状态
    bool is_connected() const;

private:
    // 内部关闭函数，调用前必须持有互斥锁
    void close_socket();

private:
    // 服务端配置
    std::string ip_;
    uint16_t port_;

    // Socket 文件描述符
    int client_fd_ = -1;

    // 保护 Socket 和完整图片发送过程
    mutable std::mutex socket_mutex_;
};