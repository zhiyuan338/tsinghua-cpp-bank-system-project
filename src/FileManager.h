#pragma once
#pragma once
#include <string>
#include <vector>

class FileManager {
public:
    // 将日志序列保存到指定文件中
    // 传入的 logs 里面存放的是纯命令字符串
    static bool saveToFile(const std::string& filename, const std::vector<std::string>& logs);

    // 从指定文件中读取操作序列
    // outCommands 会将读取到的文件行进行解析，剔除行首的日志ID，把纯命令塞进这个数组里
    static bool loadFromFile(const std::string& filename, std::vector<std::string>& outCommands);
};