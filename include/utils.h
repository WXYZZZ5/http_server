#ifndef UTILS_H
#define UTILS_H

#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <iostream>

// 设置文件描述符为非阻塞模式
inline int set_noblocking(int fd)
{
    int old_flag = fcntl(fd,F_GETFL);
    if(old_flag == -1)
    {
        perror("fcntl FGETFL");
        return -1;
    }

    int new_flag = old_flag | O_NONBLOCK;
    if(fcntl(fd,F_SETFL,new_flag) == -1)
    {
        perror("fcntl F_SETFL");
        return -1;
    }

    return 0;
}

inline void error_exit(const char* msg)
{
    perror(msg);
    exit(1);
}

#endif