#pragma once
#ifndef SAVINGS_ACCOUNT_H
#define SAVINGS_ACCOUNT_H

#include "Account.h" // 必须包含父类的头文件

// “class SavingsAccount : public Account” 
// 这句话的意思是：储蓄账户是继承自 Account 的，它自动拥有了 id, name, balance 这些属性
class SavingsAccount : public Account {
private:
    // 储蓄账户专属的成员变量（处理大作业最核心的利息逻辑）
    double accumulatedInterest; // 累计的未入账利息
    Date lastUpdateDate;        // 上次更新余额/利息的日期

public:
    // 构造函数
    SavingsAccount(int _id, const std::string& _name, double _balance, const Date& _openDate);

    // ==========================================
    //  兑现父类的“纯虚函数”承诺 (Override 重写)
    // ==========================================

    // 取款逻辑：储蓄账户不能透支
    bool withdraw(double amount) override;

    // 利息结算：按日计息，按月复利
    void settleInterest(const Date& currentDate) override;

    // 查询信息：按特定格式输出 "ID S 姓名 余额"
    void query() const override;
};

#endif // SAVINGS_ACCOUNT_H