#include "app_tcp_server.h"
#include "app_tcp_protocol.h"

#include <iostream>
#include <cstdio>
#include <utility>
#include <exception>
#include <cerrno>
#include <sys/time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <poll.h>

// 构造函数
TcpServer::TcpServer(
    const std::string &ip,
    uint16_t port)
    : ip_(ip),
      port_(port)
{
}

// 析构函数
TcpServer::~TcpServer()
{
    stop();
}

// 初始化监听 Socket
bool TcpServer::init_socket()
{
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd_ == -1)
    {
        perror("socket");
        return false;
    }

    // 设置地址复用
    int opt = 1;

    // 将监听 Socket 设置为非阻塞模式
    int flags = fcntl(server_fd_, F_GETFL, 0);

    if (flags == -1 ||
        fcntl(server_fd_, F_SETFL, flags | O_NONBLOCK) == -1)
    {
        perror("fcntl");

        close(server_fd_);
        server_fd_ = -1;

        return false;
    }

    if (setsockopt(
            server_fd_,
            SOL_SOCKET,
            SO_REUSEADDR,
            &opt,
            sizeof(opt)) == -1)
    {
        perror("setsockopt");

        close(server_fd_);
        server_fd_ = -1;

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

        close(server_fd_);
        server_fd_ = -1;

        return false;
    }

    // 绑定地址
    if (bind(
            server_fd_,
            reinterpret_cast<sockaddr *>(&server_addr),
            sizeof(server_addr)) == -1)
    {
        perror("bind");

        close(server_fd_);
        server_fd_ = -1;

        return false;
    }

    // 监听连接
    if (listen(server_fd_, 5) == -1)
    {
        perror("listen");

        close(server_fd_);
        server_fd_ = -1;

        return false;
    }

    return true;
}

// 启动服务端
bool TcpServer::start()
{
    if (running_)
        return true;

    // 清理上一次运行留下的资源
    stop();

    if (!init_socket())
        return false;

    running_ = true;

    try
    {
        recv_thread_ = std::thread(
            &TcpServer::recv_loop,
            this);
    }
    catch (const std::exception &e)
    {
        running_ = false;

        close(server_fd_);
        server_fd_ = -1;

        std::cerr << "Create receive thread failed: "
                  << e.what() << std::endl;

        return false;
    }

    std::cout << "TCP server started: "
              << ip_ << ":" << port_
              << std::endl;

    return true;
}

// 接收线程
void TcpServer::recv_loop()
{
    while (running_)
    {
        // 等待监听 Socket 就绪
        pollfd pfd{};

        pfd.fd = server_fd_;
        pfd.events = POLLIN;

        int ret = poll(&pfd, 1, 200);

        if (!running_)
            break;

        if (ret < 0)
        {
            if (errno == EINTR)
                continue;

            perror("poll");
            break;
        }

        // 超时，重新检查 running_
        if (ret == 0)
            continue;

        if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL))
            break;

        if (!(pfd.revents & POLLIN))
            continue;

        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);

        int fd = accept(
            server_fd_,
            reinterpret_cast<sockaddr *>(&client_addr),
            &client_len);

        if (fd == -1)
        {
            if (errno == EINTR ||
                errno == ECONNABORTED ||
                errno == EAGAIN ||
                errno == EWOULDBLOCK)
            {
                continue;
            }

            perror("accept");
            break;
        }

        // 设置客户端 Socket 发送超时
        timeval timeout{};
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;

        if (setsockopt(
                fd,
                SOL_SOCKET,
                SO_SNDTIMEO,
                &timeout,
                sizeof(timeout)) == -1)
        {
            perror("setsockopt SO_SNDTIMEO");

            close(fd);
            continue;
        }

        // 保存客户端 Socket
        {
            std::lock_guard<std::mutex> lock(
                socket_mutex_);

            if (!running_)
            {
                close(fd);
                break;
            }

            client_fd_ = fd;
        }

        char client_ip[INET_ADDRSTRLEN]{};

        inet_ntop(
            AF_INET,
            &client_addr.sin_addr,
            client_ip,
            sizeof(client_ip));

        std::cout << "Client connected: "
                  << client_ip << ":"
                  << ntohs(client_addr.sin_port)
                  << std::endl;

        // 处理当前客户端
        try
        {
            handle_client(fd);
        }
        catch (const std::exception &e)
        {
            std::cerr << "Client processing failed: "
                      << e.what() << std::endl;
        }
        catch (...)
        {
            std::cerr << "Unknown client error\n";
        }

        // 由接收线程负责关闭客户端 Socket
        {
            std::lock_guard<std::mutex> lock(
                socket_mutex_);

            close(client_fd_);
            client_fd_ = -1;
        }

        std::cout << "Client disconnected\n";
    }

    running_ = false;
}

// 处理客户端图片数据
void TcpServer::handle_client(int client_fd)
{
    std::vector<uint8_t> image;

    while (running_)
    {
        // 接收完整图片
        if (!protocol::recv_image(client_fd, image))
            break;

        if (!running_)
            break;

        // 将图片交给业务层
        if (image_callback_)
        {
            image_callback_(std::move(image));
        }
    }
}

// 停止服务端
void TcpServer::stop()
{
    running_ = false;

    // 解除客户端 recv() 阻塞
    {
        std::lock_guard<std::mutex> lock(
            socket_mutex_);

        if (client_fd_ != -1)
        {
            shutdown(client_fd_, SHUT_RDWR);
        }
    }

    // 等待接收线程退出
    if (recv_thread_.joinable())
    {
        recv_thread_.join();
    }

    // 接收线程退出后关闭监听 Socket
    if (server_fd_ != -1)
    {
        close(server_fd_);
        server_fd_ = -1;

        std::cout << "TCP server stopped\n";
    }
}

// 注册图片接收回调
void TcpServer::set_image_callback(
    ImageCallback callback)
{
    // 只允许在线程未启动或已回收时修改回调
    if (recv_thread_.joinable())
    {
        std::cerr << "Cannot change callback before stop()\n";
        return;
    }

    image_callback_ = std::move(callback);
}
// 发送人脸识别结果
bool TcpServer::send_result(
    const std::string &name,
    float similarity,
    bool matched)
{
    std::lock_guard<std::mutex> lock(socket_mutex_);

    if (!running_ || client_fd_ == -1)
    {
        return false;
    }

    if (!protocol::send_result(
            client_fd_,
            name,
            similarity,
            matched))
    {
        // 发送失败，断开当前连接
        shutdown(client_fd_, SHUT_RDWR);
        return false;
    }

    return true;
}
// 获取运行状态
bool TcpServer::is_running() const
{
    return running_.load();
}