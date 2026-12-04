#include "app_buffer.h"

#include <array>
#include <iostream>
#include <string>

namespace
{
bool write_message(Buffer& buffer, const std::string& message)
{
    if (buffer.write(message.data(), message.size()) != 0)
    {
        std::cerr << "写入失败: " << message << '\n';
        return false;
    }

    std::cout << "写入: " << message << '\n';
    return true;
}

bool read_message(Buffer& buffer, const std::string& expected)
{
    std::array<char, 100> data{};
    const int len = buffer.read(data.data(), data.size());

    if (len < 0 || static_cast<std::size_t>(len) != expected.size())
    {
        std::cerr << "读取长度不符，期望: " << expected.size()
                  << "，实际: " << len << '\n';
        return false;
    }

    // 按实际长度构造字符串，读取结果不要求以 '\0' 结尾。
    const std::string message(data.data(), static_cast<std::size_t>(len));
    if (message != expected)
    {
        std::cerr << "读取内容不符，期望: " << expected
                  << "，实际: " << message << '\n';
        return false;
    }

    std::cout << "读取: " << message << "，长度: " << len << '\n';
    return true;
}
} // namespace

int main()
{
    // 两条记录连同长度字段共占 (1 + 5) + (1 + 6) = 13 字节。
    Buffer buffer(13);

    if (!write_message(buffer, "abcde") ||
        !write_message(buffer, "fghijk"))
    {
        return 1;
    }

    // 第一次读取时交换缓冲区，随后向新的写缓冲区写入第三条消息。
    if (!read_message(buffer, "abcde") ||
        !write_message(buffer, "123456") ||
        !read_message(buffer, "fghijk") ||
        !read_message(buffer, "123456"))
    {
        return 1;
    }

    const std::string oversized_message = "1234567890abcd";
    if (buffer.write(oversized_message.data(), oversized_message.size()) != -1)
    {
        std::cerr << "超容量写入应当失败\n";
        return 1;
    }

    std::array<char, 100> data{};
    if (buffer.read(data.data(), data.size()) != -1)
    {
        std::cerr << "缓冲区为空时读取应当返回 -1\n";
        return 1;
    }

    std::cout << "缓冲区测试全部通过\n";
    return 0;
}
