#include "BankSystem.h"
// --- 扁平化引用 ---
#include "Constants.h"
#include "Config.h"
#include "SavingsAccount.h"
#include "CreditAccount.h"
#include <cmath>
#include <iostream>


BankSystem::BankSystem() : currentDate(Constants::INIT_YEAR, Constants::INIT_MONTH, Constants::INIT_DAY), securityUser(nullptr), replayMode(false) {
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

bool BankSystem::isSharedWithUser(int accountId, const std::string& username) const {
    auto it = sharedAccountUsers.find(accountId);
    if (it == sharedAccountUsers.end()) return false;

    for (size_t i = 0; i < it->second.size(); ++i) {
        if (it->second[i] == username) {
            return true;
        }
    }
    return false;
}

Account* BankSystem::findSharedAccountForCurrentUser(int accountId) const {
    if (!Config::ENABLE_SHARED_ACCOUNT || currentUser == nullptr) return nullptr;
    if (!isSharedWithUser(accountId, currentUser->getUsername())) return nullptr;
    return findAccountGlobally(accountId);
}

void BankSystem::setReplayMode(bool mode) {
    replayMode = mode;
}

bool BankSystem::isSecurityAdmin() const {
    return securityUser != nullptr && securityUser->getUsername() == Constants::ADMIN_USER;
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

    // 投资持仓仍然需要原账户赎回，因此存在有效持仓时不允许销户。
    if (Config::ENABLE_INVESTMENT && currentUser->hasActiveInvestmentsForAccount(id)) return false;

    if (Config::ENABLE_SHARED_ACCOUNT) {
        sharedAccountUsers.erase(id);
    }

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
    if (acc == nullptr) {
        acc = findSharedAccountForCurrentUser(id);
    }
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
    if (acc == nullptr) {
        acc = findSharedAccountForCurrentUser(id);
    }
    if (acc == nullptr) return false;
    return acc->deposit(amount);
}

bool BankSystem::withdraw(int id, double amount) {
    if (amount < 0) return false; 
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) {
        acc = findSharedAccountForCurrentUser(id);
    }
    if (acc == nullptr) return false;
    return acc->withdraw(amount);
}

bool BankSystem::transfer(int sourceId, int targetId, double amount) {
    if (amount < 0 || sourceId == targetId) return false; 
    Account* srcAcc = currentUser->getAccount(sourceId);
    if (srcAcc == nullptr) {
        srcAcc = findSharedAccountForCurrentUser(sourceId);
    }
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
    if (Config::ENABLE_SECURITY && !replayMode && !isSecurityAdmin()) return false;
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
    if (Config::ENABLE_SECURITY && !replayMode && !isSecurityAdmin()) return false;
    if (currentUser->getUsername() != Constants::ADMIN_USER) return false;
    if (username == Constants::ADMIN_USER) return false;

    auto it = users.find(username);
    if (it == users.end()) return false;
    if (it->second->hasAccounts()) return false;

    if (Config::ENABLE_SHARED_ACCOUNT) {
        for (auto mapIt = sharedAccountUsers.begin(); mapIt != sharedAccountUsers.end(); ) {
            std::vector<std::string>& sharedUsers = mapIt->second;
            for (size_t i = 0; i < sharedUsers.size(); ) {
                if (sharedUsers[i] == username) {
                    sharedUsers.erase(sharedUsers.begin() + static_cast<int>(i));
                }
                else {
                    ++i;
                }
            }

            if (sharedUsers.empty()) {
                mapIt = sharedAccountUsers.erase(mapIt);
            }
            else {
                ++mapIt;
            }
        }
    }

    delete it->second;
    users.erase(it);
    return true;
}

