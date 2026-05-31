#include "FileManager.h"
#include <fstream>
#include <sstream>

/**
 * 将当前系统状态（所有操作记录）保存到指定文本文件中 [cite: 109]
 * 文件内容与 LOG 命令输出格式要求一致：[日志ID] [原始命令] [cite: 113]
 */
bool FileManager::saveToFile(const std::string& filename, const std::vector<std::string>& logs) {
    std::ofstream outFile(filename); // [cite: 109]

    // 若文件无法打开等异常情况导致保存失败，则返回 false [cite: 114]
    if (!outFile.is_open()) {
        return false;
    }

    // 逐行写入日志，格式要求见文档 2.5 节 [cite: 99, 113]
    for (size_t i = 0; i < logs.size(); ++i) {
        // logs[i] 中只存了原始命令，输出时需补齐递增的日志ID [cite: 99]
        outFile << (i + 1) << " " << logs[i] << "\n";
    }

    outFile.close();
    return true;
}

/**
 * 从指定文件中读取操作序列，用于重放以恢复系统状态 [cite: 115, 116]
 */
bool FileManager::loadFromFile(const std::string& filename, std::vector<std::string>& outCommands) {
    std::ifstream inFile(filename);
    if (!inFile.is_open()) return false;

    outCommands.clear();
    std::string line;
    int expectedId = 1;

    while (std::getline(inFile, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty()) {
            continue;
        }

        std::stringstream ss(line);
        int id;
        if (!(ss >> id)) {
            return false;
        }

        if (id != expectedId) {
            return false;
        }

        if (ss.peek() != ' ') {
            return false;
        }
        
        ss.get(); // 吃掉日志ID后面的那个分隔空格

        std::string command;
        std::getline(ss, command);

        if (command.empty()) {
            return false;
        }

        outCommands.push_back(command);
        expectedId++;
    }

    return true;
}