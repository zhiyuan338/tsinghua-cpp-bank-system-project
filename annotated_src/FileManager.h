/*
 * 文件：FileManager.h
 * 功能：声明文件管理工具类 FileManager，用于保存和读取日志文件。
 * 系统位置：main.cpp 的 SAVE 和 RESUME 命令调用它，实现文件持久化。
 * 依赖模块：依赖 string 保存文件名，依赖 vector 保存命令序列。
 * C++知识点：工具类、static 静态成员函数、文件 I/O、vector 引用参数。
 */
#pragma once
#pragma once
#include <string>
#include <vector>

/*
 * 类 FileManager：
 * 现实对象：文件读写工具，不代表银行业务对象。
 * 为什么需要：把文件操作从 main.cpp 中拆出来，让 SAVE/RESUME 更清晰。
 * 关系：main.cpp 调用 FileManager；CommandLog 提供需要保存的日志。
 * 知识点：static 函数不依赖对象，可直接写 FileManager::saveToFile。
 */
class FileManager {
public:
    // 将日志序列保存到指定文件中。
    // 参数 logs 里面存放的是纯命令字符串，函数写文件时会补上日志编号。
    static bool saveToFile(const std::string& filename, const std::vector<std::string>& logs);

    // 从指定文件中读取操作序列。
    // outCommands 是引用参数，函数会把读取到的纯命令写入这个 vector。
    static bool loadFromFile(const std::string& filename, std::vector<std::string>& outCommands);
};
