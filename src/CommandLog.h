#pragma once
#pragma once
#include <string>
#include <vector>

class CommandLog {
private:
    // 存储所有改变了系统状态的合法命令字符串 
    std::vector<std::string> logs;

public:
    // 添加一条成功执行的命令记录
    void addLog(const std::string& command);

    // 打印所有日志 (对应 LOG 命令) [cite: 96]
    bool printLogs() const;

    // 获取截断后的所有日志 (用于执行 ROLLBACK 时重新播放)
    std::vector<std::string> getLogsUpTo(int logId) const;

    // 截断日志：将记录截断到指定的 logId，删除之后的记录 
    bool truncateTo(int logId);

    // 获取所有日志，后续用于 SAVE 保存到文件
    const std::vector<std::string>& getAllLogs() const { return logs; }

    // 获取当前最大日志 ID
    int getMaxLogId() const { return static_cast<int>(logs.size()); }
};
