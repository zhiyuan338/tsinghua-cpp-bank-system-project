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
    : Account(_id, _name, 0.0, _openDate), creditLimit(_limit), accumulatedInterest(0.0), lastUpdateDate(_openDate) {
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
    Date stepDate = lastUpdateDate;
    long double longAcc = accumulatedInterest;

    while (stepDate < currentDate) {
        int daysInYear = stepDate.getDaysInCurrentYear();

        if (balance >= 0) {
            // 正余额使用年利率 2.25%
            longAcc += (static_cast<long double>(balance) * static_cast<long double>(Constants::CREDIT_ANNUAL_RATE)) / daysInYear;
        }
        else {
            // 负余额（透支）使用固定日利率 0.05%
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
}

void CreditAccount::query() const {
    double outBalance = roundMoneyForOutput(balance);
    double outLimit = roundMoneyForOutput(creditLimit);

    if (std::abs(outBalance) < Constants::OUTPUT_ZERO_THRESHOLD) outBalance = 0.0;

    std::cout << id << " C " << name << " "
        << std::fixed << std::setprecision(2) << outBalance << " "
        << std::fixed << std::setprecision(2) << outLimit << std::endl;
}