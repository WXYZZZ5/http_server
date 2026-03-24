#include <iostream>
#include <unistd.h>
#include <string>
#include <unordered_map>
#include <fstream>
#include <sstream>

#include "server.h"

class Config {
public:
    Config(const std::string &filename)
    {
        std::ifstream file(filename);
        if (!file)
        {
            std::cerr << "Warning: config file " << filename << " not found\n";
            return;
        }
        std::string line;
        while (std::getline(file, line))
        {
            if (line.empty() || line[0] == '#')
                continue;
            size_t eq = line.find('=');
            if (eq != std::string::npos)
            {
                std::string key = line.substr(0, eq);
                std::string value = line.substr(eq + 1);
                // 去除空格
                key.erase(0, key.find_first_not_of(" \t"));
                key.erase(key.find_last_not_of(" \t") + 1);
                value.erase(0, value.find_first_not_of(" \t"));
                value.erase(value.find_last_not_of(" \t") + 1);
                data[key] = value;
            }
        }
    }

    std::string get(const std::string &key, const std::string &default_val = "") const
    {
        auto it = data.find(key);
        if (it != data.end())
        {
            return it->second;
        }
            
        return default_val;
    }

    int get_int(const std::string &key, int default_val) const
    {
        std::string val = get(key);
        if (!val.empty())
        {
            return std::stoi(val);
        }
            
        return default_val;
    }

private:
    std::unordered_map<std::string, std::string> data;
};

int main(int argc, char* argv[])
{
    /*char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)))
    {
        std::cout << "Current working directory: " << cwd << std::endl;
    }*/

    int port = 8080;
    int thread_num = 4;
    std::string doc_root = "./www";

    Config config("server.conf");
    port = config.get_int("port", port);
    thread_num = config.get_int("thread_num", thread_num);
    doc_root = config.get("doc_root", doc_root);

    // 若有命令行则覆盖配置文件
    if (argc > 1) port = atoi(argv[1]);
    if (argc > 2) thread_num = atoi(argv[2]);
    if (argc > 3) doc_root = argv[3];

    try {
        EpollServer server(port, thread_num, doc_root);
        server.Run();
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
