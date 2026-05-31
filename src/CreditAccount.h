#pragma once
#ifndef CREDIT_ACCOUNT_H
#define CREDIT_ACCOUNT_H

#include "Account.h"
#include "Constants.h"
#include <vector>

// 信用负债记录
struct DebtRecord {
    int recordId;           // 记录编号
    char type;              // 'C' 消费, 'W' 取现
    double principal;       // 原始金额
    double remaining;       // 剩余未还金额
    Date occurDate;         // 发生日期
    bool isSettled;         // 是否已结清

    DebtRecord() : recordId(0), type('C'), principal(0.0), remaining(0.0),
        occurDate(Constants::INIT_YEAR, Constants::INIT_MONTH, Constants::INIT_DAY),
        isSettled(false) {}
};

class CreditAccount : public Account {
private:
    double creditLimit;          // 信用额度
    double accumulatedInterest;  // 累计未入账利息（用于正余额的年利率结算）
    Date lastUpdateDate;         // 上次更新日期

    // --- 真实信用计息 ---
    std::vector<DebtRecord> debts;   // 负债记录列表
    int repayDay;                    // 每月免息还款日 (1-28)
    Date lastInterestDate;           // 上次计算负债利息的日期

    int getNextDebtId() const;
    bool isPastGracePeriod(const DebtRecord& debt, const Date& currentDate) const;

public:
    // 构造函数：初始余额固定为 0
    CreditAccount(int _id, const std::string& _name, double _limit, const Date& _openDate);

    // 重写取款：允许在信用额度内透支 
    bool withdraw(double amount) override;

    // 重写利息结算：区分正负余额计息 + 负债计息
    void settleInterest(const Date& currentDate) override;

    // 重写查询：输出格式包含信用额度
    void query() const override;

    // 专属接口：修改信用额度 
    bool setCreditLimit(double newLimit);

    // --- 真实信用功能 ---
    bool consume(double amount, const Date& currentDate);
    bool cashWithdraw(double amount, const Date& currentDate);
    bool repay(double amount);
    bool getBills() const;
    bool setRepayDay(int day);
};

#endif // CREDIT_ACCOUNT_H