#include "BankSystem.h"
// --- 扁平化引用 ---
#include "Constants.h"
#include "SavingsAccount.h"
#include "CreditAccount.h"
#include <iostream>


BankSystem::BankSystem() : currentDate(Constants::INIT_YEAR, Constants::INIT_MONTH, Constants::INIT_DAY) {
    users[Constants::DEFAULT_USER] = new User(Constants::DEFAULT_USER);
    users[Constants::ADMIN_USER] = new User(Constants::ADMIN_USER);
    currentUser = users[Constants::DEFAULT_USER];
}

BankSystem::~BankSystem() {
    for (auto& pair : users) {
        delete pair.second;
    }
    users.clear();
}

bool BankSystem::isAccountIdUnique(int accountId) const {
    return findAccountGlobally(accountId) == nullptr;
}

Account* BankSystem::findAccountGlobally(int accountId) const {
    for (const auto& pair : users) {
        Account* acc = pair.second->getAccount(accountId);
        if (acc != nullptr) {
            return acc;
        }
    }
    return nullptr;
}

void BankSystem::triggerGlobalInterestSettlement() {
    for (const auto& userPair : users) {
        const auto& accounts = userPair.second->getAccounts();
        for (const auto& accPair : accounts) {
            accPair.second->settleInterest(currentDate);
        }
    }
}

bool BankSystem::openAccount(int id, char type, const std::string& name, double amount) {
    if (id <= 0) return false;
    if (!isAccountIdUnique(id)) return false;
    if (amount < 0) return false;

    Account* newAccount = nullptr;
    if (type == 'S') {
        newAccount = new SavingsAccount(id, name, amount, currentDate);
    }
    else if (type == 'C') {
        newAccount = new CreditAccount(id, name, amount, currentDate);
    }
    else {
        return false;
    }

    currentUser->addAccount(newAccount);
    return true;
}

bool BankSystem::closeAccount(int id) {
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;

    // 只要绝对值小于 EPS ，就视为余额为0
    if (std::abs(acc->getBalance()) > Constants::EPS) return false;

    // 储蓄账户存在有效定期存款时不允许销户
    SavingsAccount* savingsAcc = dynamic_cast<SavingsAccount*>(acc);
    if (savingsAcc != nullptr && savingsAcc->hasActiveFixedDeposits()) return false;

    return currentUser->removeAccount(id);
}

bool BankSystem::modifyName(int id, const std::string& newName) {
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;

    acc->setName(newName);
    return true;
}

bool BankSystem::modifyCredit(int id, double newLimit) {
    if (newLimit < 0) return false;
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;

    CreditAccount* creditAcc = dynamic_cast<CreditAccount*>(acc);
    if (creditAcc == nullptr) return false;

    return creditAcc->setCreditLimit(newLimit);
}

bool BankSystem::queryAccount(int id) const {
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;

    acc->query();
    return true;
}

bool BankSystem::queryAllAccounts() const {
    const auto& accounts = currentUser->getAccounts();
    if (accounts.empty()) return false;

    for (const auto& pair : accounts) {
        pair.second->query();
    }
    return true;
}

bool BankSystem::deposit(int id, double amount) {
    if (amount < 0) return false; 
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    return acc->deposit(amount);
}

bool BankSystem::withdraw(int id, double amount) {
    if (amount < 0) return false; 
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    return acc->withdraw(amount);
}

bool BankSystem::transfer(int sourceId, int targetId, double amount) {
    if (amount < 0 || sourceId == targetId) return false; 
    Account* srcAcc = currentUser->getAccount(sourceId);
    Account* tgtAcc = findAccountGlobally(targetId);
    if (srcAcc == nullptr || tgtAcc == nullptr) return false;
    if (srcAcc->withdraw(amount)) {
        tgtAcc->deposit(amount);
        return true;
    }
    return false;
}

void BankSystem::showDate() const {
    currentDate.printDate();
}

bool BankSystem::addDay(int days) {
    if (days <= 0) return false;

    currentDate.addDays(days);
    triggerGlobalInterestSettlement();
    return true;
}

bool BankSystem::setDate(int year, int month, int day) {
    Date newDate(year, month, day);

    // 终极修复：只利用 Date 类自身的比较重载
    // !(currentDate < newDate) 意味着 newDate <= currentDate，这属于非法回溯
    if (!(currentDate < newDate)) return false;

    currentDate = newDate;
    triggerGlobalInterestSettlement();
    return true;
}

