#include <app_message.h>
#include "json/cJSON.h"
#include <log/log.h>
#include <app_common.h>
#include <memory>

/**
 * chars : 1 2 4 XX abcd
 * json : {"conn_type": 1,"id": "5858","msg":"61626364" }
 */
AppCommon common;
string AppMessage::app_message_chars2Json(const vector<char> &chars)
{
    // 从chars中解析conn_type,id_len,msg_len.id,msg
    int conn_type = chars[0];
    int id_len = chars[1];
    int msg_len = chars[2];

    // 检查chars的合法性len是否足够
    if (chars.size() < 3 + id_len + msg_len)
    {
        log_error("chars is not enough");
        return {};
    }
    vector<char> id(chars.begin() + 3, chars.begin() + 3 + id_len);

    std::vector<char> msg(
        chars.begin() + 3 + id_len,
        chars.begin() + 3 + id_len + msg_len);
    // 生成16进制的id和msg的字符串

    string id_hex = common.app_common_chars2Hexstr(id);
    string msg_hex = common.app_common_chars2Hexstr(msg);

    // 生成json字符串
    cJSON *root_obj = cJSON_CreateObject();
    cJSON_AddNumberToObject(root_obj, "conn_type", conn_type);
    cJSON_AddStringToObject(root_obj, "id", id_hex.c_str());
    cJSON_AddStringToObject(root_obj, "msg", msg_hex.c_str());

    string json_str = cJSON_PrintUnformatted(root_obj);

    cJSON_Delete(root_obj);

    return json_str;
}

int AppMessage::app_message_json2Chars(string json_str, vector<char> &chars_buf)
{
    /**
     * json : {"conn_type": 1,"id": "5858","msg":"61626364" }
     * chars : 1 2 4 XX abcd
     *
     */
    // 解析json字符串 用智能指针 cJSON
#include <memory>

    unique_ptr<cJSON, decltype(&cJSON_Delete)> root_obj(
        cJSON_Parse(json_str.c_str()), &cJSON_Delete);
    if (!root_obj)
    {
        log_error("json_str is not valid");
        return -1;
    }

    // 从json中解析conn_type,id_len,msg_len.id,msg
    int conn_type = cJSON_GetNumberValue(cJSON_GetObjectItem(root_obj.get(), "conn_type"));

    string id_hex = cJSON_GetStringValue(cJSON_GetObjectItem(root_obj.get(), "id"));
    string msg_hex = cJSON_GetStringValue(cJSON_GetObjectItem(root_obj.get(), "msg"));

    // 把16进制的id_hex和msg_hex转换为字符数组
    string id = common.app_common_hexstr2Chars(id_hex);
    string msg = common.app_common_hexstr2Chars(msg_hex);

    // 获取id_len,msg_len
    int id_len = id.size();
    int msg_len = msg.size();

    // 合并conn_type,id_len,msg_len.id,msg
    
    chars_buf = {
    static_cast<char>(conn_type),
    static_cast<char>(id_len),
    static_cast<char>(msg_len)
};
    chars_buf.insert(chars_buf.end(), id.begin(), id.end());
    chars_buf.insert(chars_buf.end(), msg.begin(), msg.end());

    // 返回实际写入的字符数组长度
    return chars_buf.size();


}
