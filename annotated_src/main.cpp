/*
 * 文件：main.cpp
 * 功能：程序入口，负责读取用户输入、解析命令、调用 BankSystem、输出 1/0、管理日志、SAVE/RESUME/ROLLBACK。
 * 系统位置：这是整个银行管理系统的最外层控制器，所有命令都先经过这里。
 * 依赖模块：依赖 BankSystem 执行业务；依赖 CommandLog 管理日志；依赖 FileManager 读写日志文件；依赖 Config 控制扩展命令开关。
 * C++知识点：main 函数、getline、stringstream、指针 new/delete、vector、文件 I/O 调用、函数分发、日志重放。
 */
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

/*
 * 函数：noExtraToken
 * 作用：检查当前命令参数后面是否还有多余内容。
 * 参数：ss 是 stringstream 引用，里面保存一行命令的解析状态。
 * 返回值：没有多余参数返回 true，有多余参数返回 false。
 * 状态修改：会尝试从 ss 中再读取一个字符串，因此会推进流位置，但只用于参数检查。
 * 答辩解释：这样可以防止 OPEN 1 S a 100 xxx 这种多余参数被误判为合法命令。
 */
bool noExtraToken(stringstream& ss) {
    string extra;
    return !(ss >> extra);
}

/*
 * 函数：executeCommand
 * 作用：解析一条普通业务命令并调用 BankSystem 执行。
 * 参数：bank 是银行系统指针；line 是原始命令字符串；isReplay 表示是否处于日志重放。
 * 返回值：true 表示该命令成功执行且应该写入日志；false 表示不写日志。
 * 状态修改：会间接修改 BankSystem，例如开户、存款、转账、日期推进等。
 * 调用关系：main 对普通输入调用它；RESUME/ROLLBACK 重放日志时也调用它。
 * 答辩解释：它是“命令字符串”和“成员函数调用”之间的桥梁，同时统一控制输出和日志规则。
 */
