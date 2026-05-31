#include "CreditAccount.h"
#include "Constants.h"
#include <iostream>
#include <iomanip>
#include <cmath> 

static double roundMoneyForOutput(double x) {
    if (x >= 0) {
        return std::floor(x * 100.0 + 0.5 + Constants::EPS) / 100.0;
    } else {
        return std::ceil(x * 100.0 - 0.5 - Constants::EPS) / 100.0;
    }
}

CreditAccount::CreditAccount(int _id, const std::string& _name, double _limit, const Date& _openDate)
    : Account(_id, _name, 0.0, _openDate), creditLimit(_limit),
      accumulatedInterest(0.0), lastUpdateDate(_openDate),
      repayDay(Constants::DEFAULT_REPAY_DAY), lastInterestDate(_openDate) {
}

bool CreditAccount::withdraw(double amount) {
    if (amount < 0 || amount > (balance + creditLimit + Constants::EPS)) {
        return false;
    }
    balance -= amount;
    return true;
}

bool CreditAccount::setCreditLimit(double newLimit) {
    if (newLimit < 0) return false;
    creditLimit = newLimit;
    return true;
}

void CreditAccount::settleInterest(const Date& currentDate) {
    // --- 正余额年利率结算 (原有逻辑保留) ---
    Date stepDate = lastUpdateDate;
    long double longAcc = accumulatedInterest;

    while (stepDate < currentDate) {
        int daysInYear = stepDate.getDaysInCurrentYear();

        if (balance >= 0) {
            longAcc += (static_cast<long double>(balance) * static_cast<long double>(Constants::CREDIT_ANNUAL_RATE)) / daysInYear;
        } else if (debts.empty()) {
            longAcc += static_cast<long double>(balance) * Constants::CREDIT_DAILY_OVERDRAFT_RATE;
        }

        bool isMonthEnd = stepDate.isEndOfMonth();
        stepDate.addDays(1);

        if (isMonthEnd) {
            balance += static_cast<double>(longAcc);
            longAcc = 0.0L;
        }
    }

    accumulatedInterest = static_cast<double>(longAcc);
    lastUpdateDate = currentDate;

    // --- 负债日利率结算 (新增逻辑) ---
    Date debtStep = lastInterestDate;

    while (debtStep < currentDate) {
        double debtDailyInterest = 0.0;
        for (size_t i = 0; i < debts.size(); ++i) {
            if (debts[i].isSettled) continue;
            if (debts[i].remaining <= Constants::EPS) continue;

            if (isPastGracePeriod(debts[i], debtStep)) {
                debtDailyInterest += debts[i].remaining * Constants::CREDIT_DAILY_OVERDRAFT_RATE;
            }
        }

        balance -= debtDailyInterest;
        debtStep.addDays(1);
    }

    lastInterestDate = currentDate;
}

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

int CreditAccount::getNextDebtId() const {
    return static_cast<int>(debts.size()) + 1;
}

bool CreditAccount::isPastGracePeriod(const DebtRecord& debt, const Date& currentDate) const {
    int occurYear = debt.occurDate.getYear();
    int occurMonth = debt.occurDate.getMonth();

    if (debt.type == 'W') {
        // 取现：当天免息，次日开始计息
        return !(currentDate < debt.occurDate) && debt.occurDate.getDistance(currentDate) >= 1;
    }

    // 消费：免息至 occurMonth 的下一个月的还款日
    int graceMonth = occurMonth + 1;
    int graceYear = occurYear;
    if (graceMonth > 12) {
        graceMonth = 1;
        graceYear++;
    }

    Date graceEnd(graceYear, graceMonth, repayDay);

    // currentDate >= graceEnd 即已过免息期
    return !(currentDate < graceEnd);
}

bool CreditAccount::consume(double amount, const Date& currentDate) {
    if (amount <= 0) return false;
    if (amount > balance + creditLimit + Constants::EPS) return false;

    balance -= amount;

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

bool CreditAccount::cashWithdraw(double amount, const Date& currentDate) {
    if (amount <= 0) return false;
    if (amount > balance + creditLimit + Constants::EPS) return false;

    balance -= amount;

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

bool CreditAccount::repay(double amount) {
    if (amount <= 0) return false;

    deposit(amount);

    // 按时间顺序偿还负债 (FIFO: 先发生的先还)
    double toRepay = amount;
    for (size_t i = 0; i < debts.size(); ++i) {
        if (debts[i].isSettled) continue;
        if (toRepay <= Constants::EPS) break;

        if (toRepay >= debts[i].remaining - Constants::EPS) {
            toRepay -= debts[i].remaining;
            debts[i].remaining = 0.0;
            debts[i].isSettled = true;
        }
        else {
            debts[i].remaining -= toRepay;
            toRepay = 0.0;
            break;
        }
    }

    return true;
}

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

bool CreditAccount::setRepayDay(int day) {
    if (day < 1 || day > 28) return false;
    repayDay = day;
    return true;
}