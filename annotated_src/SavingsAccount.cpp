/*
 * 文件：SavingsAccount.cpp
 * 功能：实现储蓄账户的取款、查询、利息结算和定期存款创建/支取/查询。
 * 系统位置：这是 Account 派生类 SavingsAccount 的具体业务实现。
 * 依赖模块：依赖 SavingsAccount.h、Constants.h；使用 iostream/iomanip/cmath 处理输出和金额四舍五入。
 * C++知识点：派生类构造、override 实现、多态、vector 遍历、引用、浮点精度、金额格式化输出。
 */
#include "SavingsAccount.h"
#include "Constants.h"
#include <iostream>
#include <iomanip>
#include <cmath> 

/*
 * 函数：roundMoneyForOutput
 * 作用：把金额按银行显示习惯四舍五入到两位小数。
 * 参数：x 是原始金额。
 * 返回值：处理后的两位小数金额。
 * 状态修改：不修改账户对象。
 * 说明：static 让该函数只在当前 cpp 文件内部可见，避免和其他文件同名函数冲突。
 */
static double roundMoneyForOutput(double x) {
    if (x >= 0) {
        return std::floor(x * 100.0 + 0.5 + Constants::EPS) / 100.0;
    } else {
        return std::ceil(x * 100.0 - 0.5 - Constants::EPS) / 100.0;
    }
}

/*
 * 函数：SavingsAccount::SavingsAccount
 * 作用：创建储蓄账户对象。
 * 参数：_id 账户编号，_name 账户名，_balance 初始余额，_openDate 开户日期。
 * 返回值：构造函数无返回值。
 * 状态修改：初始化基类成员和储蓄账户自己的成员。
 * 调用关系：BankSystem::openAccount 中 type == 'S' 时调用。
 * 答辩解释：先调用 Account 构造公共部分，再初始化储蓄账户自己的利息字段。
 */
SavingsAccount::SavingsAccount(int _id, const std::string& _name, double _balance, const Date& _openDate)
    : Account(_id, _name, _balance, _openDate), accumulatedInterest(0.0), lastUpdateDate(_openDate) {
}

/*
 * 函数：SavingsAccount::withdraw
 * 作用：储蓄账户取款。
 * 参数：amount 取款金额。
 * 返回值：成功返回 true，金额非法或余额不足返回 false。
 * 状态修改：成功时减少 balance。
 * 调用关系：BankSystem::withdraw、BankSystem::transfer 通过 Account* 多态调用它。
 * 答辩解释：储蓄账户不能透支，所以 amount 不能超过当前余额。
 */
bool SavingsAccount::withdraw(double amount) {
    // 输入检查：金额不能为负，且不能超过余额。EPS 用于处理 double 精度误差。
    if (amount < 0 || amount > balance + Constants::EPS) {
        return false;
    }

    // 修改余额：只有检查通过才扣款。
    balance -= amount;
    return true;
}

/*
 * 函数：SavingsAccount::settleInterest
 * 作用：将储蓄账户利息结算到 currentDate。
 * 参数：currentDate 是系统当前日期。
 * 返回值：void。
 * 状态修改：会修改 accumulatedInterest、lastUpdateDate，月末还会修改 balance。
 * 调用关系：BankSystem::triggerGlobalInterestSettlement 通过 Account* 多态调用。
 * 可能失败：无返回失败，但如果日期不前进，while 不执行。
 * 答辩解释：按日累加利息、月末入账，能处理跨月和跨年。
 */
