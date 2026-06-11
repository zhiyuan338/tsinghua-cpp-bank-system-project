/*
 * 文件：CreditAccount.cpp
 * 功能：实现信用账户的取款、查询、额度修改、真实信用消费/取现/还款/账单和利息结算。
 * 系统位置：这是 Account 派生类 CreditAccount 的具体业务实现。
 * 依赖模块：依赖 CreditAccount.h、Constants.h；使用 iostream/iomanip/cmath 处理输出和金额格式化。
 * C++知识点：继承实现、virtual 多态、vector 遍历、引用、浮点精度、Date 比较、金额格式化。
 */
#include "CreditAccount.h"
#include "Constants.h"
#include <iostream>
#include <iomanip>
#include <cmath> 

/*
 * 函数：roundMoneyForOutput
 * 作用：把金额四舍五入到两位小数，保证输出稳定。
 * 参数：x 原始金额。
 * 返回值：处理后的金额。
 * 状态修改：不修改对象。
 * 注意：static 限制函数只在当前 cpp 文件可见。
 */
static double roundMoneyForOutput(double x) {
    if (x >= 0) {
        return std::floor(x * 100.0 + 0.5 + Constants::EPS) / 100.0;
    } else {
        return std::ceil(x * 100.0 - 0.5 - Constants::EPS) / 100.0;
    }
}

/*
 * 函数：CreditAccount::CreditAccount
 * 作用：创建信用账户。
 * 参数：_id 账户 ID，_name 账户名，_limit 信用额度，_openDate 开户日期。
 * 返回值：构造函数无返回值。
 * 状态修改：初始化账户余额、额度、利息日期、默认还款日。
 * 调用关系：BankSystem::openAccount 在 type == 'C' 时调用。
 * 答辩解释：信用账户的 OPEN 金额表示额度，所以基类 balance 初始化为 0。
 */
CreditAccount::CreditAccount(int _id, const std::string& _name, double _limit, const Date& _openDate)
    : Account(_id, _name, 0.0, _openDate), creditLimit(_limit),
      accumulatedInterest(0.0), lastUpdateDate(_openDate),
      repayDay(Constants::DEFAULT_REPAY_DAY), lastInterestDate(_openDate) {
}

/*
 * 函数：CreditAccount::withdraw
 * 作用：信用账户基础取款，允许在信用额度内透支。
 * 参数：amount 取款金额。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时减少 balance。
 * 调用关系：BankSystem::withdraw 和 BankSystem::transfer 可通过 Account* 多态调用。
 * 注意：这里是基础 WITHDRAW 逻辑，不会创建 DebtRecord；真实取现扩展请看 cashWithdraw。
 */
bool CreditAccount::withdraw(double amount) {
    // 输入检查：金额不能为负，且不能超过余额加信用额度。
    if (amount < 0 || amount > (balance + creditLimit + Constants::EPS)) {
        return false;
    }

    // 修改余额：信用账户余额可以变成负数，表示透支。
    balance -= amount;
    return true;
}

/*
 * 函数：CreditAccount::setCreditLimit
 * 作用：修改信用额度。
 * 参数：newLimit 新额度。
 * 返回值：额度合法返回 true，负数返回 false。
 * 状态修改：成功时修改 creditLimit。
 * 调用关系：BankSystem::modifyCredit 调用它。
 */
bool CreditAccount::setCreditLimit(double newLimit) {
    if (newLimit < 0) return false;
    creditLimit = newLimit;
    return true;
}

/*
 * 函数：CreditAccount::settleInterest
 * 作用：结算信用账户到 currentDate 的利息。
 * 参数：currentDate 当前系统日期。
 * 返回值：void。
 * 状态修改：可能修改 balance、accumulatedInterest、lastUpdateDate、lastInterestDate。
 * 调用关系：BankSystem::triggerGlobalInterestSettlement 通过 Account* 多态调用。
 * 答辩解释：信用账户既保留正余额利息，也对消费/取现负债按免息规则逐日计息。
 */
