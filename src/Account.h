#pragma once
#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <string>
#include "Date.h" // 必须包含日期类来处理开户日期和利息触发 [cite: 75]

class Account {
protected:
    // 使用 protected 确保子类（Savings/Credit）可以直接访问，
    // 同时防止 BankSystem 等外部类直接修改余额 
    int id;               // 账户ID：正整数且全局唯一 [cite: 33]
    std::string name;     // 账户名：不含空白字符的字符串 [cite: 34]
    double balance;       // 当前余额：保留两位小数 
    Date openDate;        // 开户日期 [cite: 26]

public:
    // 构造函数：初始化账户基本信息 [cite: 37]
    Account(int _id, const std::string& _name, double _balance, const Date& _openDate);

    // 虚析构函数：确保通过基类指针删除派生类对象时，能正确调用子类的析构函数
    virtual ~Account() {}

    // ---- 核心业务接口 (接口规范) ----

    // 存款：绝大多数账户存钱逻辑一致，直接在基类实现 [cite: 61]
    virtual bool deposit(double amount);

    // 取款：储蓄和信用账户规则完全不同，设为纯虚函数 [cite: 67, 68]
    virtual bool withdraw(double amount) = 0;

    // 利息结算：触发条件和计算利率不同，设为纯虚函数 [cite: 89, 92, 93]
    // currentDate 用于判断是否到达结算日（每月1日）
    virtual void settleInterest(const Date& currentDate) = 0;

    // 查询：输出格式有差异（信用账户需输出额度），设为纯虚函数 [cite: 52, 53]
    virtual void query() const = 0;

    // ---- 常规工具接口 ----

    int getId() const { return id; }
    std::string getName() const { return name; }
    double getBalance() const { return balance; }

    // 修改账户名 [cite: 45]
    void setName(const std::string& newName) { name = newName; }
};

#endif // ACCOUNT_H