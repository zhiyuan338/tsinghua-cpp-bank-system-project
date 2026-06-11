/*
 * 文件：CreditAccount.h
 * 功能：声明信用账户类 CreditAccount，以及真实信用计息所需的负债记录结构 DebtRecord。
 * 系统位置：这是 Account 账户体系中的另一个派生类，负责信用额度、透支、消费、取现、还款、账单和信用利息。
 * 依赖模块：依赖 Account.h 获得基类接口；依赖 Constants.h 获得利率和默认还款日；依赖 vector 保存多笔负债。
 * C++知识点：继承、函数重写、多态、vector、结构体、封装、private 辅助函数。
 */
#pragma once
#ifndef CREDIT_ACCOUNT_H
#define CREDIT_ACCOUNT_H

#include "Account.h"
#include "Constants.h"
#include <vector>

/*
 * 结构体 DebtRecord：
 * 现实对象：信用账户中一笔消费或取现形成的未还负债。
 * 为什么需要：真实信用计息必须知道每笔负债的类型、发生日期、剩余未还金额。
 * 关系：CreditAccount 通过 vector<DebtRecord> 保存所有负债记录。
 * 知识点：结构体、组合、Date 对象成员、bool 状态标记。
 */
// 信用负债记录
struct DebtRecord {
    // int 类型：负债记录编号，便于账单查询。
    int recordId;           // 记录编号
    // char 类型：一个字符即可区分类型，'C' 表示消费，'W' 表示取现。
    char type;              // 'C' 消费, 'W' 取现
    // double 类型：原始负债金额。
    double principal;       // 原始金额
    // double 类型：剩余未还本金。还款时逐步减少。
    double remaining;       // 剩余未还金额
    // Date 类型：记录消费或取现发生日期，用于判断免息期和计息起点。
    Date occurDate;         // 发生日期
    // bool 类型：标记这笔负债是否已经还清。
    bool isSettled;         // 是否已结清

    /*
     * 默认构造函数：给所有成员设置安全默认值。
     * 状态修改：初始化 DebtRecord 对象。
     * 答辩解释：避免未初始化的随机金额或随机日期影响账单。
     */
    DebtRecord() : recordId(0), type('C'), principal(0.0), remaining(0.0),
        occurDate(Constants::INIT_YEAR, Constants::INIT_MONTH, Constants::INIT_DAY),
        isSettled(false) {}
};

/*
 * 类 CreditAccount：
 * 现实对象：银行信用卡账户。
 * 为什么需要：信用账户可以在信用额度内透支，并且消费、取现、还款的规则和储蓄账户完全不同。
 * 关系：public 继承 Account；BankSystem 用 dynamic_cast 判断账户是否是 CreditAccount，再调用信用扩展接口。
 * 知识点：继承、多态、封装、private 数据保护、vector 组合、信用业务建模。
 */
class CreditAccount : public Account {
private:
    // private：信用账户内部数据只能通过成员函数维护，避免外部随意修改额度或账单。
    // double 类型：信用额度，表示最多能透支多少。
    double creditLimit;          // 信用额度
    // double 类型：累计未入账利息，用于保留原有按月结息逻辑。
    double accumulatedInterest;  // 累计未入账利息（用于正余额的年利率结算）
    // Date 类型：普通余额利息上次更新日期。
    Date lastUpdateDate;         // 上次更新日期

    // --- 真实信用计息 ---
    // vector 类型：保存多笔消费/取现负债，数量不固定。
    std::vector<DebtRecord> debts;   // 负债记录列表
    // int 类型：还款日，只允许 1-28，避免无效日期。
    int repayDay;                    // 每月免息还款日 (1-28)
    // Date 类型：负债利息上次计算日期，和普通余额利息分开管理。
    Date lastInterestDate;           // 上次计算负债利息的日期

    /*
     * 私有辅助函数：获取下一条负债编号。
     * 为什么 private：编号生成是 CreditAccount 内部细节。
     */
    int getNextDebtId() const;

    /*
     * 私有辅助函数：判断某笔负债在某日期是否已经过免息期。
     * 参数：debt 负债记录，currentDate 当前日期。
     * 返回值：true 表示应该开始计息。
     */
    bool isPastGracePeriod(const DebtRecord& debt, const Date& currentDate) const;

public:
    /*
     * 构造函数：创建信用账户。
     * 参数：_id 账户 ID，_name 账户名，_limit 信用额度，_openDate 开户日期。
     * 注意：信用账户初始余额固定为 0，OPEN 命令中的金额参数在这里作为信用额度。
     */
    CreditAccount(int _id, const std::string& _name, double _limit, const Date& _openDate);

    /*
     * 重写取款：允许在信用额度内透支。
     * 多态：通过 Account* 调用 withdraw 时，如果真实对象是 CreditAccount，会执行这个版本。
     */
    bool withdraw(double amount) override;

    /*
     * 重写利息结算：区分正余额计息、旧透支逻辑和真实负债计息。
     */
    void settleInterest(const Date& currentDate) override;

    /*
     * 重写查询：信用账户输出格式比储蓄账户多一个信用额度。
     */
    void query() const override;

    /*
     * 专属接口：修改信用额度。
     * 只有 CreditAccount 有额度，所以 BankSystem 需要 dynamic_cast 后才能调用。
     */
    bool setCreditLimit(double newLimit);

    // --- 真实信用功能 ---
    // 消费：记录类型 C 的负债，消费支持免息期。
    bool consume(double amount, const Date& currentDate);
    // 取现：记录类型 W 的负债，取现次日起计息。
    bool cashWithdraw(double amount, const Date& currentDate);
    // 还款：增加余额，并按顺序偿还负债本金。
    bool repay(double amount);
    // 查询账单：输出所有负债记录。
    bool getBills() const;
    // 设置还款日：只允许 1-28。
    bool setRepayDay(int day);
};

#endif // CREDIT_ACCOUNT_H