void CreditAccount::settleInterest(const Date& currentDate) {
    // --- 正余额年利率结算 (原有逻辑保留) ---
    Date stepDate = lastUpdateDate;
    long double longAcc = accumulatedInterest;

    // 普通利息逐日推进：从上次更新日期算到当前日期。
    while (stepDate < currentDate) {
        int daysInYear = stepDate.getDaysInCurrentYear();

        // 正余额时按信用账户年利率计息。
        if (balance >= 0) {
            longAcc += (static_cast<long double>(balance) * static_cast<long double>(Constants::CREDIT_ANNUAL_RATE)) / daysInYear;
        } else if (debts.empty()) {
            // 这里需要注意：如果没有真实负债记录但余额为负，则使用旧的日透支利率逻辑。
            longAcc += static_cast<long double>(balance) * Constants::CREDIT_DAILY_OVERDRAFT_RATE;
        }

        bool isMonthEnd = stepDate.isEndOfMonth();
        stepDate.addDays(1);

        // 月末入账：累计利息加入余额。
        if (isMonthEnd) {
            balance += static_cast<double>(longAcc);
            longAcc = 0.0L;
        }
    }

    accumulatedInterest = static_cast<double>(longAcc);
    lastUpdateDate = currentDate;

    // --- 负债日利率结算 (新增逻辑) ---
    Date debtStep = lastInterestDate;

    // 负债利息逐日推进：逐日检查每笔负债是否过免息期。
    while (debtStep < currentDate) {
        double debtDailyInterest = 0.0;
        for (size_t i = 0; i < debts.size(); ++i) {
            if (debts[i].isSettled) continue;
            if (debts[i].remaining <= Constants::EPS) continue;

            // 多笔负债逐笔判断：消费和取现的计息起点不同，由 isPastGracePeriod 负责。
            if (isPastGracePeriod(debts[i], debtStep)) {
                debtDailyInterest += debts[i].remaining * Constants::CREDIT_DAILY_OVERDRAFT_RATE;
            }
        }

        // 利息体现为账户余额减少。这里需要注意：DebtRecord::remaining 记录的是本金，不包含利息。
        balance -= debtDailyInterest;
        debtStep.addDays(1);
    }

    lastInterestDate = currentDate;
}

/*
 * 函数：CreditAccount::query
 * 作用：输出信用账户信息。
 * 返回值：void，直接输出到 cout。
 * 状态修改：不修改账户状态，所以是 const。
 * 输出格式：id C name balance creditLimit。
 */
void CreditAccount::query() const {
    double outBalance = roundMoneyForOutput(balance);
    double outLimit = roundMoneyForOutput(creditLimit);

    if (std::abs(outBalance) < Constants::OUTPUT_ZERO_THRESHOLD) outBalance = 0.0;

    std::cout << id << " C " << name << " "
        << std::fixed << std::setprecision(2) << outBalance << " "
        << std::fixed << std::setprecision(2) << outLimit << std::endl;
}

// ==========================================
//  真实信用计息功能
// ==========================================

/*
 * 函数：CreditAccount::getNextDebtId
 * 作用：生成下一条信用负债编号。
 * 返回值：当前负债数量 + 1。
 * 状态修改：不修改对象。
 */
int CreditAccount::getNextDebtId() const {
    return static_cast<int>(debts.size()) + 1;
}

/*
 * 函数：CreditAccount::isPastGracePeriod
 * 作用：判断某笔负债在 currentDate 是否已经过了免息期，是否应该计息。
 * 参数：debt 负债记录；currentDate 当前检查日期。
 * 返回值：true 表示应该计息，false 表示仍在免息期内。
 * 状态修改：不修改对象。
 * 答辩解释：消费和取现规则不同，所以单独写一个函数统一判断。
 */
bool CreditAccount::isPastGracePeriod(const DebtRecord& debt, const Date& currentDate) const {
    int occurYear = debt.occurDate.getYear();
    int occurMonth = debt.occurDate.getMonth();

    if (debt.type == 'W') {
        // 取现：当天免息，次日开始计息。
        return !(currentDate < debt.occurDate) && debt.occurDate.getDistance(currentDate) >= 1;
    }

    // 消费：免息至 occurMonth 的下一个月的还款日。
    int graceMonth = occurMonth + 1;
    int graceYear = occurYear;
    if (graceMonth > 12) {
        graceMonth = 1;
        graceYear++;
    }

    // 还款日限制为 1-28，所以这里构造 Date 不会遇到 2 月 30 日这种非法日期。
    Date graceEnd(graceYear, graceMonth, repayDay);

    // currentDate >= graceEnd 即已过免息期。
    return !(currentDate < graceEnd);
}

/*
 * 函数：CreditAccount::consume
 * 作用：记录信用消费。
 * 参数：amount 消费金额；currentDate 消费日期。
 * 返回值：成功 true，失败 false。
 * 状态修改：减少 balance，并向 debts 追加一条类型为 C 的负债。
 * 失败条件：金额非正、超过可用额度。
 * 调用关系：BankSystem::creditConsume 调用它。
 */
