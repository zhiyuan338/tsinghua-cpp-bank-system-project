/*
 * 文件：Account.h
 * 功能：声明账户抽象基类 Account，保存储蓄账户和信用账户共有的数据与接口。
 * 系统位置：Account 是账户体系的父类，SavingsAccount 和 CreditAccount 都继承它。
 * 依赖模块：依赖 <string> 保存账户名，依赖 Date.h 保存开户日期。
 * C++知识点：抽象类、继承、多态、virtual、纯虚函数、protected 数据保护、getter/setter。
 */
#pragma once
#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <string>
#include "Date.h" // 必须包含日期类来处理开户日期和利息触发 [cite: 75]

/*
 * 类 Account：
 * 现实对象：银行系统中“账户”的共同抽象概念。
 * 为什么需要：储蓄账户和信用账户都有 ID、姓名、余额、开户日期，把共同部分抽出可减少重复代码。
 * 关系：SavingsAccount 和 CreditAccount public 继承 Account；User 使用 Account* 保存不同类型账户。
 * 知识点：纯虚函数使 Account 成为抽象类；虚函数支持通过 Account* 调用派生类版本，实现多态。
 */
class Account {
protected:
    // protected：外部类不能直接修改，但子类可以访问。这样既保护余额，又方便派生类实现取款和计息。
    // int 类型保存账户ID：正整数且全局唯一，生命周期跟随 Account 对象。
    int id;               // 账户ID：正整数且全局唯一 [cite: 33]
    // std::string 保存账户名：文本长度不固定，适合用 string。protected 让子类 query 时可直接输出。
    std::string name;     // 账户名：不含空白字符的字符串 [cite: 34]
    // double 保存余额：金额有小数。这里不能 public，否则外部可以绕过存取款规则直接改余额。
    double balance;       // 当前余额：保留两位小数 
    // Date 对象保存开户日期：用于账户生命周期和利息逻辑。
    Date openDate;        // 开户日期 [cite: 26]

public:
    /*
     * 构造函数声明：初始化账户基本信息。
     * 参数：_id 账户ID，_name 账户名，_balance 初始余额，_openDate 开户日期。
     * 状态修改：构造新对象时给成员变量赋初值。
     */
    Account(int _id, const std::string& _name, double _balance, const Date& _openDate);

    /*
     * 虚析构函数：确保通过 Account* 删除 SavingsAccount 或 CreditAccount 时析构流程正确。
     * 答辩重点：只要类中有虚函数并且可能通过基类指针删除对象，就应该使用 virtual 析构函数。
     */
    virtual ~Account() {}

    // ---- 核心业务接口 (接口规范) ----

    /*
     * 存款函数声明。
     * 参数：amount 存入金额。
     * 返回值：true 表示成功，false 表示金额非法。
     * 函数复用：储蓄账户和信用账户存钱逻辑一致，所以放在基类实现。
     */
    virtual bool deposit(double amount);

    /*
     * 取款纯虚函数。
     * 参数：amount 取款金额。
     * 返回值：true/false 表示成功失败。
     * 为什么纯虚：储蓄账户不能透支，信用账户可以在额度内透支，所以父类无法写统一规则。
     */
    virtual bool withdraw(double amount) = 0;

    /*
     * 利息结算纯虚函数。
     * 参数：currentDate 当前系统日期。
     * 多态：BankSystem 遍历 Account* 时调用该函数，实际执行储蓄或信用账户自己的计息规则。
     */
    virtual void settleInterest(const Date& currentDate) = 0;

    /*
     * 查询纯虚函数。
     * 储蓄账户输出 ID S name balance；信用账户还要输出 creditLimit，所以交给子类实现。
     */
    virtual void query() const = 0;

    // ---- 常规工具接口 ----

    // const 成员函数：只读取 ID，不修改对象状态。
    int getId() const { return id; }
    // 返回账户名。这里返回 string 的拷贝，外部改返回值不会影响内部 name。
    std::string getName() const { return name; }
    // 返回余额。销户和定期创建等功能会通过它做检查。
    double getBalance() const { return balance; }

    // setter：提供受控入口修改账户名，而不是把 name 设为 public。
    void setName(const std::string& newName) { name = newName; }
};

#endif // ACCOUNT_H
