#define _GNU_SOURCE

#include "app_device.h"
// #include "app_message.h"
#include "log/log.h"
#include "app_pool.h"
#include "app_mqtt.h"
// #include "app_common.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define DEVICE_BUFFER_SIZE 1024
static Device *device;
/**
 * 初始化
 */
Device *app_device_init(char *filename){

    if(device != NULL){
        return device;
    }
    //申请空间
    device = (Device *)malloc(sizeof(Device));
    //初始化device的各个成员
    device->filename = filename;
    device->fd = open(filename, O_RDWR);
    device->upbuffer = add_Buffer_Init(DEVICE_BUFFER_SIZE);
    device->downbuffer = add_Buffer_Init(DEVICE_BUFFER_SIZE);
    device->is_running = 0;
    device->post_read = NULL;
    device->pre_write = NULL;


    /**初始化线程池
     * 初始化mqtt
     *  
     **/
    app_pool_init(5);
    app_mqtt_init();


    return device;

}



static int send_msg_fun(void *arg){
   //从上行缓冲区中读取一个字符数组message数组
    char data_buf[128];

   int data_len =  add_Buffer_Read(device->upbuffer,data_buf, sizeof(data_buf));

   //将字符数组message转换成json
   char *json = app_message_chars2Json(data_buf, data_len);

   //发送json给mqtt模块
   int result = app_mqtt_send(json);
   if(result == 0){
       log_info("发送成功");
       return 0;
   }else{
       log_error("发送失败");
       return -1; 
   }



}
// 不断从串口文件中读取数据的线程函数
static void *read_thread_fun(void *arg){
    while(device -> is_running){
        //串口文件中读取数据
        char data_buf[128];
        ssize_t data_len = read(device->fd, data_buf, sizeof(data_buf));
        //将蓝牙数据转换成字符数组message
        if(data_len > 0 && device -> post_read){
            data_len = device->post_read(data_buf, data_len);
        }
        /* Partial UART frames and failed reads are not publishable messages. */
        if (data_len <= 0) {
            continue;
        }
            //将message写入上行缓冲区
            add_Buffer_Write(device->upbuffer, data_buf, data_len);

            //将发送消息的任务交给线程池模块完成(添加一个发送消息的任务:send_msg_fun)
            app_pool_addTask(send_msg_fun, NULL);

        
    }
    return NULL;
} 
static int write_task_fun(void *arg){ 
    Device *device = (Device *)arg;
    //从下行缓冲区中读取一个字符数组message数组
    char data_buf[128];
    
    
    int data_len = add_Buffer_Read(device->downbuffer, data_buf, sizeof(data_buf));
    //把字符数组messsage转换成蓝牙数据

    if (device->pre_write){

        data_len = device->pre_write(data_buf, data_len);

    }
    //在准备写入文件前，限制两次写入的时间差要大于200ms
    long distance  = app_common_getCurrentTime() - device->last_write_time;
    if(distance < 200){
        usleep((200 - distance)*1000);
    }

    //把蓝牙数据写入串口文件


    ssize_t len =write(device->fd, data_buf, data_len);

    if(len != data_len){
        log_error("写入失败");
        return -1;
    }else{
        log_info("写入成功");
        log_info("写入的蓝牙串口成功:%.*s", data_len, data_buf);
        //保存时间
        device->last_write_time = app_common_getCurrentTime();
        return 0;
    }

}



//处理接收接收的远程消息的回调函数
static int recv_msg_callback(char *json)
{
    //将json转换成字符数组message
    char data_buf[128];
    int data_len = app_message_json2Chars(json, data_buf,sizeof(data_buf));

    //将message写入下行缓冲区
    add_Buffer_Write(device->downbuffer, data_buf, data_len);


    //将后面写入蓝牙模块的串口文件的任务交给线程池模块完成(添加一个将下行缓冲区数据写入蓝牙模块的串口文件的任务)
    return app_pool_addTask(write_task_fun, device);
}

/**
 * 启动
 */
int app_device_start(){
    if(device -> is_running==1){
        log_error("线程已经在运行");
        return 0;
    }
    device->is_running = 1;


    //启动多线程去读蓝牙的数据 上行流程
    pthread_create(&device->read_thread, NULL, read_thread_fun, NULL);

    //启动下行流程 :给mqtt模块注册一个接收远程消息的回调函数
    app_mqtt_registerRecvcallback(recv_msg_callback);

 return 0;
}

 /**
  * 停止
  */
void app_device_close(){
    //关闭文件
    close(device->fd);
    //释放buffer
    Buffer_Destroy(device->upbuffer);
    Buffer_Destroy(device->downbuffer);
    //取消读线程
    pthread_cancel(device->read_thread);
    pthread_join(device->read_thread, NULL);


 }


 
