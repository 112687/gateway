#include <csignal>
#include <atomic>
#if !defined(APP_RUNNER_H)
#define APP_RUNNER_H

using namespace std;

class AppRunner{

    public:
        //运行网关
        int run();
    private:
    //信号处理函数
    static void signal_handler(int signum);

    //网关状态
    static atomic<bool> running_;
    


};

#endif // APP_RUNNER_H