/*
 * 文件：FileManager.cpp
 * 功能：实现日志文件保存和读取，为 SAVE/RESUME 提供文件持久化能力。
 * 系统位置：由 main.cpp 调用，位于命令日志和外部文件之间。
 * 依赖模块：依赖 FileManager.h；使用 fstream 读写文件，sstream 解析每行内容。
 * C++知识点：ofstream、ifstream、getline、stringstream、引用参数、文件格式校验。
 */
#include "FileManager.h"
#include <fstream>
#include <sstream>

/**
 * 函数：FileManager::saveToFile
 * 作用：将当前系统日志保存到指定文本文件中。
 * 参数：filename 文件名；logs 成功状态命令列表。
 * 返回值：保存成功 true，文件无法打开 false。
 * 状态修改：不修改内存中的系统状态，但会写外部文件。
 * 调用关系：main.cpp 处理 SAVE 命令时调用。
 * 答辩解释：系统保存的是“操作日志”，不是直接保存对象内存；恢复时可以重放日志。
 */
bool FileManager::saveToFile(const std::string& filename, const std::vector<std::string>& logs) {
    // 文件写入：ofstream 表示输出文件流，打开失败时 is_open 为 false。
    std::ofstream outFile(filename); // [cite: 109]

    // 文件打开失败时返回 false，对应 SAVE 输出 0。
    if (!outFile.is_open()) {
        return false;
    }

    // 逐行写入日志，格式要求见文档 2.5 节：[日志ID] [原始命令]。
    for (size_t i = 0; i < logs.size(); ++i) {
        // logs[i] 中只存了原始命令，输出时需补齐递增的日志ID。
        outFile << (i + 1) << " " << logs[i] << "\n";
    }

    outFile.close();
    return true;
}

/**
 * 函数：FileManager::loadFromFile
 * 作用：从日志文件中读取命令序列，供 RESUME 重放。
 * 参数：filename 文件名；outCommands 输出命令 vector。
 * 返回值：读取和格式校验成功 true，失败 false。
 * 状态修改：清空并重新填充 outCommands，不直接修改 BankSystem。
 * 失败条件：文件打不开、日志编号不是连续递增、行格式错误、命令为空。
 * 答辩解释：读取时先校验文件格式，避免错误文件被当成合法日志重放。
 */
bool FileManager::loadFromFile(const std::string& filename, std::vector<std::string>& outCommands) {
    // 文件读取：ifstream 表示输入文件流。
    std::ifstream inFile(filename);
    if (!inFile.is_open()) return false;

    outCommands.clear();
    std::string line;
    int expectedId = 1;

    // 逐行读取文件。getline 会读入整行文本，不包含换行符。
    while (std::getline(inFile, line)) {
        // 兼容 Windows/Linux 行尾：如果有 \r，就手动去掉。
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        // 空行直接跳过。
        if (line.empty()) {
            continue;
        }

        // 用 stringstream 解析一行：先读取日志编号。
        std::stringstream ss(line);
        int id;
        if (!(ss >> id)) {
            return false;
        }

        // 日志编号必须从 1 开始连续递增，保证日志顺序可信。
        if (id != expectedId) {
            return false;
        }

        // 编号后必须有一个空格，避免格式不规范。
        if (ss.peek() != ' ') {
            return false;
        }
        
        ss.get(); // 吃掉日志ID后面的那个分隔空格

        // 剩余部分就是原始命令。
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