void SavingsAccount::settleInterest(const Date& currentDate) {
    // 从上次计息日期开始逐日推进，避免重复计算已经结算过的日期。
    Date stepDate = lastUpdateDate;
    long double longAcc = accumulatedInterest;

    // 日期推进块：只要 stepDate 早于 currentDate，就继续计算下一天的利息。
    while (stepDate < currentDate) {
        int daysInYear = stepDate.getDaysInCurrentYear();

        // 利息计算块：每日利息 = 当前余额 * 年利率 / 当年天数。
        longAcc += (static_cast<long double>(balance) * static_cast<long double>(Constants::SAVINGS_ANNUAL_RATE)) / daysInYear;

        // 月末判断要在 addDays 前做，因为当前这一天如果是月末，第二天才应入账。
        bool isMonthEnd = stepDate.isEndOfMonth();
        stepDate.addDays(1);

        // 月末入账：累计利息加到余额，之后累计利息清零。
        if (isMonthEnd) {
            balance += static_cast<double>(longAcc);
            longAcc = 0.0L;
        }
    }

    // 保存计息状态：下次从 currentDate 继续算。
    accumulatedInterest = static_cast<double>(longAcc);
    lastUpdateDate = currentDate;
}

/*
 * 函数：SavingsAccount::query
 * 作用：输出储蓄账户信息。
 * 返回值：void，直接输出到 cout。
 * 状态修改：不修改账户状态，所以是 const。
 * 调用关系：BankSystem::queryAccount、queryAllAccounts 等通过 Account* 多态调用。
 * 输出格式：id S name balance，不能改变，否则会破坏测试。
 */
void SavingsAccount::query() const {
    // 金额格式化：先四舍五入，再把非常接近 0 的值当作 0 输出。
    double outBalance = roundMoneyForOutput(balance);
    if (std::abs(outBalance) < Constants::OUTPUT_ZERO_THRESHOLD) outBalance = 0.0;

    // 流输出：fixed + setprecision(2) 保证余额显示两位小数。
    std::cout << id << " S " << name << " "
        << std::fixed << std::setprecision(2) << outBalance << std::endl;
}

// ==========================================
//  定期存款功能实现
// ==========================================

/*
 * 函数：SavingsAccount::getNextFixedDepositId
 * 作用：生成下一笔定期存款编号。
 * 返回值：当前定期列表长度 + 1。
 * 状态修改：不修改对象。
 * 答辩解释：编号不复用，逻辑简单，便于查询和支取指定定期。
 */
int SavingsAccount::getNextFixedDepositId() const {
    return static_cast<int>(fixedDeposits.size()) + 1;
}

/*
 * 函数：SavingsAccount::hasActiveFixedDeposits
 * 作用：判断账户下是否还有未支取完的定期存款。
 * 返回值：存在有效定期返回 true，否则 false。
 * 状态修改：不修改对象。
 * 调用关系：BankSystem::closeAccount 销户前调用，防止有定期时销户。
 */
bool SavingsAccount::hasActiveFixedDeposits() const {
    // vector 遍历：使用 i < size() 防止越界。
    for (size_t i = 0; i < fixedDeposits.size(); ++i) {
        if (fixedDeposits[i].isActive) {
            return true;
        }
    }
    return false;
}

/*
 * 函数：SavingsAccount::createFixedDeposit
 * 作用：创建一笔定期存款，从活期余额中划转本金。
 * 参数：amount 定期本金；termDays 存期天数；currentDate 当前日期。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时减少 balance，并向 fixedDeposits 追加一条记录。
 * 失败条件：金额非正、期限非正、活期余额不足。
 * 调用关系：BankSystem::createFixedDeposit 调用它。
 * 答辩解释：定期存款不新增账户类型，而是作为储蓄账户内部记录。
 */
bool SavingsAccount::createFixedDeposit(double amount, int termDays, const Date& currentDate) {
    // 输入检查：金额和期限必须大于 0。
    if (amount <= 0 || termDays <= 0) return false;
    // 余额检查：不能创建超过活期余额的定期。
    if (amount > balance + Constants::EPS) return false;

    // 修改余额：定期本金从活期余额划出。
    balance -= amount;

    // 构造定期记录：保存本金、开始日期、到期日期、期限、利率和有效状态。
    FixedDeposit fd;
    fd.fdId = getNextFixedDepositId();
    fd.principal = amount;
    fd.startDate = currentDate;
    fd.maturityDate = currentDate;
    fd.maturityDate.addDays(termDays);
    fd.termDays = termDays;
    fd.annualRate = Constants::FIXED_DEPOSIT_ANNUAL_RATE;
    fd.isActive = true;

    // vector 追加记录：push_back 会把 fd 复制进列表。
    fixedDeposits.push_back(fd);
    return true;
}

