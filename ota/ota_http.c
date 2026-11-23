#include <curl/curl.h>
#include "ota_http.h"
#include "log/log.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

size_t receive_callback(void *ptr, size_t size, size_t nmemb, void *userdata){

    //将响应数据ptr拷贝到外部容器中
    char *response = (char *)ptr;
    char *json_buf = (char *)userdata;

    int len = size * nmemb;
    memcpy(json_buf, response, len);
    json_buf[len] = '\0';
    return len;


}

/**
 * 访问url，获取json数据
 */
char *ota_http_getJson(char *url){
    CURL *curl= curl_easy_init();
    //配置请求的url
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, receive_callback);
    char *json_buf=(char *)malloc(1024);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, json_buf);

    // 执行情求
    CURLcode res = curl_easy_perform(curl);
    // 检测请求是否成功

    if (res != CURLE_OK){
        log_error("请求%s失败",url);
        curl_easy_cleanup(curl);
        return NULL;
    }
    curl_easy_cleanup(curl);
    return json_buf;

}

/**
 * 访问url, 下载文件到指定位置
 */
int ota_http_download(char *url, char *filename){
    CURL *curl= curl_easy_init();
    //配置请求的url
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, url);

    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, fwrite);


    FILE *fp = fopen(filename, "wb");

    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);

    // 执行情求
    CURLcode res = curl_easy_perform(curl);
    // 检测请求是否成功

    if (res != CURLE_OK){
        log_error("请求%s失败",url);
        curl_easy_cleanup(curl);
        return NULL;
    }
    curl_easy_cleanup(curl);
    fclose(fp);
    return fp;
}