bool executeCommand(BankSystem* bank, const string& line, bool isReplay) {
    // 重放模式标记：BankSystem 中的部分权限和安全状态恢复逻辑会参考它。
    bank->setReplayMode(isReplay);
    stringstream ss(line);
    string cmd;
    if (!(ss >> cmd)) {
        bank->setReplayMode(false);
        return false;
    }

    // success：业务是否成功；shouldLog：成功后是否需要写日志；customOutput：命令是否自己输出内容。
    bool success = false;
    bool shouldLog = false;
    bool customOutput = false;

    // OPEN：开户命令，格式 OPEN id type name amount。
    // 流程：解析参数 -> BankSystem::openAccount -> 成功输出 1 -> 记录日志。
    if (cmd == "OPEN") {
        int id; char type; string name; double amt;
        if (ss >> id >> type >> name >> amt && noExtraToken(ss)) {
            success = bank->openAccount(id, type, name, amt);
            shouldLog = true;
        }
    }
    // CLOSE：销户命令，格式 CLOSE id。
    else if (cmd == "CLOSE") {
        int id;
        if (ss >> id && noExtraToken(ss)) {
            success = bank->closeAccount(id);
            shouldLog = true;
        }
    }
    // MODIFY：修改命令，有两个子命令 NAME 和 CREDIT。
    else if (cmd == "MODIFY") {
        string subCmd;
        if (ss >> subCmd) {
            // MODIFY NAME：修改账户名。
            if (subCmd == "NAME") {
                int id; string newName;
                if (ss >> id >> newName && noExtraToken(ss)) {
                    success = bank->modifyName(id, newName);
                    shouldLog = true;
                }
            }
            // MODIFY CREDIT：修改信用额度，只能作用于信用账户。
            else if (subCmd == "CREDIT") {
                int id; double newLimit;
                if (ss >> id >> newLimit && noExtraToken(ss)) {
                    success = bank->modifyCredit(id, newLimit);
                    shouldLog = true;
                }
            }
        }
    }
    // QUERY：查询单个账户。它会直接输出账户信息，所以 customOutput = true，不再额外输出 1。
    else if (cmd == "QUERY") {
        int id;
        if (ss >> id && noExtraToken(ss)) {
            customOutput = true;
            success = bank->queryAccount(id);
        }
    }
    // QUERYALL：查询当前用户所有账户。
    else if (cmd == "QUERYALL" && noExtraToken(ss)) {
        customOutput = true;
        success = bank->queryAllAccounts();
    }
    // DEPOSIT：存款，成功改变余额，所以需要日志。
    else if (cmd == "DEPOSIT") {
        int id; double amt;
        if (ss >> id >> amt && noExtraToken(ss)) {
            success = bank->deposit(id, amt);
            shouldLog = true;
        }
    }
    // WITHDRAW：取款，通过 Account* 多态执行储蓄或信用账户规则。
    else if (cmd == "WITHDRAW") {
        int id; double amt;
        if (ss >> id >> amt && noExtraToken(ss)) {
            success = bank->withdraw(id, amt);
            shouldLog = true;
        }
    }
    // TRANSFER：转账，先源账户扣款成功，再目标账户入账。
    else if (cmd == "TRANSFER") {
        int srcId, tgtId; double amt;
        if (ss >> srcId >> tgtId >> amt && noExtraToken(ss)) {
            success = bank->transfer(srcId, tgtId, amt);
            shouldLog = true;
        }
    }
    // SHOW_DATE：显示日期，直接输出英文日期，不记录日志。
    else if (cmd == "SHOW_DATE" && noExtraToken(ss)) {
        customOutput = true;
        bank->showDate();
        success = true;
    }
    // ---------------------------------------------
    // ADD_DAY：日期推进，成功后 BankSystem 会触发所有账户利息结算。
    else if (cmd == "ADD_DAY") {
        int days;
        if (ss >> days && noExtraToken(ss)) {
            success = bank->addDay(days);
            shouldLog = true;
        }
    }
    // SET_DATE：设置到更晚日期，成功后同样触发全局利息结算。
    else if (cmd == "SET_DATE") {
        int y, m, d;
        if (ss >> y >> m >> d && noExtraToken(ss)) {
            success = bank->setDate(y, m, d);
            shouldLog = true;
        }
    }
    // CREATE_USER：管理员创建用户。
    else if (cmd == "CREATE_USER") {
        string username;
        if (ss >> username && noExtraToken(ss)) {
            success = bank->createUser(username);
            shouldLog = true;
        }
    }
    // DELETE_USER：管理员删除无账户用户。
    else if (cmd == "DELETE_USER") {
        string username;
        if (ss >> username && noExtraToken(ss)) {
            success = bank->deleteUser(username);
            shouldLog = true;
        }
    }
    // QUERY_USER：管理员查询某用户账户，属于自定义输出。
    else if (cmd == "QUERY_USER") {
        string username;
        if (ss >> username && noExtraToken(ss)) {
            customOutput = true;
            success = bank->queryUser(username);
        }
    }
    // QUERY_USERLIST：管理员查看所有用户及账户数量。
    else if (cmd == "QUERY_USERLIST" && noExtraToken(ss)) {
        customOutput = true;
        success = bank->queryUserList();
    }
    // SWITCH：切换当前操作用户。
    else if (cmd == "SWITCH") {
        string username;
        if (ss >> username && noExtraToken(ss)) {
            success = bank->switchUser(username);
            shouldLog = true;
        }
    }
    // WHOAMI：输出当前操作用户。
    else if (cmd == "WHOAMI" && noExtraToken(ss)) {
        customOutput = true;
        success = bank->whoAmI();
    }
    // --- 安全系统命令 ---
    // 当前 Config::ENABLE_SECURITY=false，所以这些命令默认不会进入对应分支。
    // 这里需要注意：分支条件写成 cmd == "LOGIN" && Config::ENABLE_SECURITY。
    // 当开关为 false 时，即使用户输入 LOGIN，也会继续往后走，最后进入“未识别命令”并输出 0。
    // 这样做的好处是：不开启扩展功能时，基础评测不会受到安全命令影响；开启后又能复用下面的解析逻辑。
    // 安全系统命令整体流程：解析用户名/密码等参数 -> 调用 BankSystem 安全函数 -> 成功或失败按普通规则输出。
    else if (cmd == "LOGIN" && Config::ENABLE_SECURITY) {
        // LOGIN：只做登录验证，不改变账户余额，所以这里没有 shouldLog = true。
        // 开启安全功能后，BankSystem::login 会检查用户是否存在、是否锁定、密码是否正确。
        string username; string password;
        if (ss >> username >> password && noExtraToken(ss)) {
            success = bank->login(username, password);
        }
    }
    else if (cmd == "LOGOUT" && Config::ENABLE_SECURITY && noExtraToken(ss)) {
        // LOGOUT：清空安全登录用户。当前代码中不写日志，因为它更像会话状态，不是银行业务状态。
        success = bank->logout();
    }
    else if (cmd == "WHOLOGIN" && Config::ENABLE_SECURITY && noExtraToken(ss)) {
        // WHOLOGIN：查询当前安全登录用户，会直接输出用户名或 NONE，所以 customOutput = true。
        customOutput = true;
        success = bank->whoLogin();
    }
    else if (cmd == "SET_PASSWORD" && Config::ENABLE_SECURITY) {
        // SET_PASSWORD：修改密码属于状态变化，所以成功后应写日志。
        // 这里解析 oldPassword 和 newPassword，真正的旧密码校验在 BankSystem::setPassword 中完成。
        string oldPassword; string newPassword;
        if (ss >> oldPassword >> newPassword && noExtraToken(ss)) {
            success = bank->setPassword(oldPassword, newPassword);
            shouldLog = true;
        }
    }
    else if (cmd == "UNLOCK_USER" && Config::ENABLE_SECURITY) {
        // UNLOCK_USER：管理员解锁用户，也属于状powershell -ExecutionPolicy Bypass -File .\demo_test.ps1powershell -ExecutionPolicy Bypass -File .\demo_test.ps1态变化，所以成功后写日志。
        // 权限检查不在 main 中做，而是在 BankSystem::unlockUser 中做。
        string username;
        if (ss >> username && noExtraToken(ss)) {
            success = bank->unlockUser(username);
            shouldLog = true;
        }
    }
    else if (cmd == "SECURITY_STATE" && Config::ENABLE_SECURITY && isReplay) {
        // SECURITY_STATE：内部恢复命令，只允许在 RESUME 重放时使用。
        // 它不是给普通用户手动输入的业务命令，而是 SAVE 时为了保存密码/锁定状态而追加的内部命令。
        // 参数含义：用户名、密码、失败次数、锁定标记；lockedFlag != 0 表示锁定。
        string username; string password; int failedCount; int lockedFlag;
        if (ss >> username >> password >> failedCount >> lockedFlag && noExtraToken(ss)) {
            success = bank->applySecurityState(username, password, failedCount, lockedFlag != 0);
            shouldLog = true;
        }
    }
    // --- 定期存款命令 ---
    // FD_CREATE：从储蓄账户活期余额划出资金，创建一笔定期。
    else if (cmd == "FD_CREATE" && Config::ENABLE_FIXED_DEPOSIT) {
        int id; double amt; int termDays;
        if (ss >> id >> amt >> termDays && noExtraToken(ss)) {
            success = bank->createFixedDeposit(id, amt, termDays);
            shouldLog = true;
        }
    }
    // FD_WITHDRAW：支取定期，SavingsAccount 内部判断到期或提前。
    else if (cmd == "FD_WITHDRAW" && Config::ENABLE_FIXED_DEPOSIT) {
        int id; int fdId; double amount;
        if (ss >> id >> fdId >> amount && noExtraToken(ss)) {
            success = bank->withdrawFixedDeposit(id, fdId, amount);
            shouldLog = true;
        }
    }
    // FD_QUERY：查询有效定期，属于自定义输出，不写日志。
    else if (cmd == "FD_QUERY" && Config::ENABLE_FIXED_DEPOSIT) {
        int id;
        if (ss >> id && noExtraToken(ss)) {
            customOutput = true;
            success = bank->queryFixedDeposits(id);
        }
    }
    // --- 信用账户命令 ---
    // CREDIT_CONSUME：消费，创建类型 C 的负债记录。
    else if (cmd == "CREDIT_CONSUME" && Config::ENABLE_REAL_CREDIT) {
        int id; double amt;
        if (ss >> id >> amt && noExtraToken(ss)) {
            success = bank->creditConsume(id, amt);
            shouldLog = true;
        }
    }
    // CREDIT_CASH：取现，创建类型 W 的负债记录，后续次日起计息。
    else if (cmd == "CREDIT_CASH" && Config::ENABLE_REAL_CREDIT) {
        int id; double amt;
        if (ss >> id >> amt && noExtraToken(ss)) {
            success = bank->creditCash(id, amt);
            shouldLog = true;
        }
    }
    // CREDIT_REPAY：还款，增加余额并偿还负债本金。
    else if (cmd == "CREDIT_REPAY" && Config::ENABLE_REAL_CREDIT) {
        int id; double amt;
        if (ss >> id >> amt && noExtraToken(ss)) {
            success = bank->creditRepay(id, amt);
            shouldLog = true;
        }
    }
    // CREDIT_BILL：查询账单，属于自定义输出。
    else if (cmd == "CREDIT_BILL" && Config::ENABLE_REAL_CREDIT) {
        int id;
        if (ss >> id && noExtraToken(ss)) {
            customOutput = true;
            success = bank->creditBill(id);
        }
    }
    // SET_REPAY_DAY：设置信用账户每月还款日。
    else if (cmd == "SET_REPAY_DAY" && Config::ENABLE_REAL_CREDIT) {
        int id; int day;
        if (ss >> id >> day && noExtraToken(ss)) {
            success = bank->setRepayDay(id, day);
            shouldLog = true;
        }
    }
    // --- 投资理财命令 ---
    // 当前 Config::ENABLE_INVESTMENT=false，所以这些命令默认不会生效。
    // 关闭时输入 CREATE_PRODUCT、BUY_INVESTMENT 等会落入最后的 else，输出 0。
    // 如果开启，流程是：管理员创建产品 -> 用户购买产品 -> User 保存 InvestmentHolding -> 到期或提前赎回。
    // 投资理财不新增账户类型，而是挂在 User 下，并记录资金来源账户 ID。
    else if (cmd == "CREATE_PRODUCT" && Config::ENABLE_INVESTMENT) {
        // CREATE_PRODUCT：管理员创建系统级理财产品。
        // 参数：产品名、年化收益率、期限天数。成功后写日志，便于 SAVE/RESUME 重放恢复产品目录。
        string name; double rate; int termDays;
        if (ss >> name >> rate >> termDays && noExtraToken(ss)) {
            success = bank->createInvestmentProduct(name, rate, termDays);
            shouldLog = true;
        }
    }
    else if (cmd == "DELETE_PRODUCT" && Config::ENABLE_INVESTMENT) {
        // DELETE_PRODUCT：管理员删除产品目录中的产品。
        // 注意：当前代码只删除产品定义，不在这里遍历用户持仓；这里需要注意开启前应配合测试确认规则。
        string name;
        if (ss >> name && noExtraToken(ss)) {
            success = bank->deleteInvestmentProduct(name);
            shouldLog = true;
        }
    }
    else if (cmd == "BUY_INVESTMENT" && Config::ENABLE_INVESTMENT) {
        // BUY_INVESTMENT：用户使用某个账户余额购买理财。
        // BankSystem::buyInvestment 会先查产品，再查账户，再调用 acc->withdraw(amount) 扣款。
        int id; string productName; double amount;
        if (ss >> id >> productName >> amount && noExtraToken(ss)) {
            success = bank->buyInvestment(id, productName, amount);
            shouldLog = true;
        }
    }
    else if (cmd == "REDEEM_INVESTMENT" && Config::ENABLE_INVESTMENT) {
        // REDEEM_INVESTMENT：用户赎回理财。
        // User::redeemInvestment 计算 payout，本金和收益再通过 acc->deposit(payout) 回到账户。
        int id; string productName; double amount;
        if (ss >> id >> productName >> amount && noExtraToken(ss)) {
            success = bank->redeemInvestment(id, productName, amount);
            shouldLog = true;
        }
    }
    else if (cmd == "QUERY_INVESTMENT" && Config::ENABLE_INVESTMENT) {
        // QUERY_INVESTMENT：查询投资持仓，会直接输出持仓明细，所以 customOutput = true，不写日志。
        int id;
        if (ss >> id && noExtraToken(ss)) {
            customOutput = true;
            success = bank->queryInvestments(id);
        }
    }
    // --- 共享账户命令 ---
    // 当前 Config::ENABLE_SHARED_ACCOUNT=false，所以这些命令默认不会生效。
    // 关闭时输入 SHARE_ACCOUNT、QUERY_SHARED 等会输出 0。
    // 如果开启，设计思路是“不转移账户所有权，只增加授权访问关系”。
    // 授权关系保存在 BankSystem::sharedAccountUsers，账户仍然保存在原所有者 User 的 accounts 中。
    else if (cmd == "SHARE_ACCOUNT" && Config::ENABLE_SHARED_ACCOUNT) {
        // SHARE_ACCOUNT：当前用户把自己名下的账户授权给另一个用户。
        // 成功后写日志，恢复时可以重放授权关系。
        int id; string username;
        if (ss >> id >> username && noExtraToken(ss)) {
            success = bank->shareAccount(id, username);
            shouldLog = true;
        }
    }
    else if (cmd == "UNSHARE_ACCOUNT" && Config::ENABLE_SHARED_ACCOUNT) {
        // UNSHARE_ACCOUNT：取消某个用户对当前用户账户的访问权限。
        // 成功后写日志，保证 ROLLBACK/SAVE/RESUME 能恢复授权变化。
        int id; string username;
        if (ss >> id >> username && noExtraToken(ss)) {
            success = bank->unshareAccount(id, username);
            shouldLog = true;
        }
    }
    else if (cmd == "QUERY_SHARED" && Config::ENABLE_SHARED_ACCOUNT && noExtraToken(ss)) {
        // QUERY_SHARED：查询授权给当前用户的账户。它直接输出账户信息，所以 customOutput = true。
        customOutput = true;
        success = bank->querySharedAccounts();
    }
    else if (cmd == "QUERY_SHARE_USERS" && Config::ENABLE_SHARED_ACCOUNT) {
        // QUERY_SHARE_USERS：账户所有者查询某账户授权给了哪些用户。
        // 它直接输出 SHARED_USER 行，所以 customOutput = true。
        int id;
        if (ss >> id && noExtraToken(ss)) {
            customOutput = true;
            success = bank->queryShareUsers(id);
        }
    }
    else {
        // 未识别命令或功能开关关闭：执行失败。
        success = false;
    }

    // 输出规则：非重放状态下，如果失败输出 0；如果成功且不是自定义输出，才输出 1。
    // 查询类和 SHOW_DATE 等命令已经自己输出内容，所以不再额外输出 1。
    if (!isReplay) {
        if (!success) {
            cout << "0" << endl;
        }
        else if (!customOutput) {
            cout << "1" << endl;
        }
    }

    // 只有成功且会改变系统状态的命令，才返回 true 给 main 写日志。
    bool result = success && shouldLog;
    bank->setReplayMode(false);
    return result;
}

