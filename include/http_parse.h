#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H

#include <string>
#include <unordered_map>

// 解析状态
enum ParseState {
    PARSE_REQUEST_LINE,  // 解析请求行
    PARSE_HEADERS,       // 解析头部
    PARSE_BODY,          // 解析正文
    PARSE_DONE,          // 解析完成
    PARSE_ERROR          // 解析错误
};

class HttpParse
{
public:
    HttpParse();
    ~HttpParse();

    // 解析原始数据，返回当前解析状态
    ParseState Parse(const std::string& raw_data);

    //获取解析后的信息
    std::string Method() { return method; }
    std::string Url() { return url; }
    std::string Version() { return version; }
    std::string Header(const std::string& key) const;

private:
    ParseState  state;
    std::string method;
    std::string url;
    std::string version;

    std::unordered_map<std::string, std::string> headers_unmap; // 存储头部数据

    // 解析请求行
    bool ParseRequestLine(const std::string& line);
    // 解析头部
    bool ParseHeaderLine(const std::string& line);

};

#endif