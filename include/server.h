#ifndef SERVER_H
#define SERVER_H

#include "threadpool.h"
#include "conn_state.h"

#include <string>
#include <unordered_map>
#include <mutex>
#include <memory>

class EpollServer 
{
public:
    EpollServer (int port, int thread_count, std::string& doc_root);
    ~EpollServer ();

    // 启动服务器，进入事件循环
    void Run();

private:
    int port;
    int server_fd;
    int epoll_fd;
    ThreadPool pool;
    std::string doc_root;
    std::unordered_map<int, std::shared_ptr<ConnState>> conn_states_map; // 连接状态映射（fd -> ConnState）
    std::mutex conn_mtx;

private:
    void init_server();         // 初始化socket
    void init_epoll();          // 初始化epoll实例
    void handle_accept();       // 处理服务端就绪事件
    void handle_client(int fd, uint32_t events); // 处理客户端就绪事件
    
    // 处理读事件
    static void handle_read(int fd, const std::string& doc_root, 
                            EpollServer* server);
    // 处理写事件
    static void handle_write(int fd, EpollServer* server);
};

#endif
