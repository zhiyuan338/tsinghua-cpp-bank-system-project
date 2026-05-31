#ifndef USER_H
#define USER_H

#include <string>
#include <map>
#include "Account.h"

class User {
private:
    std::string username;
    std::string password;
    int failedLoginCount;
    bool locked;
    // 使用 map 存储该用户下的所有账户。
    // Key (int): 账户 ID
    // Value (Account*): 指向具体账户（储蓄或信用）的指针
    // 为什么用指针？因为 Account 是抽象基类，且我们要利用多态特性！
    std::map<int, Account*> accounts;

public:
    // 构造函数
    User(const std::string& name);

    // 析构函数：负责释放 new 出来的 Account 内存，防止内存泄漏
    ~User();

    // --- 核心操作接口 ---

    // 添加一个新账户 (对应 OPEN 命令)
    void addAccount(Account* account);

    // 删除一个账户 (对应 CLOSE 命令)
    bool removeAccount(int accountId);

    // 根据 ID 查找账户
    // 如果找不到，返回 nullptr (空指针)
    Account* getAccount(int accountId) const;

    // 获取该用户所有的账户 (用于 QUERYALL 和 析构/回滚)
    // 返回常引用，保护内部数据不被随意篡改
    const std::map<int, Account*>& getAccounts() const;

    // --- 工具接口 ---

    std::string getUsername() const { return username; }
    std::string getPassword() const { return password; }
    int getFailedLoginCount() const { return failedLoginCount; }
    bool isLocked() const { return locked; }

    bool checkPassword(const std::string& inputPassword) const;
    void setPassword(const std::string& newPassword);
    void addFailedLogin();
    void resetFailedLogin();
    void lock();
    void unlock();
    void setSecurityState(const std::string& newPassword, int failedCount, bool isLocked);

    // 判断名下是否还有账户 (对应 DELETE_USER 命令：要求用户名下没有任何账户才能删除) [cite: 128]
    bool hasAccounts() const { return !accounts.empty(); }

    // 获取账户数量
    int getAccountCount() const { return accounts.size(); }
};

#endif // USER_H