bool BankSystem::switchUser(const std::string& username) {
    auto it = users.find(username);
    if (it == users.end()) return false;

    currentUser = it->second;
    return true;
}

bool BankSystem::whoAmI() const {
    if (currentUser == nullptr) return false;
    std::cout << currentUser->getUsername() << std::endl;
    return true;
}

bool BankSystem::createUser(const std::string& username) {
    if (currentUser->getUsername() != Constants::ADMIN_USER) return false;
    if (users.find(username) != users.end()) return false;

    if (username.empty()) return false;
    for (int i = 0; i < static_cast<int>(username.size()); ++i) {
        char c = username[i];
        bool isDigit = (c >= '0' && c <= '9');
        bool isLower = (c >= 'a' && c <= 'z');
        bool isUpper = (c >= 'A' && c <= 'Z');
        if (!isDigit && !isLower && !isUpper) {
            return false;
        }
    }

    users[username] = new User(username);
    return true;
}

bool BankSystem::deleteUser(const std::string& username) {
    if (currentUser->getUsername() != Constants::ADMIN_USER) return false;
    if (username == Constants::ADMIN_USER) return false;

    auto it = users.find(username);
    if (it == users.end()) return false;
    if (it->second->hasAccounts()) return false;

    delete it->second;
    users.erase(it);
    return true;
}

bool BankSystem::queryUser(const std::string& username) const {
    if (currentUser->getUsername() != Constants::ADMIN_USER) return false;

    auto it = users.find(username);
    if (it == users.end() || !it->second->hasAccounts()) return false;

    const auto& accounts = it->second->getAccounts();
    for (const auto& pair : accounts) {
        pair.second->query();
    }
    return true;
}

bool BankSystem::queryUserList() const {
    if (currentUser->getUsername() != Constants::ADMIN_USER) return false;
    if (users.empty()) return false;

    for (const auto& pair : users) {
        std::cout << "USER " << pair.first << " " << pair.second->getAccountCount() << std::endl;
    }
    return true;
}

// ==========================================
//  定期存款功能
// ==========================================

bool BankSystem::createFixedDeposit(int id, double amount, int termDays) {
    if (amount <= 0 || termDays <= 0) return false;
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    SavingsAccount* savingsAcc = dynamic_cast<SavingsAccount*>(acc);
    if (savingsAcc == nullptr) return false;
    return savingsAcc->createFixedDeposit(amount, termDays, currentDate);
}

bool BankSystem::withdrawFixedDeposit(int id, int fdId) {
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    SavingsAccount* savingsAcc = dynamic_cast<SavingsAccount*>(acc);
    if (savingsAcc == nullptr) return false;
    return savingsAcc->withdrawFixedDeposit(fdId, currentDate);
}

bool BankSystem::queryFixedDeposits(int id) const {
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    SavingsAccount* savingsAcc = dynamic_cast<SavingsAccount*>(acc);
    if (savingsAcc == nullptr) return false;
    return savingsAcc->queryFixedDeposits();
}

// ==========================================
//  信用账户功能
// ==========================================

bool BankSystem::creditConsume(int id, double amount) {
    if (amount <= 0) return false;
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    CreditAccount* creditAcc = dynamic_cast<CreditAccount*>(acc);
    if (creditAcc == nullptr) return false;
    return creditAcc->consume(amount, currentDate);
}

bool BankSystem::creditCash(int id, double amount) {
    if (amount <= 0) return false;
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    CreditAccount* creditAcc = dynamic_cast<CreditAccount*>(acc);
    if (creditAcc == nullptr) return false;
    return creditAcc->cashWithdraw(amount, currentDate);
}

bool BankSystem::creditRepay(int id, double amount) {
    if (amount <= 0) return false;
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    CreditAccount* creditAcc = dynamic_cast<CreditAccount*>(acc);
    if (creditAcc == nullptr) return false;
    return creditAcc->repay(amount);
}

bool BankSystem::creditBill(int id) const {
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    CreditAccount* creditAcc = dynamic_cast<CreditAccount*>(acc);
    if (creditAcc == nullptr) return false;
    return creditAcc->getBills();
}

bool BankSystem::setRepayDay(int id, int day) {
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    CreditAccount* creditAcc = dynamic_cast<CreditAccount*>(acc);
    if (creditAcc == nullptr) return false;
    return creditAcc->setRepayDay(day);
}