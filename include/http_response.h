#ifndef HTTP_RESPONSE_H
#define HTTP_RESPONSE_H

#include <string>
#include <unordered_map>

class HttpResponse {
public:
    // 设置状态码和状态消息
    void SetStateCode(int code);
    void SetStateMessage(const std::string& message);

    // 设置响应头部字段
    void SetHeader(const std::string& key, const std::string& value);

    // 设置响应正文
    void SetBody(const std::string& body_);

    // 将当前配置生成完整的HTTP响应字符串（包括状态行、头部、空行、正文）
    std::string ToString() const;

    // 构建200 OK响应
    // 参数: body - 响应正文, mime_type - Content-Type的值
    static std::string BuildTo200(const std::string& body, const std::string& mime_type);

    // 构建404 Not Found响应
    static std::string BuildTo404();

    // 构建400 Bad Request响应
    static std::string BuildTo400();

    // 构建500 Internal Server Error响应
    static std::string BuildTo500();

private:
    int                                          state_code;      // 状态码，如200
    std::string                                  state_message;   // 状态消息，如"OK"
    std::unordered_map<std::string, std::string> headers_unmap;   // 存储头部的哈希表
    std::string                                  body;            // 响应正文
};

#endif