bool CreditAccount::consume(double amount, const Date& currentDate) {
    // 输入和额度检查。
    if (amount <= 0) return false;
    if (amount > balance + creditLimit + Constants::EPS) return false;

    // 修改余额：消费使账户余额减少。
    balance -= amount;

    // 创建负债记录：类型 C 表示消费。
    DebtRecord dr;
    dr.recordId = getNextDebtId();
    dr.type = 'C';
    dr.principal = amount;
    dr.remaining = amount;
    dr.occurDate = currentDate;
    dr.isSettled = false;

    debts.push_back(dr);
    return true;
}

/*
 * 函数：CreditAccount::cashWithdraw
 * 作用：记录信用取现。
 * 参数：amount 取现金额；currentDate 取现日期。
 * 返回值：成功 true，失败 false。
 * 状态修改：减少 balance，并向 debts 追加一条类型为 W 的负债。
 * 失败条件：金额非正、超过可用额度。
 * 调用关系：BankSystem::creditCash 调用它。
 */
bool CreditAccount::cashWithdraw(double amount, const Date& currentDate) {
    if (amount <= 0) return false;
    if (amount > balance + creditLimit + Constants::EPS) return false;

    balance -= amount;

    // 类型 W 表示取现，后续 isPastGracePeriod 会按“次日起计息”处理。
    DebtRecord dr;
    dr.recordId = getNextDebtId();
    dr.type = 'W';
    dr.principal = amount;
    dr.remaining = amount;
    dr.occurDate = currentDate;
    dr.isSettled = false;

    debts.push_back(dr);
    return true;
}

/*
 * 函数：CreditAccount::repay
 * 作用：信用账户还款。
 * 参数：amount 还款金额。
 * 返回值：成功 true，失败 false。
 * 状态修改：先增加 balance，再按顺序减少未结清负债的 remaining。
 * 失败条件：金额非正。
 * 答辩解释：先发生的负债先还，逻辑简单，类似 FIFO。
 */
bool CreditAccount::repay(double amount) {
    if (amount <= 0) return false;

    // 复用父类存款逻辑：还款本质上先让账户余额增加。
    deposit(amount);

    // 按时间顺序偿还负债 (FIFO: 先发生的先还)。
    double toRepay = amount;
    for (size_t i = 0; i < debts.size(); ++i) {
        if (debts[i].isSettled) continue;
        if (toRepay <= Constants::EPS) break;

        if (toRepay >= debts[i].remaining - Constants::EPS) {
            // 当前还款足够还清这笔负债。
            toRepay -= debts[i].remaining;
            debts[i].remaining = 0.0;
            debts[i].isSettled = true;
        }
        else {
            // 当前还款只能部分偿还这笔负债。
            debts[i].remaining -= toRepay;
            toRepay = 0.0;
            break;
        }
    }

    return true;
}

/*
 * 函数：CreditAccount::getBills
 * 作用：输出信用账户所有负债记录。
 * 返回值：有记录返回 true，无记录返回 false。
 * 状态修改：不修改对象，所以是 const。
 * 输出内容：编号、类型、原始金额、剩余本金、发生日期、是否结清。
 */
bool CreditAccount::getBills() const {
    bool hasRecords = false;
    for (size_t i = 0; i < debts.size(); ++i) {
        hasRecords = true;
        const DebtRecord& dr = debts[i];
        std::cout << dr.recordId << " " << dr.type << " "
            << std::fixed << std::setprecision(2) << dr.principal << " "
            << std::fixed << std::setprecision(2) << dr.remaining << " "
            << dr.occurDate.getYear() << " " << dr.occurDate.getMonth() << " " << dr.occurDate.getDay() << " "
            << (dr.isSettled ? "1" : "0") << std::endl;
    }
    return hasRecords;
}

/*
 * 函数：CreditAccount::setRepayDay
 * 作用：设置每月还款日。
 * 参数：day 新还款日。
 * 返回值：1 到 28 合法则 true，否则 false。
 * 状态修改：成功时修改 repayDay。
 * 答辩解释：限制 1-28 是为了保证每个月都有这一天，避免构造非法日期。
 */
bool CreditAccount::setRepayDay(int day) {
    if (day < 1 || day > 28) return false;
    repayDay = day;
    return true;
}
