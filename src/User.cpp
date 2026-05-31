#include "User.h"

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
