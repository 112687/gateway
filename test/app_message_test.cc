#include "app_message.h"
#include <iostream>
#include <string>
#include <vector>

int main()
{
    AppMessage message;

    // 原始 JSON 消息
    std::string json_str =
        R"({"conn_type":1,"id":"5858","msg":"61626364"})";

    std::cout << "原始 JSON: " << json_str << std::endl;

    // JSON 格式消息转为字符数组格式消息
    std::vector<char> chars_buff;
    const int chars_len =
        message.app_message_json2Chars(json_str, chars_buff);

    if (chars_len < 0)
    {
        std::cerr << "JSON 转换失败" << std::endl;
        return 1;
    }

    std::cout << "chars_len: "
              << chars_len << std::endl;

    std::cout << "chars_data: "
              << std::string(chars_buff.begin(), chars_buff.end())
              << std::endl;

    // 字符数组格式消息转为 JSON 格式消息
    std::string json =
        message.app_message_chars2Json(chars_buff);

    if (json.empty())
    {
        std::cerr << "字符数组转换失败" << std::endl;
        return 1;
    }

    std::cout << "转换后的 JSON: "
              << json << std::endl;

    return 0;
}