/*
 * 函数：main
 * 作用：程序入口，循环读取标准输入直到 EOF。
 * 返回值：0 表示程序正常结束。
 * 状态修改：创建并维护 BankSystem 和 CommandLog，执行命令时改变系统状态。
 * 关键流程：普通命令 -> executeCommand；LOG/SAVE/RESUME/ROLLBACK 在 main 中特殊处理。
 * 答辩解释：main 不直接写具体业务，而是负责输入输出、日志管理和系统生命周期。
 */
int main() {
    // 对象创建：bank 用指针是因为 RESUME/ROLLBACK 需要删除并替换整个系统对象。
    BankSystem* bank = new BankSystem();
    CommandLog commandLog;
    string line;

    // 输入循环：每次读取一整行命令。
    while (getline(cin, line)) {
        // --- 保留：清理 Linux 测评机下行尾的 \r 幽灵字符 ---
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty()) continue;

        stringstream ss(line);
        string cmd;
        ss >> cmd;

        // LOG：输出当前日志，不改变系统状态，也不进入日志。
        if (cmd == "LOG" && noExtraToken(ss)) {
            if (!commandLog.printLogs()) {
                cout << "0" << endl;
            }
        }
        // SAVE：把当前日志保存到文件。保存的是命令日志，不是直接保存对象内存。
        else if (cmd == "SAVE") {
            string filename;
            vector<string> saveLogs = commandLog.getAllLogs();
            if (Config::ENABLE_SECURITY) {
                // 安全功能默认关闭，所以当前通常不会执行。
                // 如果开启，普通成功命令日志不足以保存密码、锁定状态、失败次数，因此额外追加 SECURITY_STATE 内部命令。
                bank->appendSecurityStateCommands(saveLogs);
            }
            // 权限说明：安全功能关闭时任何当前流程都可 SAVE；安全功能开启时要求安全管理员。
            // 文件写入由 FileManager::saveToFile 完成，写入内容仍然是“编号 + 命令”。
            if ((!Config::ENABLE_SECURITY || bank->isSecurityAdmin()) && ss >> filename && noExtraToken(ss) && FileManager::saveToFile(filename, saveLogs)) {
                cout << "1" << endl;
            }
            else {
                cout << "0" << endl;
            }
        }

        // RESUME：从文件恢复系统。要求当前日志为空，避免在已有状态上叠加恢复。
        else if (cmd == "RESUME") {
            string filename;
            vector<string> savedCommands;

            // 权限说明：安全功能默认关闭时不检查安全管理员；若开启，则只有安全管理员能恢复系统。
            // 日志为空要求：RESUME 只能从初始状态恢复，避免当前已有状态和文件日志混合。
            if ((!Config::ENABLE_SECURITY || bank->isSecurityAdmin()) && commandLog.getMaxLogId() == 0 && ss >> filename && noExtraToken(ss) && FileManager::loadFromFile(filename, savedCommands)) {
                // 创建临时系统，先在临时对象上重放。只有全部成功后才替换当前系统。
                BankSystem* tempBank = new BankSystem();
                CommandLog tempLog;
                bool ok = true;

                // 重放文件中的每条命令。isReplay=true 表示不输出 1/0，也不按普通交互记录日志。
                for (const string& savedCmd : savedCommands) {
                    // SECURITY_STATE 是安全扩展的内部恢复命令，不应该重新加入用户可见日志。
                    // 当前安全功能默认关闭，所以通常不会出现；开启后它用于恢复密码、失败次数和锁定状态。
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
                    // 恢复成功：释放旧系统，用临时系统替换当前系统。
                    delete bank;
                    bank = tempBank;
                    commandLog = tempLog;
                    cout << "1" << endl;
                }
                else {
                    // 恢复失败：丢弃临时系统，原系统保持不变。
                    delete tempBank;
                    cout << "0" << endl;
                }
            }
            else {
                cout << "0" << endl;
            }
        }
        
        // ROLLBACK：回滚到某条日志之后的状态。
        else if (cmd == "ROLLBACK") {
            int logId;
            if ((!Config::ENABLE_SECURITY || bank->isSecurityAdmin()) && ss >> logId && noExtraToken(ss) && commandLog.truncateTo(logId)) {
                // 回滚核心：保留截断后的日志，删除当前系统，重新从初始状态重放日志。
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
            // 普通命令统一交给 executeCommand。
            bool shouldLog = executeCommand(bank, line, false);
            if (shouldLog) {
                commandLog.addLog(line);
            }
        }
    }

    // 释放动态创建的银行系统对象，间接释放所有用户和账户。
    delete bank;
    return 0;
}
