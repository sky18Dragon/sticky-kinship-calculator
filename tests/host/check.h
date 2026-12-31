#pragma once

#include <cstdio>
#include <cstdlib>
#include <string>

// 数据驱动测试在此记录当前用例，失败时一并输出。
inline std::string &current_case()
{
    static std::string value;
    return value;
}

// 与 assert 不同，在 Release 构建中同样生效。
#define CHECK(condition)                                                                        \
    do {                                                                                        \
        if (!(condition)) {                                                                     \
            std::fprintf(stderr, "%s:%d: CHECK(%s)\n%s\n", __FILE__, __LINE__, #condition,      \
                         current_case().c_str());                                               \
            std::exit(1);                                                                       \
        }                                                                                       \
    } while (0)
