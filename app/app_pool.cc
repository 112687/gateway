#include "app_pool.h"
#include <utility>
#include <exception>
#include "log.h"
#include <stdexcept>

/**
 * 初始化线程池
 * @param pool_size 工作线程数量
 * @param max_tasks 任务队列最大容量
 */

ThreadPool::ThreadPool(size_t pool_size, size_t max_tasks) : max_tasks_(max_tasks)
{
    /**
     * 通过初始化列表初始化 max_tasks_。
        检查线程数量和队列容量是否合法。
    为工作线程容器预留空间。
    循环创建工作线程。
    如果线程创建失败，关闭并回收已经创建的线程。
     */

    // 检查参数
    if (pool_size == 0 || max_tasks == 0)
    {
        throw invalid_argument("线程池为空");
    }
    // 预留工作线程容量空间
    workers_.reserve(pool_size);

    // 创建工作线程

    for (size_t i = 0; i < pool_size; i++)
    {
        workers_.emplace_back(
            &ThreadPool::worker_loop, this);
    }

    log_info("线程池初始化成功,线程数量:%zu", pool_size);
}

void ThreadPool::worker_loop()
{
    /**
     * 使用 while 循环持续获取任务。

创建一个局部任务对象 Task task。
获取互斥锁，保护任务队列。

使用条件变量等待任务。

判断是否满足线程退出条件。

从任务队列中取出任务。

释放互斥锁。

执行任务并捕获异常。
     */
    while (true){
        //创建任务
        Task task;
        {
            //获取互斥锁
            unique_lock<mutex> lock(mutex_);
            //等待任务或者停止信号
            cv_.wait(lock,[this](){
                return stop_ || !tasks_.empty();

            });
            //判断线程是否要退出
            if (stop_ && tasks_.empty()){
                return;
            }
            //从任务队列中取出任务
            task = move(tasks_.front());

            //删除对头任务
            tasks_.pop();

        }

        //执行任务
        try{
            task();
        }catch(const exception& e){
            log_error("线程 %d 执行任务 %s 失败", pthread_self(), e.what());
        }
        catch(...){
            log_error("线程 %d 执行任务发生未知异常", pthread_self());
        }



    }

}



bool ThreadPool::submit(Task task)
{
    /**
     * 提交任务到线程池。
     * @param task 待执行的任务
     * @return true 提交成功
     * @return false 提交失败
     */

    //检查任务是否有效
    if (!task){
        return false;
    }
    {

        //获取互斥锁
        unique_lock<mutex> lock(mutex_);
        //检查线程池是否已停止
        if (stop_){
            return false;
        }
        //检查任务队列是否已满
        if (tasks_.size() >= max_tasks_){
            return false;
        }
        //将任务添加到任务队列中
        tasks_.push(move(task));
        
    }
    //通知一个线程执行任务
        cv_.notify_one();
        return true;
}

//停止线程池
void ThreadPool::shutdown()
{
    /**
     * 停止线程池。
     * 停止接收新任务，等待剩余任务执行完成。
     * 由外部管理线程调用。
     */
    {
        // 1. 获取互斥锁
        lock_guard<mutex> lock(mutex_);

        // 2. 防止重复关闭
        if (stop_)
        {
            return;
        }

        // 3. 设置停止标志
        stop_ = true;

    } 
    // 4. 自动释放互斥锁

    // 5. 唤醒所有工作线程
    cv_.notify_all();

    // 6. 遍历工作线程
    for (auto& worker : workers_)
    {
        // 7. 判断线程是否可以 join
        if (worker.joinable())
        {
            // 8. 等待线程执行结束
            worker.join();
        }
    }

    log_info("线程池关闭成功");
}

//析构函数
ThreadPool::~ThreadPool()
{
    /**
     * 销毁线程池。
     * 确保所有线程执行完成。
     */
    shutdown();
}
//获取等待执行的任务数量
size_t ThreadPool::pending_tasks() const
{
    // 获取互斥锁
    lock_guard<mutex> lock(mutex_);

    // 返回等待执行的任务数量
    return tasks_.size();
}
//获取工作线程数量
size_t ThreadPool::thread_count() const
{
    /**
     * 获取当前工作线程数量。
     * @return 工作线程数量
     */
    return workers_.size();
}
