#include "http_response.h"
#include <sstream>

void HttpResponse::SetStateCode(int code)
{
    state_code = code;
}

void HttpResponse::SetStateMessage(const std::string &message)
{
    state_message = message;
}

void HttpResponse::SetHeader(const std::string &key, const std::string &value)
{
    headers_unmap[key] = value;
}

void HttpResponse::SetBody(const std::string &body_)
{
    body = body_;

    // 如果用户没有手动设置Content-Length，则计算并添加
    if (headers_unmap.find("Content-Length") == headers_unmap.end()) 
    {
        SetHeader("Content-Length", std::to_string(body.size()));
    }
}

std::string HttpResponse::ToString() const
{
    std::ostringstream oss;
    // 状态行: "HTTP/1.1 200 OK\r\n"
    oss << "HTTP/1.1 " << state_code << " " << state_message << "\r\n";
    // 所有头部字段: "Key: Value\r\n"
    for (const auto& [key, value] : headers_unmap) {
        oss << key << ": " << value << "\r\n";
    }
    // 空行，分隔头部和正文
    oss << "\r\n";
    // 正文
    oss << body;

    return oss.str();
}

std::string HttpResponse::BuildTo200(const std::string &body, const std::string &mime_type)
{
    HttpResponse resp;
    resp.SetStateCode(200);
    resp.SetStateMessage("OK");
    resp.SetHeader("Content-Type", mime_type);
    resp.SetHeader("Connection", "close");   // 短连接，响应后关闭连接
    resp.SetBody(body);
    return resp.ToString();
}

std::string HttpResponse::BuildTo404()
{
    std::string body = "<html><body><h1>404 Not Found</h1></body></html>";
    HttpResponse resp;
    resp.SetStateCode(404);
    resp.SetStateMessage("Not Found");
    resp.SetHeader("Content-Type", "text/html");
    resp.SetHeader("Connection", "close");
    resp.SetBody(body);
    return resp.ToString();
}

std::string HttpResponse::BuildTo400()
{
    std::string body = "<html><body><h1>400 Bad Request</h1></body></html>";
    HttpResponse resp;
    resp.SetStateCode(400);
    resp.SetStateMessage("Bad Request");
    resp.SetHeader("Content-Type", "text/html");
    resp.SetHeader("Connection", "close");
    resp.SetBody(body);
    return resp.ToString();
}

std::string HttpResponse::BuildTo500()
{
    std::string body = "<html><body><h1>500 Internal Server Error</h1></body></html>";
    HttpResponse resp;
    resp.SetStateCode(500);
    resp.SetStateMessage("Internal Server Error");
    resp.SetHeader("Content-Type", "text/html");
    resp.SetHeader("Connection", "close");
    resp.SetBody(body);
    return resp.ToString();
}