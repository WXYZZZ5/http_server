#include "threadpool.h"

ThreadPool::ThreadPool(size_t thread_count)
{
    for(size_t i = 0;i < thread_count;i++)
    {
        thread_vec.emplace_back([this]{
            while(true)
            {
                std::function<void()> task;
                {
                    std::unique_lock<std::mutex> lock(mtx);
                    // 等待任务到来
                    cv.wait(lock,[this]{
                        return stop || !tasks_que.empty();
                    });

                    // 线程池结束且没有任务
                    if(stop && tasks_que.empty()) return;

                    task = std::move(tasks_que.front());
                    tasks_que.pop();
                }

                // 执行回调函数
                task();
            }
        });
    }
}

ThreadPool::~ThreadPool()
{
    {
        std::unique_lock<std::mutex> lock(mtx);
        stop = true;
    }
    cv.notify_all();

    for (std::thread &worker : thread_vec) 
    {
        // 等待所有线程结束
        worker.join();        
    }
}

void ThreadPool::enqueue(std::function<void()> task)
{
    {
        std::unique_lock<std::mutex> lock(mtx);
        if (stop)
        {
            throw std::runtime_error("enqueue on stopped ThreadPool");
        }
        tasks_que.emplace(task);
    }

    cv.notify_one();
}

/*1.在构造中根据线程个数循环创建线程，线程中具体内容用lambda表达式直接实现：
加锁，等待任务队列非空或者线程池停止，再判断如果是无任务且线程池停止状态直接返回，
否则有任务来了则消费此任务（取出任务并回调执行）。
2.enque函数，先加锁，判断线程池是否停止，停止则抛出运行时错误，否则将任务加入队列并唤醒线程
测试任务提交。*/