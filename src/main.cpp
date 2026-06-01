#include <iostream>
#include <string>
#include <sstream>
#include <vector>
// --- 扁平化引用 ---
#include "BankSystem.h"
#include "CommandLog.h"
#include "FileManager.h"
#include "Config.h"

using namespace std;

bool noExtraToken(stringstream& ss) {
    string extra;
    return !(ss >> extra);
}

bool executeCommand(BankSystem* bank, const string& line, bool isReplay) {
    bank->setReplayMode(isReplay);
    stringstream ss(line);
    string cmd;
    if (!(ss >> cmd)) {
        bank->setReplayMode(false);
        return false;
    }

    bool success = false;
    bool shouldLog = false;
    bool customOutput = false;

    if (cmd == "OPEN") {
        int id; char type; string name; double amt;
        if (ss >> id >> type >> name >> amt && noExtraToken(ss)) {
            success = bank->openAccount(id, type, name, amt);
            shouldLog = true;
        }
    }
    else if (cmd == "CLOSE") {
        int id;
        if (ss >> id && noExtraToken(ss)) {
            success = bank->closeAccount(id);
            shouldLog = true;
        }
    }
    else if (cmd == "MODIFY") {
        string subCmd;
        if (ss >> subCmd) {
            if (subCmd == "NAME") {
                int id; string newName;
                if (ss >> id >> newName && noExtraToken(ss)) {
                    success = bank->modifyName(id, newName);
                    shouldLog = true;
                }
            }
            else if (subCmd == "CREDIT") {
                int id; double newLimit;
                if (ss >> id >> newLimit && noExtraToken(ss)) {
                    success = bank->modifyCredit(id, newLimit);
                    shouldLog = true;
                }
            }
        }
    }
    else if (cmd == "QUERY") {
        int id;
        if (ss >> id && noExtraToken(ss)) {
            customOutput = true;
            success = bank->queryAccount(id);
        }
    }
    else if (cmd == "QUERYALL" && noExtraToken(ss)) {
        customOutput = true;
        success = bank->queryAllAccounts();
    }
    else if (cmd == "DEPOSIT") {
        int id; double amt;
        if (ss >> id >> amt && noExtraToken(ss)) {
            success = bank->deposit(id, amt);
            shouldLog = true;
        }
    }
    else if (cmd == "WITHDRAW") {
        int id; double amt;
        if (ss >> id >> amt && noExtraToken(ss)) {
            success = bank->withdraw(id, amt);
            shouldLog = true;
        }
    }
    else if (cmd == "TRANSFER") {
        int srcId, tgtId; double amt;
        if (ss >> srcId >> tgtId >> amt && noExtraToken(ss)) {
            success = bank->transfer(srcId, tgtId, amt);
            shouldLog = true;
        }
    }
    else if (cmd == "SHOW_DATE" && noExtraToken(ss)) {
        customOutput = true;
        bank->showDate();
        success = true;
    }
    // ---------------------------------------------
    else if (cmd == "ADD_DAY") {
        int days;
        if (ss >> days && noExtraToken(ss)) {
            success = bank->addDay(days);
            shouldLog = true;
        }
    }
    else if (cmd == "SET_DATE") {
        int y, m, d;
        if (ss >> y >> m >> d && noExtraToken(ss)) {
            success = bank->setDate(y, m, d);
            shouldLog = true;
        }
    }
    else if (cmd == "CREATE_USER") {
        string username;
        if (ss >> username && noExtraToken(ss)) {
            success = bank->createUser(username);
            shouldLog = true;
        }
    }
    else if (cmd == "DELETE_USER") {
        string username;
        if (ss >> username && noExtraToken(ss)) {
            success = bank->deleteUser(username);
            shouldLog = true;
        }
    }
    else if (cmd == "QUERY_USER") {
        string username;
        if (ss >> username && noExtraToken(ss)) {
            customOutput = true;
            success = bank->queryUser(username);
        }
    }
    else if (cmd == "QUERY_USERLIST" && noExtraToken(ss)) {
        customOutput = true;
        success = bank->queryUserList();
    }
    else if (cmd == "SWITCH") {
        string username;
        if (ss >> username && noExtraToken(ss)) {
            success = bank->switchUser(username);
            shouldLog = true;
        }
    }
    else if (cmd == "WHOAMI" && noExtraToken(ss)) {
        customOutput = true;
        success = bank->whoAmI();
    }
    // --- 安全系统命令 ---
    else if (cmd == "LOGIN" && Config::ENABLE_SECURITY) {
        string username; string password;
        if (ss >> username >> password && noExtraToken(ss)) {
            success = bank->login(username, password);
        }
    }
    else if (cmd == "LOGOUT" && Config::ENABLE_SECURITY && noExtraToken(ss)) {
        success = bank->logout();
    }
    else if (cmd == "WHOLOGIN" && Config::ENABLE_SECURITY && noExtraToken(ss)) {
        customOutput = true;
        success = bank->whoLogin();
    }
    else if (cmd == "SET_PASSWORD" && Config::ENABLE_SECURITY) {
        string oldPassword; string newPassword;
        if (ss >> oldPassword >> newPassword && noExtraToken(ss)) {
            success = bank->setPassword(oldPassword, newPassword);
            shouldLog = true;
        }
    }
    else if (cmd == "UNLOCK_USER" && Config::ENABLE_SECURITY) {
        string username;
        if (ss >> username && noExtraToken(ss)) {
            success = bank->unlockUser(username);
            shouldLog = true;
        }
    }
    else if (cmd == "SECURITY_STATE" && Config::ENABLE_SECURITY && isReplay) {
        string username; string password; int failedCount; int lockedFlag;
        if (ss >> username >> password >> failedCount >> lockedFlag && noExtraToken(ss)) {
            success = bank->applySecurityState(username, password, failedCount, lockedFlag != 0);
            shouldLog = true;
        }
    }
    // --- 定期存款命令 ---
    else if (cmd == "FD_CREATE" && Config::ENABLE_FIXED_DEPOSIT) {
        int id; double amt; int termDays;
        if (ss >> id >> amt >> termDays && noExtraToken(ss)) {
            success = bank->createFixedDeposit(id, amt, termDays);
            shouldLog = true;
        }
    }
    else if (cmd == "FD_WITHDRAW" && Config::ENABLE_FIXED_DEPOSIT) {
        int id; int fdId; double amount;
        if (ss >> id >> fdId >> amount && noExtraToken(ss)) {
            success = bank->withdrawFixedDeposit(id, fdId, amount);
            shouldLog = true;
        }
    }
    else if (cmd == "FD_QUERY" && Config::ENABLE_FIXED_DEPOSIT) {
        int id;
        if (ss >> id && noExtraToken(ss)) {
            customOutput = true;
            success = bank->queryFixedDeposits(id);
        }
    }
    // --- 信用账户命令 ---
    else if (cmd == "CREDIT_CONSUME" && Config::ENABLE_REAL_CREDIT) {
        int id; double amt;
        if (ss >> id >> amt && noExtraToken(ss)) {
            success = bank->creditConsume(id, amt);
            shouldLog = true;
        }
    }
    else if (cmd == "CREDIT_CASH" && Config::ENABLE_REAL_CREDIT) {
        int id; double amt;
        if (ss >> id >> amt && noExtraToken(ss)) {
            success = bank->creditCash(id, amt);
            shouldLog = true;
        }
    }
    else if (cmd == "CREDIT_REPAY" && Config::ENABLE_REAL_CREDIT) {
        int id; double amt;
        if (ss >> id >> amt && noExtraToken(ss)) {
            success = bank->creditRepay(id, amt);
            shouldLog = true;
        }
    }
    else if (cmd == "CREDIT_BILL" && Config::ENABLE_REAL_CREDIT) {
        int id;
        if (ss >> id && noExtraToken(ss)) {
            customOutput = true;
            success = bank->creditBill(id);
        }
    }
    else if (cmd == "SET_REPAY_DAY" && Config::ENABLE_REAL_CREDIT) {
        int id; int day;
        if (ss >> id >> day && noExtraToken(ss)) {
            success = bank->setRepayDay(id, day);
            shouldLog = true;
        }
    }
    // --- 投资理财命令 ---
    else if (cmd == "CREATE_PRODUCT" && Config::ENABLE_INVESTMENT) {
        string name; double rate; int termDays;
        if (ss >> name >> rate >> termDays && noExtraToken(ss)) {
            success = bank->createInvestmentProduct(name, rate, termDays);
            shouldLog = true;
        }
    }
    else if (cmd == "DELETE_PRODUCT" && Config::ENABLE_INVESTMENT) {
        string name;
        if (ss >> name && noExtraToken(ss)) {
            success = bank->deleteInvestmentProduct(name);
            shouldLog = true;
        }
    }
    else if (cmd == "BUY_INVESTMENT" && Config::ENABLE_INVESTMENT) {
        int id; string productName; double amount;
        if (ss >> id >> productName >> amount && noExtraToken(ss)) {
            success = bank->buyInvestment(id, productName, amount);
            shouldLog = true;
        }
    }
    else if (cmd == "REDEEM_INVESTMENT" && Config::ENABLE_INVESTMENT) {
        int id; string productName; double amount;
        if (ss >> id >> productName >> amount && noExtraToken(ss)) {
            success = bank->redeemInvestment(id, productName, amount);
            shouldLog = true;
        }
    }
    else if (cmd == "QUERY_INVESTMENT" && Config::ENABLE_INVESTMENT) {
        int id;
        if (ss >> id && noExtraToken(ss)) {
            customOutput = true;
            success = bank->queryInvestments(id);
        }
    }
    // --- 共享账户命令 ---
    else if (cmd == "SHARE_ACCOUNT" && Config::ENABLE_SHARED_ACCOUNT) {
        int id; string username;
        if (ss >> id >> username && noExtraToken(ss)) {
            success = bank->shareAccount(id, username);
            shouldLog = true;
        }
    }
    else if (cmd == "UNSHARE_ACCOUNT" && Config::ENABLE_SHARED_ACCOUNT) {
        int id; string username;
        if (ss >> id >> username && noExtraToken(ss)) {
            success = bank->unshareAccount(id, username);
            shouldLog = true;
        }
    }
    else if (cmd == "QUERY_SHARED" && Config::ENABLE_SHARED_ACCOUNT && noExtraToken(ss)) {
        customOutput = true;
        success = bank->querySharedAccounts();
    }
    else if (cmd == "QUERY_SHARE_USERS" && Config::ENABLE_SHARED_ACCOUNT) {
        int id;
        if (ss >> id && noExtraToken(ss)) {
            customOutput = true;
            success = bank->queryShareUsers(id);
        }
    }
    else {
        success = false;
    }

    // 格式A核心：非重放状态下，如果失败输出0；如果成功且不是自定义输出（如OPEN），才输出1
    if (!isReplay) {
        if (!success) {
            cout << "0" << endl;
        }
        else if (!customOutput) {
            cout << "1" << endl;
        }
    }

    bool result = success && shouldLog;
    bank->setReplayMode(false);
    return result;
}

