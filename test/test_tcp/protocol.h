#pragma once

#include <cstdint>
#include <cstddef>
#include <cerrno>
#include <vector>

#include <sys/socket.h>
#include <arpa/inet.h>

namespace protocol
{

// 协议标识：ASCII "FACE"
constexpr uint32_t MAGIC = 0x46414345;

// 最大图片大小：5 MiB
constexpr uint32_t MAX_IMAGE_SIZE = 5 * 1024 * 1024;

// 消息类型
enum class MessageType : uint32_t
{
    IMAGE = 1
};

// 消息头
struct Header
{
    uint32_t magic;
    uint32_t type;
    uint32_t length;
};

static_assert(sizeof(Header) == 12);

// 完整发送数据
inline bool send_all(int fd, const void* data, size_t length)
{
    const auto* buffer =
        static_cast<const uint8_t*>(data);

    size_t total = 0;

    while (total < length)
    {
        ssize_t n = send(
            fd,
            buffer + total,
            length - total,
            MSG_NOSIGNAL
        );

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return false;

        total += static_cast<size_t>(n);
    }

    return true;
}

// 完整接收数据
inline bool recv_all(int fd, void* data, size_t length)
{
    auto* buffer = static_cast<uint8_t*>(data);

    size_t total = 0;

    while (total < length)
    {
        ssize_t n = recv(
            fd,
            buffer + total,
            length - total,
            0
        );

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return false;

        total += static_cast<size_t>(n);
    }

    return true;
}

// 发送一张完整图片
inline bool send_image(
    int fd,
    const std::vector<uint8_t>& image)
{
    if (image.empty() || image.size() > MAX_IMAGE_SIZE)
        return false;

    Header header{};

    header.magic = htonl(MAGIC);

    header.type = htonl(
        static_cast<uint32_t>(MessageType::IMAGE)
    );

    header.length = htonl(
        static_cast<uint32_t>(image.size())
    );

    // 先发送消息头
    if (!send_all(fd, &header, sizeof(header)))
        return false;

    // 再发送图片数据
    return send_all(fd, image.data(), image.size());
}

// 接收一张完整图片
inline bool recv_image(
    int fd,
    std::vector<uint8_t>& image)
{
    image.clear();

    Header header{};

    // 先接收固定长度消息头
    if (!recv_all(fd, &header, sizeof(header)))
        return false;

    // 网络字节序转换为主机字节序
    header.magic = ntohl(header.magic);
    header.type = ntohl(header.type);
    header.length = ntohl(header.length);

    // 校验协议标识
    if (header.magic != MAGIC)
        return false;

    // 校验消息类型
    if (header.type !=
        static_cast<uint32_t>(MessageType::IMAGE))
        return false;

    // 校验数据长度
    if (header.length == 0 ||
        header.length > MAX_IMAGE_SIZE)
        return false;

    // 分配图片缓冲区
    image.resize(header.length);

    // 接收完整图片
    if (!recv_all(fd, image.data(), image.size()))
    {
        image.clear();
        return false;
    }

    return true;
}

} // namespace protocol