/*
 * 函数：SavingsAccount::withdrawFixedDeposit
 * 作用：支取指定定期存款，可以部分支取，也可以全部支取。
 * 参数：fdId 定期编号；amount 支取本金金额；currentDate 当前日期。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时增加活期 balance，减少定期 principal，必要时把 isActive 设为 false。
 * 失败条件：金额非正、找不到有效定期、支取金额超过本金。
 * 调用关系：BankSystem::withdrawFixedDeposit 调用它。
 * 答辩解释：到期用定期利率，提前用活期利率，利息和本金一起回到活期余额。
 */
bool SavingsAccount::withdrawFixedDeposit(int fdId, double amount, const Date& currentDate) {
    // 输入检查：支取金额必须大于 0。
    if (amount <= 0) return false;

    // 查找定期：遍历 vector，找到编号相同且仍有效的记录。
    for (size_t i = 0; i < fixedDeposits.size(); ++i) {
        if (fixedDeposits[i].fdId == fdId && fixedDeposits[i].isActive) {
            // 引用类型：fd 是 fixedDeposits[i] 的别名，修改 fd 就是修改 vector 中的元素。
            FixedDeposit& fd = fixedDeposits[i];
            if (amount > fd.principal + Constants::EPS) return false;

            double interest = 0.0;
            double principal = amount;

            // 如果支取后剩余本金非常小，就按全部支取处理，避免浮点误差留下极小余额。
            if (fd.principal - amount <= Constants::EPS) {
                principal = fd.principal;
            }

            // 判断是否到期：!(currentDate < maturityDate) 等价于 currentDate >= maturityDate。
            if (!(currentDate < fd.maturityDate)) {
                // 到期支取：按定期利率 × 存期 / 365 计算本次支取金额的利息。
                interest = principal * fd.annualRate * fd.termDays / static_cast<double>(Constants::DAYS_PER_YEAR);
            }
            else {
                // 提前支取：按活期利率 × 已存天数 / 365 计算本次支取金额的利息。
                int daysHeld = fd.startDate.getDistance(currentDate);
                interest = principal * Constants::SAVINGS_ANNUAL_RATE * daysHeld / static_cast<double>(Constants::DAYS_PER_YEAR);
            }

            // 修改余额：本金和利息回到活期余额。
            balance += principal + interest;
            // 修改定期本金：支持部分支取。
            fd.principal -= principal;
            if (fd.principal <= Constants::EPS) {
                fd.principal = 0.0;
                fd.isActive = false;
            }
            return true;
        }
    }
    return false;
}

/*
 * 函数：SavingsAccount::queryFixedDeposits
 * 作用：输出账户下所有有效定期存款。
 * 返回值：有有效定期返回 true，否则 false。
 * 状态修改：不修改账户状态。
 * 输出格式：fdId principal startDate maturityDate annualRate。
 * 注意：输出格式不能改变，否则自动测试可能失败。
 */
bool SavingsAccount::queryFixedDeposits() const {
    bool hasActive = false;
    for (size_t i = 0; i < fixedDeposits.size(); ++i) {
        if (fixedDeposits[i].isActive) {
            hasActive = true;
            const FixedDeposit& fd = fixedDeposits[i];
            std::cout << fd.fdId << " "
                << std::fixed << std::setprecision(2) << fd.principal << " "
                << fd.startDate.getYear() << " " << fd.startDate.getMonth() << " " << fd.startDate.getDay() << " "
                << fd.maturityDate.getYear() << " " << fd.maturityDate.getMonth() << " " << fd.maturityDate.getDay() << " "
                << std::fixed << std::setprecision(4) << fd.annualRate << std::endl;
        }
    }
    return hasActive;
}
