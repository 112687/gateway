#define _GNU_SOURCE
#include "daemon_runner.h"
#include "daemon_sub_process.h"
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>

static SubProcess *subProcess[SUB_PROCESS_COUNT];
static char *cmd_params[2]={"app","ota"};

static int is_running=1;
void exit_handler(int signo){
    is_running=0;
    
}

/**
 * 守护进程的主程序 
 * //1  程序后台化 daemon()
 * //2  重定向日志 把控制台的日志 重定向到日志文件
 * //3  注册终止信号的处理函数
 * //4 初始化 子进程
 * //5 不断检查启动子进程 
 * //6 退出所有子进程
 */
int daemon_runner_start(){
    // 参数1:  0表示/根目录,1:表示当前执行目录
    // 参数2:  0表示关闭控制台的输入输出,1表是不自动关闭输入输出

    daemon(0,1);

    close(STDOUT_FILENO);
    
    close(STDERR_FILENO);
    close(STDIN_FILENO);

    open("/dev/null",O_RDWR);
    open(LOG_FILE,O_CREAT|O_RDWR|O_APPEND,0664);
    open(LOG_FILE,O_CREAT|O_RDWR|O_APPEND,0664);

    // 注册结束的信号处理函数
    signal(SIGTERM,exit_handler);

    for (int i = 0; i < SUB_PROCESS_COUNT; i++)
    {
        subProcess[i]=daemon_sub_process_init(cmd_params[i]);

    }
    // 每隔3s对所有守护进程
    while (1)
    {
        for (int i = 0; i < SUB_PROCESS_COUNT; i++)
        {
            daemon_sub_process_checkStart(subProcess[i]);
        }
        sleep(3);
    }
    //在守护进程(父进程)结束前停止所有子进程

}
