#include "User.h"
#include "Constants.h"
#include <iostream>
#include <iomanip>

static double calculateInvestmentIncome(const InvestmentHolding& holding, double amount, const Date& currentDate) {
    if (!(currentDate < holding.maturityDate)) {
        return amount * holding.annualRate * holding.termDays / static_cast<double>(Constants::DAYS_PER_YEAR);
    }

    int daysHeld = holding.startDate.getDistance(currentDate);
    return amount * Constants::SAVINGS_ANNUAL_RATE * daysHeld / static_cast<double>(Constants::DAYS_PER_YEAR);
}

// 1. 构造函数
User::User(const std::string& name) : username(name), password("123456"), failedLoginCount(0), locked(false) {
}

// 2. 析构函数 (重要！)
// 因为我们在 BankSystem 中创建账户时会用到 new (动态内存分配)，
// 所以当 User 被销毁时，必须把收纳盒里的账户全部 delete 掉，否则会内存泄漏。
User::~User() {
    for (auto& pair : accounts) {
        delete pair.second; // 释放 Account 对象占用的内存
    }
    accounts.clear(); // 清空 map
}

// 3. 添加账户
void User::addAccount(Account* account) {
    if (account != nullptr) {
        // pair.first 是 key(ID)，pair.second 是 value(账户指针)
        accounts[account->getId()] = account;
    }
}

// 4. 删除账户
bool User::removeAccount(int accountId) {
    auto it = accounts.find(accountId);
    if (it != accounts.end()) {
        delete it->second;   // 先释放内存
        accounts.erase(it);  // 再从 map 中移除记录
        return true;
    }
    return false;
}

// 5. 查找账户
Account* User::getAccount(int accountId) const {
    auto it = accounts.find(accountId);
    if (it != accounts.end()) {
        return it->second; // 找到了，返回账户指针
    }
    return nullptr; // 没找到，返回空指针
}

// 6. 获取所有账户
const std::map<int, Account*>& User::getAccounts() const {
    return accounts;
}

bool User::checkPassword(const std::string& inputPassword) const {
    return password == inputPassword;
}

void User::setPassword(const std::string& newPassword) {
    password = newPassword;
}

void User::addFailedLogin() {
    failedLoginCount++;
}

void User::resetFailedLogin() {
    failedLoginCount = 0;
}

void User::lock() {
    locked = true;
}

void User::unlock() {
    locked = false;
    failedLoginCount = 0;
}

void User::setSecurityState(const std::string& newPassword, int failedCount, bool isLocked) {
    password = newPassword;
    failedLoginCount = failedCount;
    locked = isLocked;
}

void User::addInvestment(int accountId, const std::string& productName, double amount,
    double annualRate, int termDays, const Date& startDate, const Date& maturityDate) {
    investments.push_back(InvestmentHolding(accountId, productName, amount, annualRate, termDays, startDate, maturityDate));
}

bool User::redeemInvestment(int accountId, const std::string& productName, double amount,
    const Date& currentDate, double& payout) {
    if (amount <= 0) return false;

    double available = 0.0;
    for (size_t i = 0; i < investments.size(); ++i) {
        if (investments[i].isActive && investments[i].accountId == accountId && investments[i].productName == productName) {
            available += investments[i].amount;
        }
    }
    if (available + Constants::EPS < amount) return false;

    double remaining = amount;
    payout = 0.0;
    for (size_t i = 0; i < investments.size(); ++i) {
        InvestmentHolding& holding = investments[i];
        if (!holding.isActive || holding.accountId != accountId || holding.productName != productName) continue;

        double redeemAmount = holding.amount;
        if (redeemAmount > remaining) {
            redeemAmount = remaining;
        }

        double income = calculateInvestmentIncome(holding, redeemAmount, currentDate);
        payout += redeemAmount + income;
        holding.amount -= redeemAmount;

        if (holding.amount <= Constants::EPS) {
            holding.amount = 0.0;
            holding.isActive = false;
        }

        remaining -= redeemAmount;
        if (remaining <= Constants::EPS) break;
    }

    return true;
}

bool User::queryInvestments(int accountId, const Date& currentDate) const {
    bool hasActive = false;
    for (size_t i = 0; i < investments.size(); ++i) {
        const InvestmentHolding& holding = investments[i];
        if (!holding.isActive || holding.accountId != accountId) continue;

        hasActive = true;
        double income = calculateInvestmentIncome(holding, holding.amount, currentDate);
        std::cout << holding.productName << " "
            << std::fixed << std::setprecision(2) << holding.amount << " "
            << std::fixed << std::setprecision(2) << income << " "
            << holding.maturityDate.getYear() << " " << holding.maturityDate.getMonth() << " " << holding.maturityDate.getDay()
            << std::endl;
    }
    return hasActive;
}

bool User::hasActiveInvestmentsForAccount(int accountId) const {
    for (size_t i = 0; i < investments.size(); ++i) {
        if (investments[i].isActive && investments[i].accountId == accountId) {
            return true;
        }
    }
    return false;
}
