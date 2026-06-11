/*
 * 文件：SavingsAccount.h
 * 功能：声明储蓄账户类 SavingsAccount，以及储蓄账户内部使用的定期存款结构 FixedDeposit。
 * 系统位置：这是 Account 账户体系中的一个派生类，负责储蓄账户取款、查询、利息和定期存款。
 * 依赖模块：依赖 Account.h 获得基类接口；依赖 Constants.h 获得利率和初始日期；依赖 <vector> 保存多笔定期。
 * C++知识点：继承、函数重写 override、组合、vector、封装、private 成员、结构体。
 */
#pragma once
#ifndef SAVINGS_ACCOUNT_H
#define SAVINGS_ACCOUNT_H

#include "Account.h" // 必须包含父类的头文件
#include "Constants.h"
#include <vector>

/*
 * 结构体 FixedDeposit：
 * 现实对象：一笔定期存款记录，类似银行中的一张定期存单。
 * 为什么需要：一个储蓄账户可以有多笔定期，每笔定期有自己的本金、起始日、到期日和利率。
 * 关系：SavingsAccount 通过 vector<FixedDeposit> 组合保存多个 FixedDeposit。
 * 知识点：struct 默认 public，适合保存一组简单数据；Date 对象作为成员体现组合关系。
 */
// 定期存款结构体：在储蓄账户内存放
struct FixedDeposit {
    // int 类型：保存定期编号。生命周期跟随 FixedDeposit 记录，作用域是这个结构体对象。
    int fdId;               // 定期编号，从 1 开始
    // double 类型：保存剩余本金，因为金额可能有小数。
    double principal;       // 本金
    // Date 类型：保存定期开始日期。
    Date startDate;         // 起始日期
    // Date 类型：保存到期日期，由 startDate 加 termDays 得到。
    Date maturityDate;      // 到期日期
    // int 类型：保存存期天数，定期利息按它计算。
    int termDays;           // 存期（天）
    // double 类型：保存年利率。每笔定期创建时记录当时利率，便于以后计算。
    double annualRate;      // 年利率
    // bool 类型：标记这笔定期是否仍有效。支取完后置为 false，但记录仍保留在 vector 中。
    bool isActive;          // 是否有效（支取后置为 false）

    /*
     * 构造函数：给结构体所有成员设置默认值。
     * 状态修改：初始化本结构体对象。
     * 答辩解释：默认构造可以避免成员变量未初始化造成随机值。
     */
    FixedDeposit() : fdId(0), principal(0.0),
        startDate(Constants::INIT_YEAR, Constants::INIT_MONTH, Constants::INIT_DAY),
        maturityDate(Constants::INIT_YEAR, Constants::INIT_MONTH, Constants::INIT_DAY),
        termDays(0), annualRate(0.0), isActive(false) {}
};

/*
 * 类 SavingsAccount：
 * 现实对象：银行储蓄账户，也可以理解为普通借记卡账户。
 * 为什么需要：储蓄账户不能透支，计息规则和信用账户不同，并且定期存款功能挂在储蓄账户下。
 * 关系：public 继承 Account，复用 id/name/balance/openDate 和 deposit，同时重写 withdraw/query/settleInterest。
 * 知识点：继承、override、多态、private 数据保护、vector 组合保存多笔定期。
 */
// "class SavingsAccount : public Account" 
// 这句话的意思是：储蓄账户是继承自 Account 的，它自动拥有了 id, name, balance 这些属性
class SavingsAccount : public Account {
private:
    // private：这些数据只属于储蓄账户内部，BankSystem 不能直接改，只能通过成员函数操作。
    // double 类型：保存还没入账的利息，月末再加到 balance。
    double accumulatedInterest; // 累计的未入账利息
    // Date 类型：记录上次计息到哪一天，避免重复计息。
    Date lastUpdateDate;        // 上次更新余额/利息的日期

    // vector 类型：保存多笔定期存款。vector 大小可变，适合存放数量不固定的记录。
    std::vector<FixedDeposit> fixedDeposits;

    /*
     * 私有辅助函数：获取下一笔定期编号。
     * 返回值：下一个 fdId。
     * 为什么 private：编号生成是内部细节，外部不应该直接调用。
     */
    int getNextFixedDepositId() const;

public:
    /*
     * 构造函数：创建储蓄账户。
     * 参数：账户 ID、账户名、初始余额、开户日期。
     * 调用关系：BankSystem::openAccount 在 type 为 'S' 时 new SavingsAccount。
     */
    SavingsAccount(int _id, const std::string& _name, double _balance, const Date& _openDate);

    // ==========================================
    //  兑现父类的"纯虚函数"承诺 (Override 重写)
    // ==========================================

    /*
     * 取款函数：储蓄账户不能透支。
     * override 表示重写 Account 中的虚函数，支持多态调用。
     */
    bool withdraw(double amount) override;

    /*
     * 利息结算：按日计息，月末入账。
     * BankSystem 日期变化时会通过 Account* 多态调用它。
     */
    void settleInterest(const Date& currentDate) override;

    /*
     * 查询信息：输出 "ID S 姓名 余额"。
     * const 表示查询不修改账户状态。
     */
    void query() const override;

    // ==========================================
    //  定期存款功能
    // ==========================================

    /*
     * 创建定期存款：从活期余额划转到定期列表。
     * 返回值：true 成功，false 表示金额、期限或余额不满足要求。
     */
    bool createFixedDeposit(double amount, int termDays, const Date& currentDate);

    /*
     * 支取定期存款：可以到期支取，也可以提前支取。
     * 参数：fdId 定期编号，amount 支取本金金额，currentDate 当前日期。
     */
    bool withdrawFixedDeposit(int fdId, double amount, const Date& currentDate);

    /*
     * 查询所有有效定期存款。
     * 返回值：是否存在并输出了有效定期。
     */
    bool queryFixedDeposits() const;

    /*
     * 判断是否存在有效定期存款。
     * 用途：销户时，如果还有有效定期，就不能关闭账户。
     */
    bool hasActiveFixedDeposits() const;
};

#endif // SAVINGS_ACCOUNT_H
