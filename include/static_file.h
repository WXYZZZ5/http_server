// static_file.h
#ifndef STATIC_FILE_H
#define STATIC_FILE_H

#include <string>

class StaticFileHandler {
public:
    // 设置Web根目录
    static void SetRoot(const std::string& root);

    // 根据URL获取文件内容及MIME类型
    // 成功返回true，content和mime_type被填充
    static bool GetFileContent(const std::string& url,
                                 std::string& content,
                                 std::string& mime_type);

    // 根据文件扩展名获取MIME类型
    static std::string GetMimeType(const std::string& filename);

private:
    static std::string root;   // 静态成员，所有实例共享
};

#endif