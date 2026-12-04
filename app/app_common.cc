#include "app_common.h"
#include <chrono>

long AppCommon::app_common_getCurrentTime()
{
    // 获取当前系统时间

    const auto now = chrono::system_clock::now();
    // 获取从纪元起的时间
    const auto epoch = now.time_since_epoch();
    // 转换成毫秒级
    return chrono::duration_cast<chrono::milliseconds>(epoch).count();
}
/**
 * [abcd]=> "61626364"
 */
string AppCommon::app_common_chars2Hexstr(const vector<char> &chars)
{
    // 获取长度
    int len = chars.size();
    // 申请16进制的字符串空间

    string hexstr(len * 2, '\0');

    // 按字节转换16进制
    for (int i = 0; i < len; i++)
    {
        // 获取字符
        char ch = chars[i];
        // 转换为16进制
        sprintf(hexstr.data() + i * 2, "%02x", ch);
    }

    return hexstr;
}

string AppCommon::app_common_hexstr2Chars(const string &hexstr)
{
    // 获取hexstr的长度
    int len = hexstr.size();

    // 申请字符数组
    string chars(len / 2, '\0');

    for (int i = 0; i < len; i += 2)
    {
        // 获取16进制字符
        char ch = hexstr[i];
        // 转换为10进制
        unsigned int value = 0;
        sscanf(hexstr.c_str() + i, "%2x", &value);
        chars[i / 2] = static_cast<char>(value);
    }

    return chars;
}
