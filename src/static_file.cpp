// static_file.cpp
#include "static_file.h"
#include <fstream>
#include <sstream>
#include <sys/stat.h> 
#include <algorithm>

std::string StaticFileHandler::root = "./www"; // 默认根目录

void StaticFileHandler::SetRoot(const std::string& root_data) 
{
    root = root_data;
}

bool StaticFileHandler::GetFileContent(const std::string& url,
                                         std::string& content,
                                         std::string& mime_type) 
{
    // 防止路径遍历攻击
    if (url.find("..") != std::string::npos) 
    {
        return false;
    }

    // 构造本地文件路径
    std::string file_path = root + url;

    // 若请求的是目录，默认返回index.html
    struct stat st;
    if (stat(file_path.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) 
    {
        file_path += "/index.html";
    }

    // 获取MIME类型
    mime_type = GetMimeType(file_path);

    // 以二进制模式读取文件
    std::ifstream ifs(file_path, std::ios::binary);
    if (!ifs) 
    {
        return false;
    }

    std::ostringstream oss;
    oss << ifs.rdbuf();  // 一次性读入内存
    content = oss.str();
    return true;
}

std::string StaticFileHandler::GetMimeType(const std::string& filename) 
{
    // 常见MIME映射
    if (filename.rfind(".html") == filename.length() - 5 ||
        filename.rfind(".htm")  == filename.length() - 4) 
        {
        return "text/html";
    }
    if (filename.rfind(".css") == filename.length() - 4) 
    {
        return "text/css";
    }
    if (filename.rfind(".js") == filename.length() - 3) 
    {
        return "application/javascript";
    }
    if (filename.rfind(".jpg") == filename.length() - 4 ||
        filename.rfind(".jpeg") == filename.length() - 5) 
        {
        return "image/jpeg";
    }
    if (filename.rfind(".png") == filename.length() - 4) 
    {
        return "image/png";
    }
    if (filename.rfind(".gif") == filename.length() - 4) 
    {
        return "image/gif";
    }
    if (filename.rfind(".txt") == filename.length() - 4) 
    {
        return "text/plain";
    }
    return "application/octet-stream";
}