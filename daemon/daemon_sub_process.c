#define _GNU_SOURCE
#include "daemon_sub_process.h"
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <sys/reboot.h>
#include <signal.h>
#include "log/log.h"

/**
 * 初始化子进程
 */
SubProcess *daemon_sub_process_init(char *cmd_param){


}

/**
 * 查检并启动子进程
 */
int daemon_sub_process_checkStart(SubProcess *sub_process){
    //WHOHANG 如果子进程没有结,否则返回0,如果子进程已经结束,返回-1
    int status;
    if(sub_process->pid > 0 && waitpid(sub_process->pid, &status, WNOHANG) == 0){

        log_info("子进程已经启动,pid=%d", sub_process->pid);
        return 0;
    }
    // 当前进程没有运行,但如果异常退出,记录失败次数
    if (status!=0){
        sub_process->fail_count++;
        if (sub_process->fail_count > MAX_FAIL_COUNT)
        {
            reboot(RB_AUTOBOOT);

        }
    }

    // 启动(未启动过)
    sub_process->pid = fork();
    if (sub_process->pid == 0)
{ 
    char *argv[] = {EXE_NAME, sub_process->cmd_param, NULL}; 
        execve(EXE_NAME, argv, NULL);
        log_error("执行 %s 失败", sub_process->cmd_param);
        _exit(EXIT_FAILURE);
    }
    
    return 0;





}

/**
 * 结束子进程
 */
void daemon_sub_process_exit(SubProcess *sub_process){
    // 根据pid杀死子进程
    kill(sub_process->pid, SIGTERM);
    waitpid(sub_process->pid, NULL, 0);
    free(sub_process);
    

}