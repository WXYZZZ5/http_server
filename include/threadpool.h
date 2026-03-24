#ifndef THREADPOOL_H
#define THREADPOOL_H

#include <iostream>
#include <vector>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>

class ThreadPool
{
public:
    ThreadPool(size_t thread_count);
    ~ThreadPool();

    // 添加任务，任务类型为任意可调用对象（函数、lambda等）
    // function中只能接受无参返回 void 的可调用对象
    void enqueue(std::function<void()> task);

private:
    std::vector<std::thread>          thread_vec;  // 存储所有工作线程
    std::queue<std::function<void()>> tasks_que;   //任务队列
    std::mutex                        mtx;
    std::condition_variable           cv;
    bool                              stop;        // 线程池是否停止
};

#endif