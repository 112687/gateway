#include <functional>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#if !defined(APP_POLL_H)
#define APP_POLL_H

using namespace std;

class ThreadPool
{

public:
    // 任务类型
    using Task = function<void()>;

    /**
     * 初始化线程池
     * @param pool_size 工作线程数量
     * @param max_tasks 任务队列最大容量
     */
    explicit ThreadPool(size_t pool_size, size_t max_tasks);

    /**
     * 销毁线程池
     */

    ~ThreadPool();

    /**
     * 提交任务
     * @param task 待执行的任务
     * @return true 提交成功
     * @return false 提交失败
     */
    bool submit(Task task);

    /**
     * 停止线程池
     * 停止接收新任务，等待剩余任务执行完成
     * 由外部管理线程调用
     */
    void shutdown();

    /**
     * 获取等待执行的任务数量
     */
    size_t pending_tasks() const;

    /**
     * 获取工作线程数量
     */
    size_t thread_count() const;

    // 禁止拷贝
    ThreadPool(const ThreadPool &) = delete;

    ThreadPool &operator=(const ThreadPool &) = delete;

private:
    /**
     * 工作线程循环函数
     */
    void worker_loop();

    // 工作线程集合
    vector<thread> workers_;

    // 任务队列
    queue<Task> tasks_;

    // 互斥锁
    mutable mutex mutex_;

    // 条件变量
    condition_variable cv_;

    // 最大任务队列容量
    const size_t max_tasks_;

    // 停止标志
    bool stop_ = false;
};

#endif // APP_POLL_H