bool BankSystem::queryUser(const std::string& username) const {
    if (Config::ENABLE_SECURITY && !replayMode && !isSecurityAdmin()) return false;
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
    if (Config::ENABLE_SECURITY && !replayMode && !isSecurityAdmin()) return false;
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

bool BankSystem::withdrawFixedDeposit(int id, int fdId, double amount) {
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    SavingsAccount* savingsAcc = dynamic_cast<SavingsAccount*>(acc);
    if (savingsAcc == nullptr) return false;
    return savingsAcc->withdrawFixedDeposit(fdId, amount, currentDate);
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

// ==========================================
//  安全系统
// ==========================================

bool BankSystem::login(const std::string& username, const std::string& password) {
    if (!Config::ENABLE_SECURITY) return false;

    auto it = users.find(username);
    if (it == users.end()) return false;

    User* user = it->second;
    if (user->isLocked()) return false;

    if (!user->checkPassword(password)) {
        user->addFailedLogin();
        if (user->getFailedLoginCount() >= 3) {
            user->lock();
        }
        return false;
    }

    user->resetFailedLogin();
    securityUser = user;
    return true;
}

bool BankSystem::logout() {
    if (!Config::ENABLE_SECURITY) return false;
    securityUser = nullptr;
    return true;
}

bool BankSystem::whoLogin() const {
    if (!Config::ENABLE_SECURITY) return false;
    if (securityUser == nullptr) {
        std::cout << "NONE" << std::endl;
    }
    else {
        std::cout << securityUser->getUsername() << std::endl;
    }
    return true;
}

bool BankSystem::setPassword(const std::string& oldPassword, const std::string& newPassword) {
    if (!Config::ENABLE_SECURITY) return false;
    if (newPassword.empty()) return false;

    User* target = nullptr;
    if (replayMode) {
        target = currentUser;
    }
    else {
        if (securityUser == nullptr) return false;
        if (securityUser != currentUser) return false;
        target = securityUser;
    }

    if (target == nullptr) return false;
    if (!target->checkPassword(oldPassword)) return false;

    target->setPassword(newPassword);
    target->resetFailedLogin();
    return true;
}

bool BankSystem::unlockUser(const std::string& username) {
    if (!Config::ENABLE_SECURITY) return false;
    if (!replayMode && !isSecurityAdmin()) return false;

    auto it = users.find(username);
    if (it == users.end()) return false;

    it->second->unlock();
    return true;
}

bool BankSystem::applySecurityState(const std::string& username, const std::string& password, int failedCount, bool locked) {
    if (!Config::ENABLE_SECURITY) return false;
    if (!replayMode) return false;
    if (failedCount < 0) return false;

    auto it = users.find(username);
    if (it == users.end()) return false;

    it->second->setSecurityState(password, failedCount, locked);
    return true;
}

void BankSystem::appendSecurityStateCommands(std::vector<std::string>& commands) const {
    if (!Config::ENABLE_SECURITY) return;

    for (const auto& pair : users) {
        User* user = pair.second;
        std::string command = "SECURITY_STATE " + user->getUsername()
            + " " + user->getPassword()
            + " " + std::to_string(user->getFailedLoginCount())
            + " " + (user->isLocked() ? "1" : "0");
        commands.push_back(command);
    }
}

// ==========================================
//  投资理财功能
// ==========================================

bool BankSystem::createInvestmentProduct(const std::string& name, double annualRate, int termDays) {
    if (!Config::ENABLE_INVESTMENT) return false;
    if (Config::ENABLE_SECURITY && !replayMode && !isSecurityAdmin()) return false;
    if (currentUser->getUsername() != Constants::ADMIN_USER) return false;
    if (name.empty() || annualRate <= 0 || termDays <= 0) return false;
    if (investmentProducts.find(name) != investmentProducts.end()) return false;

    investmentProducts[name] = InvestmentProduct(name, annualRate, termDays);
    return true;
}

bool BankSystem::deleteInvestmentProduct(const std::string& name) {
    if (!Config::ENABLE_INVESTMENT) return false;
    if (Config::ENABLE_SECURITY && !replayMode && !isSecurityAdmin()) return false;
    if (currentUser->getUsername() != Constants::ADMIN_USER) return false;

    auto it = investmentProducts.find(name);
    if (it == investmentProducts.end()) return false;

    investmentProducts.erase(it);
    return true;
}

bool BankSystem::buyInvestment(int id, const std::string& productName, double amount) {
    if (!Config::ENABLE_INVESTMENT) return false;
    if (amount <= 0) return false;

    auto productIt = investmentProducts.find(productName);
    if (productIt == investmentProducts.end()) return false;

    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    if (!acc->withdraw(amount)) return false;

    Date maturityDate = currentDate;
    maturityDate.addDays(productIt->second.termDays);
    currentUser->addInvestment(id, productName, amount, productIt->second.annualRate,
        productIt->second.termDays, currentDate, maturityDate);
    return true;
}

bool BankSystem::redeemInvestment(int id, const std::string& productName, double amount) {
    if (!Config::ENABLE_INVESTMENT) return false;
    if (amount <= 0) return false;

    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;

    double payout = 0.0;
    if (!currentUser->redeemInvestment(id, productName, amount, currentDate, payout)) return false;

    return acc->deposit(payout);
}

bool BankSystem::queryInvestments(int id) const {
    if (!Config::ENABLE_INVESTMENT) return false;

    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;

    return currentUser->queryInvestments(id, currentDate);
}

// ==========================================
//  共享账户功能
// ==========================================

bool BankSystem::shareAccount(int id, const std::string& username) {
    if (!Config::ENABLE_SHARED_ACCOUNT) return false;
    if (currentUser == nullptr) return false;
    if (currentUser->getAccount(id) == nullptr) return false;
    if (users.find(username) == users.end()) return false;
    if (username == currentUser->getUsername()) return false;
    if (isSharedWithUser(id, username)) return false;

    sharedAccountUsers[id].push_back(username);
    return true;
}

bool BankSystem::unshareAccount(int id, const std::string& username) {
    if (!Config::ENABLE_SHARED_ACCOUNT) return false;
    if (currentUser == nullptr) return false;
    if (currentUser->getAccount(id) == nullptr) return false;
    if (username == currentUser->getUsername()) return false;

    auto it = sharedAccountUsers.find(id);
    if (it == sharedAccountUsers.end()) return false;

    for (size_t i = 0; i < it->second.size(); ++i) {
        if (it->second[i] == username) {
            it->second.erase(it->second.begin() + static_cast<int>(i));
            if (it->second.empty()) {
                sharedAccountUsers.erase(it);
            }
            return true;
        }
    }
    return false;
}

bool BankSystem::querySharedAccounts() const {
    if (!Config::ENABLE_SHARED_ACCOUNT) return false;
    if (currentUser == nullptr) return false;

    bool hasShared = false;
    std::string username = currentUser->getUsername();
    for (const auto& pair : sharedAccountUsers) {
        if (isSharedWithUser(pair.first, username)) {
            Account* acc = findAccountGlobally(pair.first);
            if (acc != nullptr) {
                acc->query();
                hasShared = true;
            }
        }
    }

    return hasShared;
}

bool BankSystem::queryShareUsers(int id) const {
    if (!Config::ENABLE_SHARED_ACCOUNT) return false;
    if (currentUser == nullptr) return false;
    if (currentUser->getAccount(id) == nullptr) return false;

    auto it = sharedAccountUsers.find(id);
    if (it == sharedAccountUsers.end() || it->second.empty()) return false;

    for (size_t i = 0; i < it->second.size(); ++i) {
        std::cout << "SHARED_USER " << it->second[i] << std::endl;
    }
    return true;
}
