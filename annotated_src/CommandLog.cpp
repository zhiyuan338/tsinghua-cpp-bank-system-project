/*
 * 文件：CommandLog.cpp
 * 功能：实现日志添加、打印、截断和读取。
 * 系统位置：由 main.cpp 调用，支撑 LOG、ROLLBACK、SAVE、RESUME 的命令日志机制。
 * 依赖模块：依赖 CommandLog.h；使用 iostream 输出日志。
 * C++知识点：vector push_back/resize/遍历、const 成员函数、顺序编号。
 */
#include "CommandLog.h"
#include <iostream>

/*
 * 函数：CommandLog::addLog
 * 作用：添加一条成功执行且需要记录的命令。
 * 参数：command 原始命令字符串。
 * 返回值：void。
 * 状态修改：向 logs 追加元素。
 * 调用关系：main.cpp 在 executeCommand 返回 true 后调用。
 */
void CommandLog::addLog(const std::string& command) {
    logs.push_back(command);
}

/*
 * 函数：CommandLog::printLogs
 * 作用：输出所有日志，对应 LOG 命令。
 * 返回值：有日志输出返回 true，没有日志返回 false。
 * 状态修改：不修改日志，所以是 const。
 * 输出格式：日志编号 + 空格 + 原始命令。
 */
bool CommandLog::printLogs() const {
    if (logs.empty()) {
        return false;
    }

    // 日志编号从 1 开始，所以输出 i + 1。
    for (size_t i = 0; i < logs.size(); ++i) {
        std::cout << (i + 1) << " " << logs[i] << std::endl;
    }
    return true;
}

/*
 * 函数：CommandLog::truncateTo
 * 作用：把日志截断到指定编号，用于 ROLLBACK。
 * 参数：logId 目标日志编号。
 * 返回值：成功 true，编号非法 false。
 * 状态修改：可能清空或缩短 logs。
 * 答辩解释：回滚不是反向撤销每一步，而是截断日志后从头重放。
 */
bool CommandLog::truncateTo(int logId) {
    if (logId == 0) {
        logs.clear();
        return true;
    }

    if (logId < 0 || logId > static_cast<int>(logs.size())) {
        return false;
    }

    logs.resize(logId);
    return true;
}

/*
 * 函数：CommandLog::getLogsUpTo
 * 作用：返回前 logId 条日志的副本。
 * 参数：logId 目标编号。
 * 返回值：日志字符串 vector；非法编号返回空 vector。
 * 状态修改：不修改原日志。
 */
std::vector<std::string> CommandLog::getLogsUpTo(int logId) const {
    std::vector<std::string> result;
    if (logId <= 0 || logId > static_cast<int>(logs.size())) {
        return result;
    }
    for (int i = 0; i < logId; ++i) {
        result.push_back(logs[i]);
    }
    return result;
}
