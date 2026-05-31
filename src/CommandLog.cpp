#include "CommandLog.h"
#include <iostream>

void CommandLog::addLog(const std::string& command) {
    logs.push_back(command);
}

bool CommandLog::printLogs() const {
    if (logs.empty()) {
        return false;
    }

    for (size_t i = 0; i < logs.size(); ++i) {
        std::cout << (i + 1) << " " << logs[i] << std::endl;
    }
    return true;
}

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