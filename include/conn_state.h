#ifndef CONN_STATE_H
#define CONN_STATE_H

#include <string>

struct ConnState {
    std::string response_str;  // 完整的 HTTP 响应
    size_t sent_pos;           // 已发送的字节数
    std::string doc_root;      // 静态文件根目录（用于可能的后续请求）

    ConnState(const std::string& resp, const std::string& root)
        : response_str(resp), sent_pos(0), doc_root(root) {}
};

#endif