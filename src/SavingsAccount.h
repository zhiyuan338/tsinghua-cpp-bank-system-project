#pragma once
#ifndef SAVINGS_ACCOUNT_H
#define SAVINGS_ACCOUNT_H

#include "Account.h" // 必须包含父类的头文件
#include "Constants.h"
#include <vector>

// 定期存款结构体：在储蓄账户内存放
struct FixedDeposit {
    int fdId;               // 定期编号，从 1 开始
    double principal;       // 本金
    Date startDate;         // 起始日期
    Date maturityDate;      // 到期日期
    int termDays;           // 存期（天）
    double annualRate;      // 年利率
    bool isActive;          // 是否有效（支取后置为 false）

    FixedDeposit() : fdId(0), principal(0.0),
        startDate(Constants::INIT_YEAR, Constants::INIT_MONTH, Constants::INIT_DAY),
        maturityDate(Constants::INIT_YEAR, Constants::INIT_MONTH, Constants::INIT_DAY),
        termDays(0), annualRate(0.0), isActive(false) {}
};

// "class SavingsAccount : public Account" 
// 这句话的意思是：储蓄账户是继承自 Account 的，它自动拥有了 id, name, balance 这些属性
class SavingsAccount : public Account {
private:
    // 储蓄账户专属的成员变量（处理大作业最核心的利息逻辑）
    double accumulatedInterest; // 累计的未入账利息
    Date lastUpdateDate;        // 上次更新余额/利息的日期

    // 定期存款列表
    std::vector<FixedDeposit> fixedDeposits;

    // 获取下一个可用定期编号
    int getNextFixedDepositId() const;

public:
    // 构造函数
    SavingsAccount(int _id, const std::string& _name, double _balance, const Date& _openDate);

    // ==========================================
    //  兑现父类的"纯虚函数"承诺 (Override 重写)
    // ==========================================

    // 取款逻辑：储蓄账户不能透支
    bool withdraw(double amount) override;

    // 利息结算：按日计息，按月复利
    void settleInterest(const Date& currentDate) override;

    // 查询信息：按特定格式输出 "ID S 姓名 余额"
    void query() const override;

    // ==========================================
    //  定期存款功能
    // ==========================================

    // 创建定期存款（从活期余额中划转）
    bool createFixedDeposit(double amount, int termDays, const Date& currentDate);

    // 按指定金额支取定期存款（到期或提前）
    bool withdrawFixedDeposit(int fdId, double amount, const Date& currentDate);

    // 查询所有有效定期存款
    bool queryFixedDeposits() const;

    // 判断是否存在有效定期存款
    bool hasActiveFixedDeposits() const;
};

#endif // SAVINGS_ACCOUNT_H
