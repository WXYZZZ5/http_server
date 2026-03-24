#include "server.h"
#include "utils.h"
#include "http_parse.h"
#include "http_response.h"
#include "static_file.h"

#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <iostream>

#define MAX_EVENTS 1024

EpollServer::EpollServer(int port, int thread_count, std::string &doc_root) : 
            port(port),pool(thread_count),doc_root(doc_root)
{
    init_server();
    init_epoll();

    std::cout << "Server initialized on port " << port
              << ", doc root: " << doc_root << std::endl;
}

EpollServer::~EpollServer()
{
    close(server_fd);
    close(epoll_fd);
}

void EpollServer::Run()
{
    std::cout << "\n====== 服务器开始运行 ======" << std::endl;
    struct epoll_event events[MAX_HANDLE_SZ];
    while(true)
    {
        int nfds = epoll_wait(epoll_fd,events,MAX_HANDLE_SZ,-1);
        if(nfds == -1)
        {
            // 被信号中断，重新调用
            if (errno == EINTR) 
            {
                continue;   
            }
            error_exit("epoll_wait");
        }

        for(int i = 0;i < nfds; i++)
        {
            int fd = events[i].data.fd;
            if(fd == server_fd)
            {
                handle_accept();
            }
            else
            {
                uint32_t ev = events[i].events;
                if (ev & (EPOLLIN | EPOLLOUT))
                {
                    handle_client(fd, ev);
                }
            }
        }

    }
}

void EpollServer::init_server()
{
    server_fd = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if(server_fd == -1)
    {
        perror("socket");
    }

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) 
    {
        error_exit("setsockopt");
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY; 

    if(bind(server_fd,(struct sockaddr*)&addr,sizeof(addr)) == -1)
    {
        error_exit("bind");
    }

    if (listen(server_fd, SOMAXCONN) == -1) 
    {
        error_exit("listen");
    }

    std::cout << "服务器启动，监听端口: " << port << std::endl;
}

void EpollServer::init_epoll()
{
    epoll_fd = epoll_create1(0);
    if(epoll_fd == -1)
    {
        perror("epoll_create1");
    }

    struct epoll_event ev;
    ev.events = EPOLLIN; //可读
    ev.data.fd = server_fd;

    if(epoll_ctl(epoll_fd,EPOLL_CTL_ADD,server_fd,&ev) == -1 )
    {
        perror("epoll_ctl");
    }

    std::cout << "创建epoll实例成功，epoll_fd: " << epoll_fd << std::endl;
}

void EpollServer::handle_accept()
{
    while(true)
    {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        // accept4可一步设置非阻塞
        int client_fd = accept4(server_fd, (struct sockaddr*)&client_addr,
                                &client_len, SOCK_NONBLOCK);
        if(client_fd == -1)
        {
            // 处理完所有连接
            if(errno == EAGAIN || errno == EWOULDBLOCK)
            {
                break;
            }
            else
            {
                perror("accept4");
                break;
            }
        }

        // 打印客户端信息
        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, ip, sizeof(ip));
        std::cout << "New connection from " << ip << ":"
                  << ntohs(client_addr.sin_port) << std::endl;

        // 将客户端fd加入epoll
        struct epoll_event ev;
        ev.data.fd = client_fd;
        ev.events = EPOLLIN | EPOLLET | EPOLLONESHOT;

        if(epoll_ctl(epoll_fd,EPOLL_CTL_ADD,client_fd,&ev) == -1)
        {
            perror("epoll_ctl: add client_fd");
            close(client_fd);
            continue;
        }
    }
}

void EpollServer::handle_client(int fd, uint32_t events)
{
    if (events & EPOLLIN) 
    {
        // 读事件：投递读任务
        pool.enqueue([fd, this]() {
            handle_read(fd, doc_root, this);
        });
    } else if (events & EPOLLOUT) 
    {
        // 写事件：投递写任务
        pool.enqueue([fd, this]() {
            handle_write(fd, this);
        });
    }
}

