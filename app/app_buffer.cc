#include "app_buffer.h"
#include "log/log.h"
#include <cstring>
#include <limits>

Buffer::Buffer(size_t size) : capacity_(size)
{

    // 初始化双缓冲区
    buffers[0].pBuffer.resize(size);
    buffers[0].len = 0;

    buffers[1].pBuffer.resize(size);
    buffers[1].len = 0;
}

void Buffer::swap_buffer()
{
    lock_guard<mutex> lock(write_lock_);
    swap(read_idx_, write_idx_);
    // 重置写缓冲区已使用大小
    buffers[write_idx_].len = 0;
}

int Buffer::write(const char *data, size_t data_len)
{
    /**
     *写入的时候先存长度，再存数据
     */
    // 检查data是否为空
    if (data == nullptr || data_len == 0 || data_len > capacity_ ||
        data_len > std::numeric_limits<std::uint8_t>::max())
    {
        return -1;
    }
    log_info("写入数据 %.*s", static_cast<int>(data_len), data);
    // 获取写锁
    lock_guard<mutex> lock(write_lock_);

    // 获取写缓冲区
    SubBuffer &write_buffer = buffers[write_idx_];
    // 检查写缓冲器是否还有空间
    // 长度字段也占一个字节，先检查剩余空间以避免加法溢出。
    if (write_buffer.len >= capacity_ ||
        data_len > capacity_ - write_buffer.len - 1)
    {
        log_error("写缓冲区空间不足");
        return -1;
    }
    // 将数据写入缓冲缓冲区
    // 先写入长度
    write_buffer.pBuffer[write_buffer.len] = static_cast<std::uint8_t>(data_len);
    memcpy(write_buffer.pBuffer.data() + write_buffer.len + 1, data, data_len);

    // 更新写缓冲区已使用大小
    write_buffer.len += data_len + 1;

    return 0;
}

int Buffer::read(char *data, size_t buffer_size)
{
    /**
     * @brief 从读缓冲区中读取一条完整消息
     *
     * 当读缓冲区为空时，自动交换读写缓冲区。
     * 读取成功后移动剩余数据，并更新缓冲区有效长度。
     * 使用读互斥锁保证并发读取的线程安全。
     *
     * @param data 接收消息内容的缓冲区
     * @param buffer_size 接收缓冲区的容量
     * @return 成功返回消息内容的字节数，失败返回 -1
     */


     //检测参数
     if(data == nullptr||buffer_size == 0){

        return -1;
     }
     //获取读锁
     lock_guard<mutex> lock(read_lock_);
     //获取读缓冲区
     
     //检查读缓冲区是否为空 如果为空 则交换读写缓冲区
     if(buffers[read_idx_].len == 0){
        swap_buffer();
     }
     //获取读缓冲区
     SubBuffer &read_buffer = buffers[read_idx_];

     //检查读缓冲区是否为空
     if(read_buffer.len == 0){
        log_info("读缓冲区为空");
        return -1;
     }
     //获取读缓冲区数据 : 先读取长度 再读取数据
     const size_t data_len = read_buffer.pBuffer[0];
     if (data_len == 0 || data_len > read_buffer.len - 1)
     {
        log_error("读缓冲区消息长度无效");
        return -1;
     }
     if (data_len > buffer_size)
     {
        log_error("接收缓冲区空间不足");
        return -1;
     }
     memcpy(data, read_buffer.pBuffer.data() + 1, data_len);
     // 移动剩余数据
     memmove(
        read_buffer.pBuffer.data(), 
        read_buffer.pBuffer.data() + data_len + 1, 
        read_buffer.len - data_len - 1);


     // 更新读缓冲区已使用大小
     read_buffer.len -= data_len + 1;

     // 11. 如果读缓冲区已读完，交换缓冲区
    if (read_buffer.len == 0)
    {
        swap_buffer();
    }


     return static_cast<int>(data_len);


     
}
