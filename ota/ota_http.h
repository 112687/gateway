#if !defined(__OTA_HTTP_H)
#define __OTA_HTTP_H

#define OTA_URL_FILEINFO "http://10.2.101.174:8000/fileinfo.json"
#define OTA_URL_DOWNLOAD "http://10.2.101.174:8000/download/gateway"
// #define OTA_LOCAL_FILE_PATH "/home/zxf/gateway.update"  // 测试使用
#define OTA_LOCAL_FILE_PATH "/home/wfh/gateway.update" // 正式使用

/**
 * 访问url，获取json数据
 */
char *ota_http_getJson(char *url);

/**
 * 访问url, 下载文件到指定位置
 */
int ota_http_download(char *url, char *filename);

#endif // __OTA_HTTP_H