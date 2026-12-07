#include "app_device.h"
#include <log.h>
#include <fcntl.h>
#include <unistd.h>

Device::Device(
    const string &filename,
    MqttClient &mqtt_client,
    ThreadPool &pool,
    size_t buffer_size)
    : filename_(filename),
      mqtt_(mqtt_client),
      pool_(pool),
      up_buffer_(buffer_size),
      down_buffer_(buffer_size)
{
    //设备文件路径不能为空
    if (filename_.empty())
    {
        throw invalid_argument("filename is empty");
    }
    if (buffer_size < 2)
    {
        throw invalid_argument("buffer_size must be at least 2");
    }
    log_info("初始化成功:%s", filename_.c_str());
}

Device::~Device()
{

    //关闭设备文件
    stop();
}

bool Device::start()
{
    //判断设备已经启动
    if (running_)
    {
        log_error("device is already running");
        return true;
    }
    //打开设备文件 以读写模式打开 防止串口成为进程的控制终端 非阻塞模式
    fd_  = open (filename_.c_str(), O_RDWR|O_NOCTTY|O_NONBLOCK);
    if (fd_ == -1)
    {
        log_error("open device file failed:%s", strerror(errno));
        return false;
    }
    //设置设备运行状态为true
    running_ = true;

    try
    {
        //启动设备读取线程
        read_thread_ = thread(&Device::read_loop,this);

        //注册mqtt消息接受回调
        mqtt_.set_recv_callback([this](const string &json)
        {
            recevice_msg_callback(json);
        });
        
    }
    catch(const std::exception& e)
    {
        running_ = false;
        //线程结束
        if( read_thread_.joinable())
        {
            read_thread_.join();
        }
        //关闭设备文件
        close(fd_);
        fd_ = -1;

        
        log_error("start device failed:%s", e.what());
        return false;
    }

    log_info("start device success");

    return true;
}

void Device::stop()
{
    //设置设备运行状态为false
    running_ = false;

    // 注销mqtt
    mqtt_.set_recv_callback(nullptr);

    // 等待读取线程结束
    if( read_thread_.joinable())
    {
        read_thread_.join();
    }

    //关闭线程池
    pool_.shutdown();
    //关闭设备文件
    close(fd_);
    fd_ = -1;

    log_info("stop device success");

}
// 设置读后处理回调
/**
 * 注册从设备读取数据之后的处理函数。
 */
void Device::set_post_callback(process_callback callback)
{
    post_read_ = callback;
}

// 设置写前处理回调
/**
 * 注册写入设备之前处理数据的回调函数。
 */
void Device::set_pre_callback(process_callback callback)
{
    pre_write_ = callback;
}

void Device::read_loop()
{
    /**
     * 由 start() 中创建的独立线程执行，负责持续读取下位机发送的数据。
     */
    while (running_)
    {
        /* code */
        // 读取下位机发送的二进制数据
        vector<char> data(255);
        ssize_t len =read(fd_,data.data(),data.size());
        if (len < 0)
        {
            log_error("read device data failed:%s", strerror(errno));
            continue;
        }
        
        // 调整数据大小
        data.resize(len);
        // 处理读取到的数据
        //读后处理
        if (post_read_)
        {
            if (!post_read_(data)){ //
                continue;
            }
        }
        if(data.empty())
        {
            continue;
        }

        //写入上缓冲区 
        if (up_buffer_.write(data.data(),data.size())!=0)
        {
            log_error("write up buffer failed");
            continue;
        }
        //提交发送任务
        if (!pool_.submit([this](){
            send_task();
        }))
        {
            log_error("submit send task failed");
            
        }
    }
    
}

/**
 * 从上行缓冲区读取一条消息，转换为 JSON 后通过 MQTT 发布。
 * 由 read_loop() 通过线程池异步提交执行，避免阻塞设备读取线程。
 * 互斥锁 send_mutex_ 保证多任务竞争时的线程安全。
 */
void Device::send_task()
{//锁
    lock_guard<mutex> lock(send_mutex_);

    //创建临时缓冲区，用于存放读取的二进制数据
    vector<char> data(255);
    //从上缓冲区获取后处理过的数据
    int len = up_buffer_.read(data.data(), data.size());
    if (len <= 0)
    {
        log_error("read up buffer failed");
        return;
    }
    data.resize(len);

    //将二进制数据转换为JSON字符串
    string json = message_.app_message_chars2Json(data);

    //判断JSON字符串是否为空
    if (json.empty())
    {
        log_error("json is empty");
        return;
    }
    //发布JSON字符串
    if (!mqtt_.publish(json))
    {
        log_error("publish json failed");
        return;
    }
    log_info("mqtt publish json success:%s", json.c_str());

}



/**
 * MQTT 消息接收入口，由 MqttClient 在收到订阅主题消息时触发。
 * 将 JSON 负载解析为字符数组，写入下行缓冲区后通过线程池提交写入任务，
 * 最终由 write_task() 将数据发送给下位机设备。
 */
void Device::recevice_msg_callback(const string &json)
{
    //创建容器，用于存放解析后的字符数组
    vector<char> data;
    //将JSON字符串解析为字符数组
    int len = message_.app_message_json2Chars(json,data);
    
    //判断字符数组是否为空
    if (data.empty())
    {
        log_error("data is empty");
        return;
    }
    //将转换后的数据写入下行缓冲区
    if (down_buffer_.write(data.data(),data.size())!=0)
    {
        log_error("write down buffer failed");
        return;
    }
    //提交写入任务
    if (!pool_.submit([this](){
        write_task();
    }))
    {
        log_error("submit write task failed");
        return;
    }
    log_info("mqtt write json success:%s", json.c_str());

}
/**
 * 从下行缓冲区读取待发送数据，可选执行写前回调后写入下位机设备。
 * 由 recevice_msg_callback() 通过线程池异步提交，write_mutex_ 保证对
 * 下行缓冲区和设备 fd 的并发写入安全。
 */
void Device::write_task()
{
    //加索
    lock_guard<mutex> lock(write_mutex_);

    //临时缓冲区，用于存放写入的二进制数据
    vector<char> data(255);
    //从下行缓冲区获取待写入的数据
    int len = down_buffer_.read(data.data(), data.size());
    if (len <= 0)
    {
        log_error("read down buffer failed");
        return;
    }
    data.resize(len);
    //写前处理
    if (pre_write_)
    {
        if (!pre_write_(data)){
            log_error("pre_write failed");
            return;
        }
    }
    //判断数据是否为空
    if (data.empty())
    {
        log_error("data is empty");
        return;
    }
    //把处理完的数据写入设备文件
    ssize_t write_len = write(fd_,data.data(),data.size());
    if (write_len < 0)
    {
        log_error("write device data failed:%s", strerror(errno));
        return;
    }

    // 更新最新时间
    long last_write_time_ = common_.app_common_getCurrentTime();


    log_info("write device data success:longther:%zd", write_len);

}