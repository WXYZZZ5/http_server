# 指定CMake最低版本
cmake_minimum_required(VERSION 3.10)

# 项目名称
project(HttpServer)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)   # 关闭编译器扩展，使用标准C++

# 添加编译选项（开启GNU扩展，以便使用accept4）
add_definitions(-D_GNU_SOURCE)

# 如果使用调试模式，可添加-g选项
#-g表示生成调试信息（用于调试器），-O0表示禁用优化（便于调试）
#-O2表示启用二级优化（性能优化），-DNDEBUG定义NDEBUG宏，通常用于禁用断言（assert）
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG")

# 指定头文件目录
include_directories(${PROJECT_SOURCE_DIR}/include)

# 收集所有源文件（假设头文件在include，源文件在src）
file(GLOB_RECURSE SRC_FILES "src/*.cpp")

# 生成可执行文件
add_executable(http_server ${SRC_FILES})

# 查找线程库
find_package(Threads REQUIRED)

# 链接线程库
target_link_libraries(http_server Threads::Threads)

# 安装目标
install(TARGETS http_server DESTINATION bin)