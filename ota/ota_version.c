#include "log/log.h"
#include "ota_version.h"
#include <unistd.h>
#include "ota_http.h"
#include "json/cJSON.h"
#include <openssl/sha.h>
#include <sys/reboot.h>
#include <string.h>
 

/**
 * 获取文件的SHA1哈希值（40位16进制字符串）
 * 相同文件返回相同的哈希值，可用于判断文件是否相同
 * linux命令生成：sha1sum 文件名
 * 此函数可以利用AI工具帮我们生成
 */
static char *get_file_sha(char *filepath) {
    FILE *file = fopen(filepath, "rb");
    if (!file) {
        perror("Failed to open file");
        return NULL;
}

    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA_CTX sha1;
SHA1_Init(&sha1);

    const int bufSize = 32768;
    unsigned char *buffer = (unsigned char *)malloc(bufSize);
    if (!buffer) {
        perror("Failed to allocate memory");
        fclose(file);
        return NULL;
}

    int bytesRead;
    while ((bytesRead = fread(buffer, 1, bufSize, file)) > 0) {
        SHA1_Update(&sha1, buffer, bytesRead);
}

    SHA1_Final(hash, &sha1);
    fclose(file);
free(buffer);

    char *outputBuffer = (char *)malloc(SHA_DIGEST_LENGTH * 2 + 1);
    if (!outputBuffer) {
        perror("Failed to allocate memory");
        return NULL;
}

    for (int i = 0; i < SHA_DIGEST_LENGTH; i++) {
        sprintf(outputBuffer + (i * 2), "%02x", hash[i]);
}

    return outputBuffer;
}

 /**
  * 版本检测更新
  */
int ota_version_checkUpdate(){
    //获取远程版本信息json
    char *json = ota_http_getJson(OTA_URL_FILEINFO);
    //解析json,得到版本固件号和hash值
    cJSON *root = cJSON_Parse(json);
    int major = cJSON_GetObjectItem(root, "major")->valueint;
    int minor = cJSON_GetObjectItem(root, "minor")->valueint;
    int patch = cJSON_GetObjectItem(root, "patch")->valueint;

    log_info("线上版本: %d.%d.%d",major,minor,patch);

    log_info("本地版本: %d.%d.%d",VERSION_MAJOR,VERSION_MINOR,VERSION_PATCH);


    // 比较本地版本号和远程版本号,如果本地大于等于远程,则不更新
    if(VERSION_MAJOR > major 
        ||(VERSION_MINOR > minor&&VERSION_MAJOR==major) 
        ||(minor==VERSION_MINOR && VERSION_PATCH >= patch) ){
        log_info("当前版本已经是最新版本");
        return 0;
    }

    int result  = ota_http_download(OTA_URL_DOWNLOAD,OTA_LOCAL_FILE_PATH);
    if(result!=0)
    {
        log_error("下载固件失败");
        return -1;
    }
    log_info("下载固件成功");
    char *remote_hash = cJSON_GetObjectItem(root, "sha1")->valuestring;
    char *local_hash = get_file_sha(OTA_LOCAL_FILE_PATH);
    if(strcmp(remote_hash,local_hash)!=0){
        log_error("固件文件不一致");

        unlink(OTA_LOCAL_FILE_PATH);
        free(local_hash);
        return -1;

    }
    log_info("固件文件一致");

    reboot(RB_AUTOBOOT);//要求当前是root用户
    return 0;

}

/**
 * 输出当前版本号
 */
void ota_version_printVersion(){
    log_info("当前版本: %d.%d.%d",VERSION_MAJOR,VERSION_MINOR,VERSION_PATCH);
}

/**
 * 每日检查是否需要更新
 */
int ota_version_checkDailyUpdate(){
    while(1){
        ota_version_checkUpdate();
        sleep(24*60*60);
    }
}
