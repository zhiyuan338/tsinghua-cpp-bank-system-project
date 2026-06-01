#pragma once
#ifndef BANKSYSTEM_H
#define BANKSYSTEM_H

#include <map>
#include <string>
#include <vector>
#include "User.h" // 引入用户类
#include "Date.h"  // 引入日期类

struct InvestmentProduct {
    std::string name;
    double annualRate;
    int termDays;

    InvestmentProduct() : name(""), annualRate(0.0), termDays(0) {}
    InvestmentProduct(const std::string& _name, double _annualRate, int _termDays)
        : name(_name), annualRate(_annualRate), termDays(_termDays) {}
};

class BankSystem {
private:
    // 存储所有用户，Key 为用户名，Value 为用户对象的指针
    std::map<std::string, User*> users;

    // 当前登录的用户指针
    User* currentUser;

    // 系统的全局当前日期
    Date currentDate;

    // 安全系统当前登录用户（仅在 Config::ENABLE_SECURITY=true 时使用）
    User* securityUser;

    // 日志重放状态，用于 SAVE / RESUME / ROLLBACK 恢复安全状态
    bool replayMode;

    // 投资理财产品目录，由系统统一管理，用户只保存持仓。
    std::map<std::string, InvestmentProduct> investmentProducts;

    // 共享账户授权表：Key 为账户 ID，Value 为可访问该账户的用户名列表。
    std::map<int, std::vector<std::string>> sharedAccountUsers;

    // --- 内部辅助函数 ---

    // 检查账户 ID 是否在全局（所有用户中）唯一 
    bool isAccountIdUnique(int accountId) const;

    // 跨用户查找账户指针（转账功能需要用到目标账户）
    Account* findAccountGlobally(int accountId) const;

    // 触发全局利息结算（当日期增加或设置时调用）
    void triggerGlobalInterestSettlement();

    bool isSharedWithUser(int accountId, const std::string& username) const;
    Account* findSharedAccountForCurrentUser(int accountId) const;

public:
    // 构造与析构
    BankSystem();
    ~BankSystem();

    // ==========================================
    // 下面的函数返回值均设计为 bool，
    // 方便外层调用时直接根据 true/false 输出 1 或 0 [cite: 30]
    // ==========================================

    // --- 1. 基础功能：账户管理 ---
    bool openAccount(int id, char type, const std::string& name, double amount);
    bool closeAccount(int id);
    bool modifyName(int id, const std::string& newName);
    bool modifyCredit(int id, double newLimit);
    bool queryAccount(int id) const;
    bool queryAllAccounts() const;

    // --- 2. 基础功能：资金交易 ---
    bool deposit(int id, double amount);
    bool withdraw(int id, double amount);
    bool transfer(int sourceId, int targetId, double amount);

    // --- 3. 基础功能：日期与利息 ---
    void showDate() const;
    bool addDay(int days);
    bool setDate(int year, int month, int day);

    // --- 4. 多用户管理 (普通指令) ---
    bool switchUser(const std::string& username);
    bool whoAmI() const;

    // --- 5. 多用户管理 (管理员专用指令) ---
    bool createUser(const std::string& username);
    bool deleteUser(const std::string& username);
    bool queryUser(const std::string& username) const;
    bool queryUserList() const;

    // --- 6. 定期存款功能 ---
    bool createFixedDeposit(int id, double amount, int termDays);
    bool withdrawFixedDeposit(int id, int fdId, double amount);
    bool queryFixedDeposits(int id) const;

    // --- 7. 信用账户功能 ---
    bool creditConsume(int id, double amount);
    bool creditCash(int id, double amount);
    bool creditRepay(int id, double amount);
    bool creditBill(int id) const;
    bool setRepayDay(int id, int day);

    // --- 8. 安全系统 ---
    void setReplayMode(bool mode);
    bool isSecurityAdmin() const;
    bool login(const std::string& username, const std::string& password);
    bool logout();
    bool whoLogin() const;
    bool setPassword(const std::string& oldPassword, const std::string& newPassword);
    bool unlockUser(const std::string& username);
    bool applySecurityState(const std::string& username, const std::string& password, int failedCount, bool locked);
    void appendSecurityStateCommands(std::vector<std::string>& commands) const;

    // --- 9. 投资理财功能 ---
    bool createInvestmentProduct(const std::string& name, double annualRate, int termDays);
    bool deleteInvestmentProduct(const std::string& name);
    bool buyInvestment(int id, const std::string& productName, double amount);
    bool redeemInvestment(int id, const std::string& productName, double amount);
    bool queryInvestments(int id) const;

    // --- 10. 共享账户功能 ---
    bool shareAccount(int id, const std::string& username);
    bool unshareAccount(int id, const std::string& username);
    bool querySharedAccounts() const;
    bool queryShareUsers(int id) const;
};

#endif // BANKSYSTEM_H
