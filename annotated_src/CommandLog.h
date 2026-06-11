/*
 * 文件：CommandLog.h
 * 功能：声明命令日志类 CommandLog，保存成功执行并改变系统状态的命令字符串。
 * 系统位置：main.cpp 持有 CommandLog 对象，用它实现 LOG、ROLLBACK、SAVE。
 * 依赖模块：依赖 string 保存命令文本，依赖 vector 保存顺序日志。
 * C++知识点：class、private 成员、vector、const 引用返回、封装。
 */
#pragma once
#pragma once
#include <string>
#include <vector>

/*
 * 类 CommandLog：
 * 现实对象：银行系统操作流水或命令记录本。
 * 为什么需要：ROLLBACK 和 RESUME 都依赖“从初始状态重放成功命令”恢复状态。
 * 关系：main.cpp 创建 CommandLog；FileManager 保存/读取 CommandLog 中的命令。
 * 知识点：vector 顺序存储、封装、const 成员函数。
 */
class CommandLog {
private:
    // vector<string>：按顺序保存命令。第 0 个元素对应输出日志 ID 1。
    // private：外部不能随意改日志，只能通过 addLog/truncateTo 等函数维护。
    std::vector<std::string> logs;

public:
    // 添加一条成功执行的命令记录。查询和失败命令不会调用它。
    void addLog(const std::string& command);

    // 打印所有日志 (对应 LOG 命令)。返回 false 表示当前没有日志。
    bool printLogs() const;

    // 获取截断后的所有日志 (用于执行 ROLLBACK 时重新播放)。当前主流程中保留但未直接使用。
    std::vector<std::string> getLogsUpTo(int logId) const;

    // 截断日志：将记录截断到指定的 logId，删除之后的记录。
    bool truncateTo(int logId);

    // 获取所有日志，后续用于 SAVE 保存到文件。返回常引用避免复制，也避免外部直接修改。
    const std::vector<std::string>& getAllLogs() const { return logs; }

    // 获取当前最大日志 ID，也就是 logs 的数量。
    int getMaxLogId() const { return static_cast<int>(logs.size()); }
};