int main() {
    BankSystem* bank = new BankSystem();
    CommandLog commandLog;
    string line;

    while (getline(cin, line)) {
        // --- 保留：清理 Linux 测评机下行尾的 \r 幽灵字符 ---
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty()) continue;

        stringstream ss(line);
        string cmd;
        ss >> cmd;

        if (cmd == "LOG" && noExtraToken(ss)) {
            if (!commandLog.printLogs()) {
                cout << "0" << endl;
            }
        }
        else if (cmd == "SAVE") {
            string filename;
            vector<string> saveLogs = commandLog.getAllLogs();
            if (Config::ENABLE_SECURITY) {
                bank->appendSecurityStateCommands(saveLogs);
            }
            if ((!Config::ENABLE_SECURITY || bank->isSecurityAdmin()) && ss >> filename && noExtraToken(ss) && FileManager::saveToFile(filename, saveLogs)) {
                cout << "1" << endl;
            }
            else {
                cout << "0" << endl;
            }
        }

        else if (cmd == "RESUME") {
            string filename;
            vector<string> savedCommands;

            if ((!Config::ENABLE_SECURITY || bank->isSecurityAdmin()) && commandLog.getMaxLogId() == 0 && ss >> filename && noExtraToken(ss) && FileManager::loadFromFile(filename, savedCommands)) {
                BankSystem* tempBank = new BankSystem();
                CommandLog tempLog;
                bool ok = true;

                for (const string& savedCmd : savedCommands) {
                    bool isInternalSecurityState = savedCmd.size() >= 15 && savedCmd.substr(0, 15) == "SECURITY_STATE ";
                    bool shouldLog = executeCommand(tempBank, savedCmd, true);
                    if (shouldLog) {
                        if (!isInternalSecurityState) {
                            tempLog.addLog(savedCmd);
                        }
                    }
                    else {
                        ok = false;
                        break;
                    }
                }

                if (ok) {
                    delete bank;
                    bank = tempBank;
                    commandLog = tempLog;
                    cout << "1" << endl;
                }
                else {
                    delete tempBank;
                    cout << "0" << endl;
                }
            }
            else {
                cout << "0" << endl;
            }
        }
        
        else if (cmd == "ROLLBACK") {
            int logId;
            if ((!Config::ENABLE_SECURITY || bank->isSecurityAdmin()) && ss >> logId && noExtraToken(ss) && commandLog.truncateTo(logId)) {
                vector<string> validLogs = commandLog.getAllLogs();
                delete bank;
                bank = new BankSystem();
                for (const string& validCmd : validLogs) {
                    executeCommand(bank, validCmd, true);
                }
                cout << "1" << endl;
            }
            else {
                cout << "0" << endl;
            }
        }
        else {
            bool shouldLog = executeCommand(bank, line, false);
            if (shouldLog) {
                commandLog.addLog(line);
            }
        }
    }

    delete bank;
    return 0;
}
