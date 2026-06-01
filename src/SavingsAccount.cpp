#include "SavingsAccount.h"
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

SavingsAccount::SavingsAccount(int _id, const std::string& _name, double _balance, const Date& _openDate)
    : Account(_id, _name, _balance, _openDate), accumulatedInterest(0.0), lastUpdateDate(_openDate) {
}

bool SavingsAccount::withdraw(double amount) {
    if (amount < 0 || amount > balance + Constants::EPS) {
        return false;
    }
    balance -= amount;
    return true;
}

void SavingsAccount::settleInterest(const Date& currentDate) {
    Date stepDate = lastUpdateDate;
    long double longAcc = accumulatedInterest;

    while (stepDate < currentDate) {
        int daysInYear = stepDate.getDaysInCurrentYear();

        longAcc += (static_cast<long double>(balance) * static_cast<long double>(Constants::SAVINGS_ANNUAL_RATE)) / daysInYear;

        bool isMonthEnd = stepDate.isEndOfMonth();
        stepDate.addDays(1);

        if (isMonthEnd) {
            balance += static_cast<double>(longAcc);
            longAcc = 0.0L;
        }
    }

    accumulatedInterest = static_cast<double>(longAcc);
    lastUpdateDate = currentDate;
}

void SavingsAccount::query() const {
    double outBalance = roundMoneyForOutput(balance);
    if (std::abs(outBalance) < Constants::OUTPUT_ZERO_THRESHOLD) outBalance = 0.0;

    std::cout << id << " S " << name << " "
        << std::fixed << std::setprecision(2) << outBalance << std::endl;
}

// ==========================================
//  定期存款功能实现
// ==========================================

int SavingsAccount::getNextFixedDepositId() const {
    return static_cast<int>(fixedDeposits.size()) + 1;
}

bool SavingsAccount::hasActiveFixedDeposits() const {
    for (size_t i = 0; i < fixedDeposits.size(); ++i) {
        if (fixedDeposits[i].isActive) {
            return true;
        }
    }
    return false;
}

bool SavingsAccount::createFixedDeposit(double amount, int termDays, const Date& currentDate) {
    if (amount <= 0 || termDays <= 0) return false;
    if (amount > balance + Constants::EPS) return false;

    balance -= amount;

    FixedDeposit fd;
    fd.fdId = getNextFixedDepositId();
    fd.principal = amount;
    fd.startDate = currentDate;
    fd.maturityDate = currentDate;
    fd.maturityDate.addDays(termDays);
    fd.termDays = termDays;
    fd.annualRate = Constants::FIXED_DEPOSIT_ANNUAL_RATE;
    fd.isActive = true;

    fixedDeposits.push_back(fd);
    return true;
}

bool SavingsAccount::withdrawFixedDeposit(int fdId, double amount, const Date& currentDate) {
    if (amount <= 0) return false;

    for (size_t i = 0; i < fixedDeposits.size(); ++i) {
        if (fixedDeposits[i].fdId == fdId && fixedDeposits[i].isActive) {
            FixedDeposit& fd = fixedDeposits[i];
            if (amount > fd.principal + Constants::EPS) return false;

            double interest = 0.0;
            double principal = amount;
            if (fd.principal - amount <= Constants::EPS) {
                principal = fd.principal;
            }

            // 判断是否到期：!(currentDate < maturityDate) 等价于 currentDate >= maturityDate
            if (!(currentDate < fd.maturityDate)) {
                // 到期支取：按定期利率 × 存期 / 365 计算本次支取金额的利息
                interest = principal * fd.annualRate * fd.termDays / static_cast<double>(Constants::DAYS_PER_YEAR);
            }
            else {
                // 提前支取：按活期利率 × 已存天数 / 365 计算本次支取金额的利息
                int daysHeld = fd.startDate.getDistance(currentDate);
                interest = principal * Constants::SAVINGS_ANNUAL_RATE * daysHeld / static_cast<double>(Constants::DAYS_PER_YEAR);
            }

            balance += principal + interest;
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
