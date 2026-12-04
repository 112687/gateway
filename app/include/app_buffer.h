#if !defined(APP_BUFFER_H)
#define APP_BUFFER_H

#include <vector>
#include <array>
#include <mutex>
#include <cstddef>
#include <cstdint>

using namespace std;

class Buffer
{
private:
    // 子缓冲区
    struct SubBuffer
    {
        vector<std::uint8_t> pBuffer;
        size_t len = 0; // 已使用大小
    };

    // 双缓冲区
    array<SubBuffer, 2> buffers;

    // 单个缓冲区容量
    size_t capacity_;

    // 缓冲区读写索引
    size_t read_idx_ = 0;
    size_t write_idx_ = 1;

    // 读写互斥锁
    mutex read_lock_;
    mutex write_lock_;

    // 交换读写缓冲区
    void swap_buffer();

public:
    explicit Buffer(size_t size);
    // 析构函数
    ~Buffer() = default;
    // 禁止拷贝
    Buffer(const Buffer &) = delete;
    Buffer &operator=(const Buffer &) = delete;

    // 写入数据，单条消息长度为 1～255 字节，另占一个长度字节。
    int write(const char *data, size_t data_len);

    // 读取数据
    int read(char *data, size_t buffer_size);
};
  


#endif // APP_BUFFER_H
