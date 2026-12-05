#include "app_pool.h"

#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <atomic>

using namespace std;

// 用于保护控制台输出
mutex print_mutex;

// 统计任务执行数量
atomic<int> completed{0};

// 测试任务函数
void task_func(const string& name)
{
    {
        lock_guard<mutex> lock(print_mutex);

        cout << "执行任务: " << name
             << ", tid: " << this_thread::get_id()
             << endl;
    }

    completed++;
}

int main()
{
    // 1. 创建线程池
    ThreadPool pool(6, 100);

    cout << "线程池线程数量: "
         << pool.thread_count() << endl;

    // 2. 提交5个任务
    for (int i = 0; i < 5; i++)
    {
        string name = "atguigu_" + to_string(i);

        bool result = pool.submit([name]() {
            task_func(name);
        });

        if (!result)
        {
            cerr << "任务提交失败: " << name << endl;
            return 1;
        }

        {
            lock_guard<mutex> lock(print_mutex);
            cout << "提交任务: " << name << endl;
        }
    }

    // 3. 关闭线程池，等待所有任务执行完成
    pool.shutdown();

    // 4. 检查任务执行结果
    cout << "已完成任务数量: " << completed.load() << endl;

    if (completed.load() != 5 || pool.pending_tasks() != 0)
    {
        cerr << "线程池测试失败" << endl;
        return 1;
    }

    cout << "线程池测试成功" << endl;

    return 0;
}