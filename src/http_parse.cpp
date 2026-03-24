#include "http_parse.h"
#include <sstream>
#include <algorithm>

HttpParse::HttpParse() : state(PARSE_REQUEST_LINE)
{
}

HttpParse::~HttpParse()
{
}

ParseState HttpParse::Parse(const std::string &raw_data)
{
    std::istringstream ss(raw_data);
    std::string line;
    while(std::getline(ss,line))
    {
        // HTTP协议规定行尾为"\r\n"，std::getline会丢弃'\n'，保留'\r'，需要手动去除
        if(!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        // 根据当前状态选择解析分支
        if(state == PARSE_REQUEST_LINE)
        {
            if(ParseRequestLine(line))
            {
                state = PARSE_HEADERS;
            }
            else
            {
                state = PARSE_ERROR;
                break;
            }
        }
        else if(state == PARSE_HEADERS)
        {
            // 空行表示头部结束，进入完成状态
            if (line.empty()) 
            {
                state= PARSE_DONE;
                break; //由于没有对包体的解析，所以此时算解析完成，可以跳出循环
            } else 
            {
                // 解析头部行，失败则标记错误
                if (!ParseHeaderLine(line)) {
                    state = PARSE_ERROR;
                    break;
                }
            }
        }
    }
    return state;
}

std::string HttpParse::Header(const std::string &key) const
{
    auto it = headers_unmap.find(key);
    if(it != headers_unmap.end())
    {
        return it->second;
    }
    return "";
}

bool HttpParse::ParseRequestLine(const std::string &line)
{
    std::istringstream ss(line);
    // 提取方法，路径和版本
    if((ss >> method >> url >> version))
    {
        // 统一大小写，便于后续比较（例如将"get"转为"GET"）
        std::transform(method.begin(), method.end(), method.begin(), ::toupper);
        return true;
    }
    return false;
}

bool HttpParse::ParseHeaderLine(const std::string &line)
{
    // 查找第一个冒号的位置
    size_t colon_pos = line.find(':');
    if (colon_pos == std::string::npos) 
    {
        return false;
    }

    // 分割键和值
    std::string key = line.substr(0, colon_pos);
    std::string value = line.substr(colon_pos + 1);

    // HTTP 协议规范允许存在冗余空白
    // 去除键前后的空白字符（空格和制表符）
    key.erase(0, key.find_first_not_of(" \t"));
    key.erase(key.find_last_not_of(" \t") + 1);

    // 去除值前后的空白字符
    value.erase(0, value.find_first_not_of(" \t"));
    value.erase(value.find_last_not_of(" \t") + 1);

    // 存储到哈希表中
    headers_unmap[key] = value;

    return true;
}
