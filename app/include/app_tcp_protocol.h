
#pragma once

#include <cstdint>
#include <cstddef>
#include <cerrno>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <locale>
#include <utility>

#include <sys/socket.h>
#include <arpa/inet.h>

namespace protocol
{

// 协议标识：ASCII "FACE"
constexpr uint32_t MAGIC = 0x46414345;

// 最大图片大小：5 MiB
constexpr uint32_t MAX_IMAGE_SIZE = 5 * 1024 * 1024;

// 最大识别结果大小：1024 Byte
constexpr uint32_t MAX_RESULT_SIZE = 1024;

// 消息类型
enum class MessageType : uint32_t
{
    IMAGE = 1,
    RESULT = 2
};

// 消息头
struct Header
{
    uint32_t magic;
    uint32_t type;
    uint32_t length;
};

static_assert(sizeof(Header) == 12);

// 人脸识别结果
struct RecognitionResult
{
    std::string name = "unknown";
    float similarity = -1.0f;
    bool matched = false;
};

// 完整发送数据
inline bool send_all(
    int fd,
    const void* data,
    size_t length)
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
inline bool recv_all(
    int fd,
    void* data,
    size_t length)
{
    auto* buffer =
        static_cast<uint8_t*>(data);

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

// 发送消息头
inline bool send_header(
    int fd,
    MessageType type,
    uint32_t length)
{
    Header header{};

    header.magic = htonl(MAGIC);

    header.type = htonl(
        static_cast<uint32_t>(type)
    );

    header.length = htonl(length);

    return send_all(
        fd,
        &header,
        sizeof(header)
    );
}

// 接收并校验消息头
inline bool recv_header(
    int fd,
    MessageType expected_type,
    uint32_t max_length,
    Header& header)
{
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
        static_cast<uint32_t>(expected_type))
        return false;

    // 校验数据长度
    if (header.length == 0 ||
        header.length > max_length)
        return false;

    return true;
}

// 发送一张完整图片
inline bool send_image(
    int fd,
    const std::vector<uint8_t>& image)
{
    if (image.empty() ||
        image.size() > MAX_IMAGE_SIZE)
        return false;

    // 发送消息头
    if (!send_header(
            fd,
            MessageType::IMAGE,
            static_cast<uint32_t>(image.size())))
        return false;

    // 发送图片数据
    return send_all(
        fd,
        image.data(),
        image.size()
    );
}

// 接收一张完整图片
inline bool recv_image(
    int fd,
    std::vector<uint8_t>& image)
{
    image.clear();

    Header header{};

    // 接收并校验消息头
    if (!recv_header(
            fd,
            MessageType::IMAGE,
            MAX_IMAGE_SIZE,
            header))
        return false;

    // 分配图片缓冲区
    image.resize(header.length);

    // 接收完整图片
    if (!recv_all(
            fd,
            image.data(),
            image.size()))
    {
        image.clear();
        return false;
    }

    return true;
}

// 发送人脸识别结果
inline bool send_result(
    int fd,
    const std::string& name,
    float similarity,
    bool matched)
{
    // 校验姓名
    if (name.empty() ||
        name.find_first_of(" \t\r\n\v\f") !=
            std::string::npos)
        return false;

    // 校验余弦相似度
    if (!std::isfinite(similarity) ||
        similarity < -1.0f ||
        similarity > 1.0f)
        return false;

    // 将识别结果序列化为文本
    std::ostringstream oss;

    oss.imbue(std::locale::classic());

    oss << name << " "
        << std::fixed
        << std::setprecision(6)
        << similarity << " "
        << (matched ? 1 : 0);

    const std::string payload = oss.str();

    if (payload.empty() ||
        payload.size() > MAX_RESULT_SIZE)
        return false;

    // 发送消息头
    if (!send_header(
            fd,
            MessageType::RESULT,
            static_cast<uint32_t>(payload.size())))
        return false;

    // 发送识别结果
    return send_all(
        fd,
        payload.data(),
        payload.size()
    );
}

// 接收人脸识别结果
inline bool recv_result(
    int fd,
    RecognitionResult& result)
{
    // 清除上一次识别结果
    result = RecognitionResult{};

    Header header{};

    // 接收并校验消息头
    if (!recv_header(
            fd,
            MessageType::RESULT,
            MAX_RESULT_SIZE,
            header))
        return false;

    // 分配结果缓冲区
    std::string payload(header.length, '\0');

    // 接收完整识别结果
    if (!recv_all(
            fd,
            payload.data(),
            payload.size()))
        return false;

    // 解析识别结果
    std::istringstream iss(payload);

    iss.imbue(std::locale::classic());

    RecognitionResult parsed;

    int matched = 0;

    if (!(iss >> parsed.name
              >> parsed.similarity
              >> matched))
        return false;

    // 校验匹配状态
    if (matched != 0 && matched != 1)
        return false;

    // 校验相似度
    if (!std::isfinite(parsed.similarity) ||
        parsed.similarity < -1.0f ||
        parsed.similarity > 1.0f)
        return false;

    // 拒绝多余字段
    std::string extra;

    if (iss >> extra)
        return false;

    parsed.matched = (matched == 1);

    result = std::move(parsed);

    return true;
}

} // namespace protocol
