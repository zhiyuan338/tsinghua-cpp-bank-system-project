#pragma once
#ifndef CREDIT_ACCOUNT_H
#define CREDIT_ACCOUNT_H

#include "Account.h"

class CreditAccount : public Account {
private:
    double creditLimit;          // 信用额度 [cite: 40]
    double accumulatedInterest;  // 累计未入账利息
    Date lastUpdateDate;         // 上次更新日期

public:
    // 构造函数：初始余额固定为 0 [cite: 40]
    CreditAccount(int _id, const std::string& _name, double _limit, const Date& _openDate);

    // 重写取款：允许在信用额度内透支 
    bool withdraw(double amount) override;

    // 重写利息结算：区分正负余额计息 
    void settleInterest(const Date& currentDate) override;

    // 重写查询：输出格式包含信用额度 [cite: 53]
    void query() const override;

    // 专属接口：修改信用额度 
    bool setCreditLimit(double newLimit);
};

#endif // CREDIT_ACCOUNT_H