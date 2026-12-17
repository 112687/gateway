#include "app_tcp_client.h"
#include "app_tcp_protocol.h"

#include <iostream>
#include <cstdio>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

// 构造函数
TcpClient::TcpClient(
    const std::string& ip,
    uint16_t port)
    : ip_(ip),
      port_(port)
{
}

// 析构函数
TcpClient::~TcpClient()
{
    disconnect();
}

// 连接服务端
bool TcpClient::connect()
{
    std::lock_guard<std::mutex> lock(socket_mutex_);

    // 已经建立连接
    if (client_fd_ != -1)
        return true;

    // 创建 TCP Socket
    client_fd_ = socket(AF_INET, SOCK_STREAM, 0);

    if (client_fd_ == -1)
    {
        perror("socket");
        return false;
    }

    // 初始化服务端地址
    sockaddr_in server_addr{};

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port_);

    if (inet_pton(
            AF_INET,
            ip_.c_str(),
            &server_addr.sin_addr) != 1)
    {
        std::cerr << "Invalid server IP\n";

        close_socket();
        return false;
    }

    // 建立 TCP 连接
    if (::connect(
            client_fd_,
            reinterpret_cast<sockaddr*>(&server_addr),
            sizeof(server_addr)) == -1)
    {
        perror("connect");

        close_socket();
        return false;
    }

    std::cout << "TCP client connected: "
              << ip_ << ":" << port_
              << std::endl;

    return true;
}

// 发送图片
bool TcpClient::send_image(
    const std::vector<uint8_t>& image)
{
    // 检查图片大小
    if (image.empty() ||
        image.size() > protocol::MAX_IMAGE_SIZE)
    {
        std::cerr << "Invalid image size\n";
        return false;
    }

    std::lock_guard<std::mutex> lock(socket_mutex_);

    // 检查连接状态
    if (client_fd_ == -1)
    {
        std::cerr << "TCP client not connected\n";
        return false;
    }

    // 调用公共协议层发送图片
    if (!protocol::send_image(client_fd_, image))
    {
        std::cerr << "Send image failed\n";

        // 发送失败后，当前数据帧可能不完整
        // 必须关闭连接，避免后续协议解析错误
        close_socket();

        return false;
    }

    return true;
}

// 内部关闭 Socket
void TcpClient::close_socket()
{
    if (client_fd_ != -1)
    {
        close(client_fd_);
        client_fd_ = -1;
    }
}

// 主动断开连接
void TcpClient::disconnect()
{
    std::lock_guard<std::mutex> lock(socket_mutex_);

    if (client_fd_ == -1)
        return;

    close_socket();

    std::cout << "TCP client disconnected\n";
}

// 获取连接状态
bool TcpClient::is_connected() const
{
    std::lock_guard<std::mutex> lock(socket_mutex_);

    return client_fd_ != -1;
}