void EpollServer::handle_write(int fd, EpollServer *server)
{
    std::shared_ptr<ConnState> state;
    {
        std::lock_guard<std::mutex> lock(server->conn_mtx);
        auto it = server->conn_states_map.find(fd);
        if (it == server->conn_states_map.end()) {
            // 状态不存在，可能已被清理，直接关闭连接
            close(fd);
            return;
        }
        state = it->second;
    }

    const std::string& resp = state->response_str;
    size_t& sent = state->sent_pos;
    size_t remaining = resp.size() - sent;

    ssize_t n = send(fd, resp.data() + sent, remaining, 0);
    if (n < 0) 
    {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            // 缓冲区再次写满，无法继续，保留状态，等待下次写事件
            return;
        } 
        else 
        {
            perror("send");
            close(fd);
            // 清理状态
            std::lock_guard<std::mutex> lock(server->conn_mtx);
            server->conn_states_map.erase(fd);
            return;
        }
    } 
    else if (n == 0) 
    {
        close(fd);
        // 清理状态
        std::lock_guard<std::mutex> lock(server->conn_mtx);
            server->conn_states_map.erase(fd);
        return;
    }

    sent += n;
    if (sent == resp.size()) 
    {
        // 发送完毕
        close(fd);
        // 清理状态
        std::lock_guard<std::mutex> lock(server->conn_mtx);
            server->conn_states_map.erase(fd);
    } 
    else 
    {
        // 未发完，保留状态，等待下次写事件
    }
}

void EpollServer::handle_read(int fd, const std::string& doc_root, 
                            EpollServer* server)
{
    // 读取请求数据
    std::string in_buffer;
    char buf[4096];

    //一次性读完数据
    while (true) 
    {
        ssize_t n = read(fd, buf, sizeof(buf));
        if (n > 0) 
        {
            in_buffer.append(buf, n);
        } 
        else if (n == 0) 
        {
            // 客户端主动关闭连接
            close(fd);
            return;
        } 
        else 
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // 数据已全部读完
                break;
            } 
            else 
            {
                perror("read");
                close(fd);
                return;
            }
        }
    }

    // 解析HTTP请求
    HttpParse req;
    ParseState state = req.Parse(in_buffer);
    std::string response_str;

    if (state == PARSE_ERROR || state == PARSE_REQUEST_LINE) 
    {
        // 解析失败或请求行不完整
        response_str = HttpResponse::BuildTo400();
    } 
    else if (state == PARSE_DONE) 
    {
        // 请求解析成功
        if (req.Method() != "GET") 
        {
            response_str = HttpResponse::BuildTo400();
        } 
        else 
        {
            std::string content, mime_type;
            bool found = StaticFileHandler::GetFileContent(req.Url(), content, mime_type);
            if (found) 
            {
                response_str = HttpResponse::BuildTo200(content, mime_type);
            } 
            else 
            {
                response_str = HttpResponse::BuildTo404();
            }
        }
    } 
    else 
    {
        response_str = HttpResponse::BuildTo500();
    }

    // 发送数据
    size_t total_sent = 0;
    ssize_t n = send(fd, response_str.data() + total_sent, 
                     response_str.size() - total_sent, 0);
    if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            // 写缓冲区已满无法继续写入，保存状态并注册 EPOLLOUT
            auto state = std::make_shared<ConnState>(response_str, doc_root);
            state->sent_pos = 0;   // 还未发送任何数据
            {
                std::lock_guard<std::mutex> lock(server->conn_mtx);
                server->conn_states_map[fd] = state;
            }
            // 修改 epoll 事件：只监听写事件
            struct epoll_event ev;
            ev.events = EPOLLOUT | EPOLLET | EPOLLONESHOT;
            ev.data.fd = fd;
            epoll_ctl(server->epoll_fd, EPOLL_CTL_MOD, fd, &ev);
            return;  // 工作线程返回，等待下次写事件
        } 
        else 
        {
            perror("send");
            close(fd);
            return;
        }
    } 
    else if (n == 0) 
    {
        // 对端关闭
        close(fd);
        return;
    } 
    else 
    {
        total_sent = n;
        if (total_sent == response_str.size()) {
            // 一次性发送完毕，直接关闭
            close(fd);
            return;
        } else {
            // 部分发送成功，保存状态继续发送
            auto state = std::make_shared<ConnState>(response_str, doc_root);
            state->sent_pos = total_sent;
            {
                std::lock_guard<std::mutex> lock(server->conn_mtx);
                server->conn_states_map[fd] = state;
            }
            struct epoll_event ev;
            ev.events = EPOLLOUT | EPOLLET | EPOLLONESHOT;
            ev.data.fd = fd;
            epoll_ctl(server->epoll_fd, EPOLL_CTL_MOD, fd, &ev);
        }
    }

    // 关闭连接
    close(fd);
}
