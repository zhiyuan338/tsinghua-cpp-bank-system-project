#include "SavingsAccount.h"
#include <iostream>
#include <iomanip>
#include <cmath> 

static double roundMoneyForOutput(double x) {
    const double EPS = 1e-9;
    if (x >= 0) {
        return std::floor(x * 100.0 + 0.5 + EPS) / 100.0;
    } else {
        return std::ceil(x * 100.0 - 0.5 - EPS) / 100.0;
    }
}

SavingsAccount::SavingsAccount(int _id, const std::string& _name, double _balance, const Date& _openDate)
    : Account(_id, _name, _balance, _openDate), accumulatedInterest(0.0), lastUpdateDate(_openDate) {
}

bool SavingsAccount::withdraw(double amount) {
    if (amount < 0 || amount > balance + 1e-9) {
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

        longAcc += (static_cast<long double>(balance) * 0.0115L) / daysInYear;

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
    if (std::abs(outBalance) < 0.005) outBalance = 0.0;

    std::cout << id << " S " << name << " "
        << std::fixed << std::setprecision(2) << outBalance << std::endl;
}