/*
 * 文件：BankSystem.cpp
 * 功能：实现银行系统核心业务，包括账户管理、交易、日期与利息、多用户、定期存款、信用账户、安全、投资和共享账户。
 * 系统位置：main.cpp 解析命令后，几乎所有业务都交给 BankSystem 执行。
 * 依赖模块：依赖 Constants/Config 获取常量和功能开关；依赖 SavingsAccount/CreditAccount 创建派生类账户。
 * C++知识点：对象组合、map 遍历、指针、动态内存、dynamic_cast、多态、权限检查、函数返回 bool。
 */
#include "BankSystem.h"
// --- 扁平化引用 ---
#include "Constants.h"
#include "Config.h"
#include "SavingsAccount.h"
#include "CreditAccount.h"
#include <cmath>
#include <iostream>


/*
 * 函数：BankSystem::BankSystem
 * 作用：创建银行系统对象，并初始化系统日期和默认用户。
 * 返回值：构造函数无返回值。
 * 状态修改：创建 default/admin 用户，设置 currentUser、securityUser、replayMode。
 * 调用关系：main 函数启动时 new BankSystem；ROLLBACK/RESUME 重建系统时也会调用。
 * 答辩解释：系统必须从固定初始状态开始，这样日志重放才能得到确定结果。
 */
BankSystem::BankSystem() : currentDate(Constants::INIT_YEAR, Constants::INIT_MONTH, Constants::INIT_DAY), securityUser(nullptr), replayMode(false) {
    users[Constants::DEFAULT_USER] = new User(Constants::DEFAULT_USER);
    users[Constants::ADMIN_USER] = new User(Constants::ADMIN_USER);
    currentUser = users[Constants::DEFAULT_USER];
}

/*
 * 函数：BankSystem::~BankSystem
 * 作用：销毁银行系统时释放所有用户对象。
 * 状态修改：delete users 中的 User*，并清空 map。
 * 调用关系：main 结束、ROLLBACK 删除旧系统、RESUME 成功替换系统时会触发。
 * 答辩解释：BankSystem 拥有 User*，User 又拥有 Account*，所以释放 BankSystem 会层层释放账户。
 */
BankSystem::~BankSystem() {
    for (auto& pair : users) {
        delete pair.second;
    }
    users.clear();
}

/*
 * 函数：BankSystem::isAccountIdUnique
 * 作用：判断账户 ID 是否在所有用户中唯一。
 * 参数：accountId 账户编号。
 * 返回值：唯一 true，否则 false。
 * 状态修改：不修改系统状态。
 * 调用关系：OPEN 命令对应的 openAccount 会调用它。
 */
bool BankSystem::isAccountIdUnique(int accountId) const {
    return findAccountGlobally(accountId) == nullptr;
}

/*
 * 函数：BankSystem::findAccountGlobally
 * 作用：跨所有用户查找账户。
 * 参数：accountId 账户编号。
 * 返回值：找到返回 Account*，找不到返回 nullptr。
 * 状态修改：不修改系统状态。
 * 调用关系：账户 ID 唯一性检查、TRANSFER 目标账户、共享账户功能都使用它。
 */
Account* BankSystem::findAccountGlobally(int accountId) const {
    // 遍历所有用户，再在每个用户自己的账户表中查找。
    for (const auto& pair : users) {
        Account* acc = pair.second->getAccount(accountId);
        if (acc != nullptr) {
            return acc;
        }
    }
    return nullptr;
}

/*
 * 函数：BankSystem::triggerGlobalInterestSettlement
 * 作用：当系统日期变化时，让所有账户结算到当前日期。
 * 返回值：void。
 * 状态修改：会通过账户的 settleInterest 修改账户余额和计息状态。
 * 调用关系：ADD_DAY 和 SET_DATE 成功后调用。
 * 多态重点：accPair.second 是 Account*，实际执行 SavingsAccount 或 CreditAccount 的 settleInterest。
 */
void BankSystem::triggerGlobalInterestSettlement() {
    for (const auto& userPair : users) {
        const auto& accounts = userPair.second->getAccounts();
        for (const auto& accPair : accounts) {
            accPair.second->settleInterest(currentDate);
        }
    }
}

/*
 * 函数：BankSystem::isSharedWithUser
 * 作用：判断某账户是否授权给某用户名。
 * 参数：accountId 账户编号；username 用户名。
 * 返回值：已授权 true，否则 false。
 * 状态修改：不修改系统状态。
 * 当前状态：共享账户功能默认关闭，但代码保留。
 * 调用关系：findSharedAccountForCurrentUser、shareAccount、querySharedAccounts 会调用它。
 * 答辩解释：授权关系没有放进 Account，是为了避免改动基础账户类；BankSystem 统一维护权限表。
 */
bool BankSystem::isSharedWithUser(int accountId, const std::string& username) const {
    // 先按账户 ID 找授权列表；找不到说明该账户没有共享给任何人。
    auto it = sharedAccountUsers.find(accountId);
    if (it == sharedAccountUsers.end()) return false;

    // 再在线性列表中查用户名。vector 中元素数量一般不大，直接遍历更容易理解。
    for (size_t i = 0; i < it->second.size(); ++i) {
        if (it->second[i] == username) {
            return true;
        }
    }
    return false;
}

/*
 * 函数：BankSystem::findSharedAccountForCurrentUser
 * 作用：如果当前用户被授权访问某账户，则返回该账户指针。
 * 参数：accountId 账户编号。
 * 返回值：共享账户指针或 nullptr。
 * 状态修改：不修改系统状态。
 * 失败条件：共享功能关闭、当前用户为空、未被授权、账户不存在。
 * 调用关系：queryAccount、deposit、withdraw、transfer 查源账户时会尝试调用它。
 * 答辩解释：共享访问不改变账户所属用户，只是在查找账户时多了一条授权路径。
 */
Account* BankSystem::findSharedAccountForCurrentUser(int accountId) const {
    // 功能关闭时直接返回空指针，保证基础功能不受共享账户代码影响。
    if (!Config::ENABLE_SHARED_ACCOUNT || currentUser == nullptr) return nullptr;
    // 当前用户必须出现在该账户的授权用户名列表中。
    if (!isSharedWithUser(accountId, currentUser->getUsername())) return nullptr;
    // 授权通过后再全局查找真实账户对象，因为共享账户仍然保存在原用户 accounts 中。
    return findAccountGlobally(accountId);
}

/*
 * 函数：BankSystem::setReplayMode
 * 作用：设置当前是否处于日志重放模式。
 * 参数：mode true 表示重放模式，false 表示普通交互模式。
 * 状态修改：修改 replayMode。
 * 调用关系：executeCommand 每次执行命令前后设置它。
 */
void BankSystem::setReplayMode(bool mode) {
    replayMode = mode;
}

/*
 * 函数：BankSystem::isSecurityAdmin
 * 作用：判断安全系统当前登录用户是否为 admin。
 * 返回值：是管理员 true，否则 false。
 * 当前状态：安全系统默认关闭，所以通常为 false。
 * 调用关系：SAVE/RESUME/ROLLBACK 在安全开启时会要求管理员权限，安全管理员命令也使用它。
 */
bool BankSystem::isSecurityAdmin() const {
    return securityUser != nullptr && securityUser->getUsername() == Constants::ADMIN_USER;
}

/*
 * 函数：BankSystem::openAccount
 * 对应命令：OPEN id type name amount。
 * 作用：为当前用户开设储蓄账户或信用账户。
 * 参数：id 账户 ID；type 为 'S' 或 'C'；name 账户名；amount 对储蓄是初始余额，对信用是额度。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时 new 派生类账户，并加入 currentUser。
 * 失败条件：ID 非正、ID 不唯一、金额为负、账户类型非法。
 * 答辩解释：这里用 Account* 保存派生类对象，是后续多态调用的基础。
 */
bool BankSystem::openAccount(int id, char type, const std::string& name, double amount) {
    // 输入检查：账户 ID 必须为正，金额不能为负，ID 必须跨所有用户唯一。
    if (id <= 0) return false;
    if (!isAccountIdUnique(id)) return false;
    if (amount < 0) return false;

    // 对象创建：根据 type 创建不同派生类对象，但统一用 Account* 保存。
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

    // 账户归属：新账户加入当前用户。
    currentUser->addAccount(newAccount);
    return true;
}

/*
 * 函数：BankSystem::closeAccount
 * 对应命令：CLOSE id。
 * 作用：关闭当前用户的某个账户。
 * 参数：id 账户 ID。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时从 currentUser 删除账户并释放内存。
 * 失败条件：账户不存在、余额不为 0、储蓄账户有有效定期、投资/共享限制不满足。
 */
bool BankSystem::closeAccount(int id) {
    // 查找账户：只能关闭当前用户自己的账户。
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;

    // 余额检查：只要绝对值小于 EPS，就视为余额为 0。
    if (std::abs(acc->getBalance()) > Constants::EPS) return false;

    // 定期检查：如果是储蓄账户且还有有效定期，不允许销户。
    SavingsAccount* savingsAcc = dynamic_cast<SavingsAccount*>(acc);
    if (savingsAcc != nullptr && savingsAcc->hasActiveFixedDeposits()) return false;

    // 投资持仓仍然需要原账户赎回，因此存在有效持仓时不允许销户。
    // 当前投资功能默认关闭，所以这段判断默认不会触发；开启后可防止“有理财但回款账户被删除”。
    if (Config::ENABLE_INVESTMENT && currentUser->hasActiveInvestmentsForAccount(id)) return false;

    // 共享功能开启时，销户需要清理授权表。
    // 当前共享功能默认关闭，所以这段默认不会执行；开启后避免已销户账户仍留在授权表中。
    if (Config::ENABLE_SHARED_ACCOUNT) {
        sharedAccountUsers.erase(id);
    }

    return currentUser->removeAccount(id);
}

/*
 * 函数：BankSystem::modifyName
 * 对应命令：MODIFY NAME id newName。
 * 作用：修改当前用户账户名。
 * 返回值：账户存在并修改成功 true，否则 false。
 * 状态修改：修改 Account::name。
 */
bool BankSystem::modifyName(int id, const std::string& newName) {
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;

    acc->setName(newName);
    return true;
}

/*
 * 函数：BankSystem::modifyCredit
 * 对应命令：MODIFY CREDIT id newLimit。
 * 作用：修改信用账户额度。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时修改 CreditAccount::creditLimit。
 * 失败条件：额度为负、账户不存在、账户不是信用账户。
 */
bool BankSystem::modifyCredit(int id, double newLimit) {
    if (newLimit < 0) return false;
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;

    // dynamic_cast：运行时判断 Account* 实际是否指向 CreditAccount。
    CreditAccount* creditAcc = dynamic_cast<CreditAccount*>(acc);
    if (creditAcc == nullptr) return false;

    return creditAcc->setCreditLimit(newLimit);
}

/*
 * 函数：BankSystem::queryAccount
 * 对应命令：QUERY id。
 * 作用：查询一个账户并输出账户信息。
 * 返回值：成功输出 true，账户不存在 false。
 * 状态修改：不修改系统状态。
 * 多态重点：acc->query() 会根据账户真实类型输出储蓄或信用格式。
 */
bool BankSystem::queryAccount(int id) const {
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) {
        acc = findSharedAccountForCurrentUser(id);
    }
    if (acc == nullptr) return false;

    acc->query();
    return true;
}

/*
 * 函数：BankSystem::queryAllAccounts
 * 对应命令：QUERYALL。
 * 作用：查询当前用户的所有账户。
 * 返回值：有账户并输出 true，没有账户 false。
 * 状态修改：不修改系统状态。
 */
bool BankSystem::queryAllAccounts() const {
    const auto& accounts = currentUser->getAccounts();
    if (accounts.empty()) return false;

    for (const auto& pair : accounts) {
        pair.second->query();
    }
    return true;
}

/*
 * 函数：BankSystem::deposit
 * 对应命令：DEPOSIT id amount。
 * 作用：向账户存款。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时修改账户余额。
 * 失败条件：金额为负、账户不存在。
 */
bool BankSystem::deposit(int id, double amount) {
    if (amount < 0) return false; 
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) {
        acc = findSharedAccountForCurrentUser(id);
    }
    if (acc == nullptr) return false;
    return acc->deposit(amount);
}

/*
 * 函数：BankSystem::withdraw
 * 对应命令：WITHDRAW id amount。
 * 作用：从账户取款。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时修改账户余额。
 * 多态重点：acc->withdraw(amount) 会执行 SavingsAccount 或 CreditAccount 的取款规则。
 */
bool BankSystem::withdraw(int id, double amount) {
    if (amount < 0) return false; 
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) {
        acc = findSharedAccountForCurrentUser(id);
    }
    if (acc == nullptr) return false;
    return acc->withdraw(amount);
}

/*
 * 函数：BankSystem::transfer
 * 对应命令：TRANSFER sourceId targetId amount。
 * 作用：从源账户转账到目标账户。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时减少源账户余额，增加目标账户余额。
 * 失败条件：金额为负、源目标相同、账户不存在、源账户取款失败。
 * 答辩解释：先 withdraw 成功再 deposit，避免余额不足时目标账户凭空增加钱。
 */
bool BankSystem::transfer(int sourceId, int targetId, double amount) {
    if (amount < 0 || sourceId == targetId) return false; 
    // 源账户必须是当前用户账户，或在共享功能开启时是授权给当前用户的账户。
    Account* srcAcc = currentUser->getAccount(sourceId);
    if (srcAcc == nullptr) {
        srcAcc = findSharedAccountForCurrentUser(sourceId);
    }
    // 目标账户允许跨用户全局查找。
    Account* tgtAcc = findAccountGlobally(targetId);
    if (srcAcc == nullptr || tgtAcc == nullptr) return false;
    if (srcAcc->withdraw(amount)) {
        tgtAcc->deposit(amount);
        return true;
    }
    return false;
}

/*
 * 函数：BankSystem::showDate
 * 对应命令：SHOW_DATE。
 * 作用：输出系统当前日期。
 * 状态修改：不修改系统状态。
 */
void BankSystem::showDate() const {
    currentDate.printDate();
}

/*
 * 函数：BankSystem::addDay
 * 对应命令：ADD_DAY days。
 * 作用：让系统日期向后增加指定天数，并触发利息结算。
 * 返回值：天数合法并执行成功 true，否则 false。
 * 状态修改：修改 currentDate，并可能修改所有账户余额。
 */
bool BankSystem::addDay(int days) {
    if (days <= 0) return false;

    // 日期推进。
    currentDate.addDays(days);
    // 利息计算：日期变化后所有账户都要结算到新日期。
    triggerGlobalInterestSettlement();
    return true;
}

/*
 * 函数：BankSystem::setDate
 * 对应命令：SET_DATE year month day。
 * 作用：把系统日期设置为一个更晚日期，并触发利息结算。
 * 返回值：成功 true，失败 false。
 * 状态修改：修改 currentDate，并可能修改账户利息。
 * 失败条件：新日期不晚于当前日期。
 */
bool BankSystem::setDate(int year, int month, int day) {
    Date newDate(year, month, day);

    // 只利用 Date 类自身的比较重载。
    // !(currentDate < newDate) 意味着 newDate <= currentDate，这属于非法回溯。
    if (!(currentDate < newDate)) return false;

    currentDate = newDate;
    triggerGlobalInterestSettlement();
    return true;
}

/*
 * 函数：BankSystem::switchUser
 * 对应命令：SWITCH username。
 * 作用：切换当前操作用户。
 * 返回值：用户存在 true，否则 false。
 * 状态修改：修改 currentUser 指针。
 */
bool BankSystem::switchUser(const std::string& username) {
    auto it = users.find(username);
    if (it == users.end()) return false;

    currentUser = it->second;
    return true;
}

/*
 * 函数：BankSystem::whoAmI
 * 对应命令：WHOAMI。
 * 作用：输出当前操作用户名。
 * 返回值：有当前用户 true，否则 false。
 * 状态修改：不修改系统状态。
 */
bool BankSystem::whoAmI() const {
    if (currentUser == nullptr) return false;
    std::cout << currentUser->getUsername() << std::endl;
    return true;
}

/*
 * 函数：BankSystem::createUser
 * 对应命令：CREATE_USER username。
 * 作用：管理员创建新用户。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时向 users 添加新的 User*。
 * 失败条件：权限不足、重名、用户名为空或包含非字母数字。
 */
bool BankSystem::createUser(const std::string& username) {
    // 权限检查：安全系统开启时要求安全管理员；基础多用户逻辑要求 currentUser 是 admin。
    if (Config::ENABLE_SECURITY && !replayMode && !isSecurityAdmin()) return false;
    if (currentUser->getUsername() != Constants::ADMIN_USER) return false;
    if (users.find(username) != users.end()) return false;

    // 输入检查：用户名不能为空，且只能包含数字和字母。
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

/*
 * 函数：BankSystem::deleteUser
 * 对应命令：DELETE_USER username。
 * 作用：管理员删除一个没有账户的用户。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时 delete User* 并从 users 删除。
 * 失败条件：权限不足、删除 admin、用户不存在、用户名下还有账户。
 * 默认关闭功能注意：共享账户功能关闭时，下面清理授权表的代码不会执行；开启后删除用户前需要移除别人授给他的访问权。
 */
bool BankSystem::deleteUser(const std::string& username) {
    // 权限检查：安全开启时要求安全管理员；基础规则要求当前操作用户是 admin。
    if (Config::ENABLE_SECURITY && !replayMode && !isSecurityAdmin()) return false;
    if (currentUser->getUsername() != Constants::ADMIN_USER) return false;
    if (username == Constants::ADMIN_USER) return false;

    // 查找用户，并要求该用户没有账户，避免删除用户后账户无人管理。
    auto it = users.find(username);
    if (it == users.end()) return false;
    if (it->second->hasAccounts()) return false;

    // 共享功能开启时，还要从授权表中移除该用户名。
    // 这里处理的是“别人共享给这个即将删除的用户”的授权记录。
    if (Config::ENABLE_SHARED_ACCOUNT) {
        for (auto mapIt = sharedAccountUsers.begin(); mapIt != sharedAccountUsers.end(); ) {
            std::vector<std::string>& sharedUsers = mapIt->second;
            // 在 vector 中删除目标用户名。删除后不递增 i，因为后面的元素会前移。
            for (size_t i = 0; i < sharedUsers.size(); ) {
                if (sharedUsers[i] == username) {
                    sharedUsers.erase(sharedUsers.begin() + static_cast<int>(i));
                }
                else {
                    ++i;
                }
            }

            // 如果某账户已经没有任何被授权用户，就删除该账户的授权表项。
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

/*
 * 函数：BankSystem::queryUser
 * 对应命令：QUERY_USER username。
 * 作用：管理员查询某用户全部账户。
 * 返回值：成功输出 true，失败 false。
 * 状态修改：不修改系统状态。
 */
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

/*
 * 函数：BankSystem::queryUserList
 * 对应命令：QUERY_USERLIST。
 * 作用：管理员查询所有用户及账户数量。
 * 返回值：成功输出 true，失败 false。
 * 状态修改：不修改系统状态。
 */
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

/*
 * 函数：BankSystem::createFixedDeposit
 * 对应命令：FD_CREATE id amount termDays。
 * 作用：在指定储蓄账户中创建定期存款。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时扣减活期余额并添加定期记录。
 * 失败条件：金额/期限非法、账户不存在、账户不是储蓄账户、余额不足。
 */
bool BankSystem::createFixedDeposit(int id, double amount, int termDays) {
    if (amount <= 0 || termDays <= 0) return false;
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    SavingsAccount* savingsAcc = dynamic_cast<SavingsAccount*>(acc);
    if (savingsAcc == nullptr) return false;
    return savingsAcc->createFixedDeposit(amount, termDays, currentDate);
}

/*
 * 函数：BankSystem::withdrawFixedDeposit
 * 对应命令：FD_WITHDRAW id fdId amount。
 * 作用：支取指定储蓄账户中的指定定期。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时修改储蓄账户活期余额和定期本金/状态。
 */
bool BankSystem::withdrawFixedDeposit(int id, int fdId, double amount) {
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    SavingsAccount* savingsAcc = dynamic_cast<SavingsAccount*>(acc);
    if (savingsAcc == nullptr) return false;
    return savingsAcc->withdrawFixedDeposit(fdId, amount, currentDate);
}

/*
 * 函数：BankSystem::queryFixedDeposits
 * 对应命令：FD_QUERY id。
 * 作用：查询指定储蓄账户的有效定期存款。
 * 返回值：有有效定期并输出 true，否则 false。
 * 状态修改：不修改系统状态。
 */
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

/*
 * 函数：BankSystem::creditConsume
 * 对应命令：CREDIT_CONSUME id amount。
 * 作用：信用账户消费，创建消费负债记录。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时减少余额并增加 DebtRecord。
 */
bool BankSystem::creditConsume(int id, double amount) {
    if (amount <= 0) return false;
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    CreditAccount* creditAcc = dynamic_cast<CreditAccount*>(acc);
    if (creditAcc == nullptr) return false;
    return creditAcc->consume(amount, currentDate);
}

/*
 * 函数：BankSystem::creditCash
 * 对应命令：CREDIT_CASH id amount。
 * 作用：信用账户取现，创建取现负债记录。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时减少余额并增加 DebtRecord。
 */
bool BankSystem::creditCash(int id, double amount) {
    if (amount <= 0) return false;
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    CreditAccount* creditAcc = dynamic_cast<CreditAccount*>(acc);
    if (creditAcc == nullptr) return false;
    return creditAcc->cashWithdraw(amount, currentDate);
}

/*
 * 函数：BankSystem::creditRepay
 * 对应命令：CREDIT_REPAY id amount。
 * 作用：信用账户还款。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时增加余额并减少未还负债。
 */
bool BankSystem::creditRepay(int id, double amount) {
    if (amount <= 0) return false;
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    CreditAccount* creditAcc = dynamic_cast<CreditAccount*>(acc);
    if (creditAcc == nullptr) return false;
    return creditAcc->repay(amount);
}

/*
 * 函数：BankSystem::creditBill
 * 对应命令：CREDIT_BILL id。
 * 作用：查询信用账户账单。
 * 返回值：有账单记录并输出 true，否则 false。
 * 状态修改：不修改系统状态。
 */
bool BankSystem::creditBill(int id) const {
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    CreditAccount* creditAcc = dynamic_cast<CreditAccount*>(acc);
    if (creditAcc == nullptr) return false;
    return creditAcc->getBills();
}

/*
 * 函数：BankSystem::setRepayDay
 * 对应命令：SET_REPAY_DAY id day。
 * 作用：设置信用账户还款日。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时修改 CreditAccount::repayDay。
 */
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
// 当前 Config::ENABLE_SECURITY=false，所以普通运行时这些函数通常第一行就返回 false。
// 但它们仍然是完整的扩展设计：User 保存密码、失败次数和锁定状态；BankSystem 负责登录、退出、改密码和管理员解锁。
// 这里的注释按“如果开启该功能”的执行流程解释，方便答辩时说明预留扩展如何工作。

/*
 * 函数：BankSystem::login
 * 对应命令：LOGIN username password（当前功能开关关闭）。
 * 作用：安全系统登录。
 * 参数：username 是登录用户名；password 是用户输入的密码。
 * 返回值：登录成功 true，失败 false。
 * 状态修改：成功时设置 securityUser，失败时可能增加失败次数并锁定用户。
 * 调用关系：main.cpp 的 LOGIN 分支在安全开关开启后调用它。
 * 失败条件：安全开关关闭、用户不存在、用户已锁定、密码错误。
 * 答辩解释：这里没有直接切换 currentUser，而是设置 securityUser，因为“通过密码登录的人”和“当前操作用户”在代码中被分开管理。
 */
bool BankSystem::login(const std::string& username, const std::string& password) {
    // 功能开关检查：当前默认关闭，所以不会继续执行后面的登录逻辑。
    if (!Config::ENABLE_SECURITY) return false;

    // 查找用户：用户名必须存在。
    auto it = users.find(username);
    if (it == users.end()) return false;

    // 锁定检查：如果用户已经被锁定，则不允许继续尝试密码。
    User* user = it->second;
    if (user->isLocked()) return false;

    // 密码检查：错误时增加失败次数，失败达到 3 次就锁定。
    if (!user->checkPassword(password)) {
        user->addFailedLogin();
        if (user->getFailedLoginCount() >= 3) {
            user->lock();
        }
        return false;
    }

    // 登录成功：清空失败次数，并记录安全登录用户。
    user->resetFailedLogin();
    securityUser = user;
    return true;
}

/*
 * 函数：BankSystem::logout
 * 对应命令：LOGOUT（当前功能开关关闭）。
 * 作用：退出安全登录。
 * 返回值：安全开关开启时成功退出返回 true，关闭时返回 false。
 * 状态修改：securityUser 置空。
 * 答辩解释：退出登录只影响安全会话，不会删除用户、账户或日志。
 */
bool BankSystem::logout() {
    // 功能开关检查：关闭时命令不可用。
    if (!Config::ENABLE_SECURITY) return false;
    // 清空安全登录用户。
    securityUser = nullptr;
    return true;
}

/*
 * 函数：BankSystem::whoLogin
 * 对应命令：WHOLOGIN（当前功能开关关闭）。
 * 作用：输出安全系统当前登录用户，未登录输出 NONE。
 * 返回值：安全开关开启时返回 true，关闭时返回 false。
 * 状态修改：不修改系统状态。
 * 输出格式：已登录输出用户名；未登录输出 NONE。
 */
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

/*
 * 函数：BankSystem::setPassword
 * 对应命令：SET_PASSWORD old new（当前功能开关关闭）。
 * 作用：修改当前用户密码。
 * 参数：oldPassword 是旧密码；newPassword 是新密码。
 * 返回值：修改成功 true，失败 false。
 * 状态修改：成功时修改 User::password 并清空失败次数。
 * 注意：重放模式下使用 currentUser，普通模式要求 securityUser 和 currentUser 一致。
 * 失败条件：安全开关关闭、新密码为空、未登录、登录用户与当前用户不一致、旧密码错误。
 * 答辩解释：修改密码必须验证旧密码，避免别人切换到某用户后直接改密码。
 */
bool BankSystem::setPassword(const std::string& oldPassword, const std::string& newPassword) {
    // 功能开关和输入检查。
    if (!Config::ENABLE_SECURITY) return false;
    if (newPassword.empty()) return false;

    User* target = nullptr;
    if (replayMode) {
        // 日志重放时不能要求真实交互登录，否则 RESUME 无法恢复密码修改命令。
        target = currentUser;
    }
    else {
        // 普通运行时必须先登录，并且登录用户必须就是当前正在操作的用户。
        if (securityUser == nullptr) return false;
        if (securityUser != currentUser) return false;
        target = securityUser;
    }

    // 旧密码校验：防止未授权修改密码。
    if (target == nullptr) return false;
    if (!target->checkPassword(oldPassword)) return false;

    // 状态修改：保存新密码，并把失败次数清零。
    target->setPassword(newPassword);
    target->resetFailedLogin();
    return true;
}

/*
 * 函数：BankSystem::unlockUser
 * 对应命令：UNLOCK_USER username（当前功能开关关闭）。
 * 作用：管理员解锁用户。
 * 参数：username 是要解锁的用户。
 * 返回值：成功 true，失败 false。
 * 状态修改：修改目标 User 的锁定状态。
 * 失败条件：安全开关关闭、普通模式下不是安全管理员、用户不存在。
 * 答辩解释：解锁是管理员操作，所以普通用户不能直接调用。
 */
bool BankSystem::unlockUser(const std::string& username) {
    if (!Config::ENABLE_SECURITY) return false;
    // 权限检查：重放模式跳过交互管理员检查；普通模式必须是安全管理员。
    if (!replayMode && !isSecurityAdmin()) return false;

    // 查找目标用户。
    auto it = users.find(username);
    if (it == users.end()) return false;

    // 解锁并清空失败次数。
    it->second->unlock();
    return true;
}

/*
 * 函数：BankSystem::applySecurityState
 * 对应内部命令：SECURITY_STATE username password failedCount locked。
 * 作用：RESUME 重放时恢复用户安全状态。
 * 参数：username 用户名；password 密码；failedCount 登录失败次数；locked 是否锁定。
 * 返回值：成功 true，失败 false。
 * 状态修改：修改目标 User 的密码、失败次数和锁定状态。
 * 限制：只允许安全系统开启且处于 replayMode。
 * 答辩解释：密码和锁定状态不一定能从普通业务命令完整恢复，所以 SAVE 时额外追加内部命令保存安全状态。
 */
bool BankSystem::applySecurityState(const std::string& username, const std::string& password, int failedCount, bool locked) {
    // 只有安全功能开启且正在重放日志时，内部命令才允许执行。
    if (!Config::ENABLE_SECURITY) return false;
    if (!replayMode) return false;
    if (failedCount < 0) return false;

    // 找到目标用户后直接恢复安全字段。
    auto it = users.find(username);
    if (it == users.end()) return false;

    it->second->setSecurityState(password, failedCount, locked);
    return true;
}

/*
 * 函数：BankSystem::appendSecurityStateCommands
 * 作用：SAVE 时追加安全状态恢复命令。
 * 参数：commands 日志命令 vector 的引用。
 * 状态修改：不修改 BankSystem，但会向 commands 添加字符串。
 * 当前状态：安全开关关闭时直接返回。
 * 调用关系：main.cpp 的 SAVE 分支在安全开关开启时调用。
 * 答辩解释：普通日志只记录用户输入过的命令，但登录失败次数、锁定状态可能不是成功命令，所以需要单独保存。
 */
void BankSystem::appendSecurityStateCommands(std::vector<std::string>& commands) const {
    if (!Config::ENABLE_SECURITY) return;

    // 遍历所有用户，把每个用户的安全字段转换成一条内部恢复命令。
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
// 当前 Config::ENABLE_INVESTMENT=false，命令入口默认关闭。
// 下面函数展示了如果开启投资理财后，系统如何保存产品目录、从账户扣款购买、赎回时计算收益并存回账户。
// 设计重点：产品目录放在 BankSystem，用户持仓放在 User，这样“银行有什么产品”和“用户买了什么”不会混在一起。

/*
 * 函数：BankSystem::createInvestmentProduct
 * 对应命令：CREATE_PRODUCT name rate termDays（当前功能开关关闭）。
 * 作用：管理员创建理财产品。
 * 参数：name 产品名；annualRate 年化收益率；termDays 产品期限天数。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时向 investmentProducts 添加产品。
 * 失败条件：功能关闭、权限不足、不是 admin、参数非法、产品重名。
 * 答辩解释：产品是系统级资源，所以只能由管理员创建，普通用户只能购买已有产品。
 */
bool BankSystem::createInvestmentProduct(const std::string& name, double annualRate, int termDays) {
    // 功能开关检查：当前默认关闭。
    if (!Config::ENABLE_INVESTMENT) return false;
    // 权限检查：如果安全功能也开启，则要求安全管理员；同时基础权限要求 currentUser 是 admin。
    if (Config::ENABLE_SECURITY && !replayMode && !isSecurityAdmin()) return false;
    if (currentUser->getUsername() != Constants::ADMIN_USER) return false;
    // 输入检查：产品名不能为空，利率和期限必须大于 0。
    if (name.empty() || annualRate <= 0 || termDays <= 0) return false;
    // 重名检查：map 中已经有同名产品则失败。
    if (investmentProducts.find(name) != investmentProducts.end()) return false;

    // 状态修改：把产品加入系统产品目录。
    investmentProducts[name] = InvestmentProduct(name, annualRate, termDays);
    return true;
}

/*
 * 函数：BankSystem::deleteInvestmentProduct
 * 对应命令：DELETE_PRODUCT name（当前功能开关关闭）。
 * 作用：管理员删除理财产品。
 * 参数：name 产品名。
 * 返回值：成功 true，失败 false。
 * 状态修改：从 investmentProducts 删除产品。
 * 失败条件：功能关闭、权限不足、不是 admin、产品不存在。
 * 这里需要注意：当前函数只删除产品目录，没有检查所有用户是否已有该产品持仓。
 */
bool BankSystem::deleteInvestmentProduct(const std::string& name) {
    if (!Config::ENABLE_INVESTMENT) return false;
    if (Config::ENABLE_SECURITY && !replayMode && !isSecurityAdmin()) return false;
    if (currentUser->getUsername() != Constants::ADMIN_USER) return false;

    // 查找产品：不存在则失败。
    auto it = investmentProducts.find(name);
    if (it == investmentProducts.end()) return false;

    // 删除产品目录项。
    investmentProducts.erase(it);
    return true;
}

/*
 * 函数：BankSystem::buyInvestment
 * 对应命令：BUY_INVESTMENT id productName amount（当前功能开关关闭）。
 * 作用：从账户扣款购买理财产品。
 * 参数：id 资金来源账户；productName 产品名；amount 购买金额。
 * 返回值：成功 true，失败 false。
 * 状态修改：成功时账户余额减少，User 增加 InvestmentHolding。
 * 失败条件：功能关闭、金额非正、产品不存在、账户不存在、账户取款失败。
 * 答辩解释：购买理财本质上是把账户里的钱转成用户的一笔投资持仓。
 */
bool BankSystem::buyInvestment(int id, const std::string& productName, double amount) {
    if (!Config::ENABLE_INVESTMENT) return false;
    if (amount <= 0) return false;

    // 查找产品：只有系统产品目录中存在的产品才能购买。
    auto productIt = investmentProducts.find(productName);
    if (productIt == investmentProducts.end()) return false;

    // 查找资金来源账户，并调用账户自己的 withdraw 规则扣款。
    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;
    if (!acc->withdraw(amount)) return false;

    // 计算到期日，并把持仓记录挂到当前用户身上。
    Date maturityDate = currentDate;
    maturityDate.addDays(productIt->second.termDays);
    currentUser->addInvestment(id, productName, amount, productIt->second.annualRate,
        productIt->second.termDays, currentDate, maturityDate);
    return true;
}

/*
 * 函数：BankSystem::redeemInvestment
 * 对应命令：REDEEM_INVESTMENT id productName amount（当前功能开关关闭）。
 * 作用：赎回理财并把本金收益存回账户。
 * 参数：id 回款账户；productName 产品名；amount 赎回金额。
 * 返回值：成功 true，失败 false。
 * 状态修改：修改 User 持仓和账户余额。
 * 失败条件：功能关闭、金额非正、账户不存在、持仓不足或不存在、存款失败。
 * 答辩解释：收益计算放在 User::redeemInvestment 中，BankSystem 只负责找到回款账户并存入 payout。
 */
bool BankSystem::redeemInvestment(int id, const std::string& productName, double amount) {
    if (!Config::ENABLE_INVESTMENT) return false;
    if (amount <= 0) return false;

    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;

    // payout 是输出参数：User 计算出“本金 + 收益”的总到账金额。
    double payout = 0.0;
    if (!currentUser->redeemInvestment(id, productName, amount, currentDate, payout)) return false;

    // 把赎回金额存回账户。
    return acc->deposit(payout);
}

/*
 * 函数：BankSystem::queryInvestments
 * 对应命令：QUERY_INVESTMENT id（当前功能开关关闭）。
 * 作用：查询某账户下投资持仓。
 * 参数：id 账户 ID。
 * 返回值：存在并输出有效持仓 true，否则 false。
 * 状态修改：不修改系统状态。
 * 答辩解释：查询类命令不写日志，因为它不改变系统状态。
 */
bool BankSystem::queryInvestments(int id) const {
    if (!Config::ENABLE_INVESTMENT) return false;

    Account* acc = currentUser->getAccount(id);
    if (acc == nullptr) return false;

    return currentUser->queryInvestments(id, currentDate);
}

// ==========================================
//  共享账户功能
// ==========================================
// 当前 Config::ENABLE_SHARED_ACCOUNT=false，命令入口默认关闭。
// 共享账户的设计目标是“不改变账户所有者，只给其他用户增加访问权限”。
// 账户对象仍保存在原 User 的 accounts 中，BankSystem 额外用 sharedAccountUsers 保存授权关系。

/*
 * 函数：BankSystem::shareAccount
 * 对应命令：SHARE_ACCOUNT id username（当前功能开关关闭）。
 * 作用：把当前用户拥有的账户授权给其他用户。
 * 参数：id 当前用户名下账户 ID；username 被授权用户名。
 * 返回值：成功 true，失败 false。
 * 状态修改：向 sharedAccountUsers 添加授权记录。
 * 失败条件：功能关闭、当前用户为空、账户不属于当前用户、目标用户不存在、授权给自己、重复授权。
 * 答辩解释：共享只增加访问权，不移动账户，所以账户仍归原用户所有。
 */
bool BankSystem::shareAccount(int id, const std::string& username) {
    // 功能开关和基本状态检查。
    if (!Config::ENABLE_SHARED_ACCOUNT) return false;
    if (currentUser == nullptr) return false;
    // 只能共享当前用户自己拥有的账户。
    if (currentUser->getAccount(id) == nullptr) return false;
    // 被授权用户必须存在，且不能是自己。
    if (users.find(username) == users.end()) return false;
    if (username == currentUser->getUsername()) return false;
    // 防止重复授权。
    if (isSharedWithUser(id, username)) return false;

    // 状态修改：在授权表中追加用户名。
    sharedAccountUsers[id].push_back(username);
    return true;
}

/*
 * 函数：BankSystem::unshareAccount
 * 对应命令：UNSHARE_ACCOUNT id username（当前功能开关关闭）。
 * 作用：取消某用户对当前用户账户的授权。
 * 参数：id 账户 ID；username 被取消授权的用户名。
 * 返回值：成功 true，失败 false。
 * 状态修改：从 sharedAccountUsers 删除授权用户名，空列表时删除账户项。
 * 失败条件：功能关闭、当前用户为空、账户不属于当前用户、取消自己、授权记录不存在。
 */
bool BankSystem::unshareAccount(int id, const std::string& username) {
    if (!Config::ENABLE_SHARED_ACCOUNT) return false;
    if (currentUser == nullptr) return false;
    // 只有账户所有者能取消授权。
    if (currentUser->getAccount(id) == nullptr) return false;
    if (username == currentUser->getUsername()) return false;

    // 查找该账户的授权列表。
    auto it = sharedAccountUsers.find(id);
    if (it == sharedAccountUsers.end()) return false;

    // 遍历授权列表，找到目标用户后删除。
    for (size_t i = 0; i < it->second.size(); ++i) {
        if (it->second[i] == username) {
            it->second.erase(it->second.begin() + static_cast<int>(i));
            if (it->second.empty()) {
                // 如果没有任何被授权用户，就删除整条账户授权记录。
                sharedAccountUsers.erase(it);
            }
            return true;
        }
    }
    return false;
}

/*
 * 函数：BankSystem::querySharedAccounts
 * 对应命令：QUERY_SHARED（当前功能开关关闭）。
 * 作用：查询授权给当前用户的共享账户。
 * 返回值：有共享账户并输出 true，否则 false。
 * 状态修改：不修改系统状态。
 * 答辩解释：查询时遍历授权表，找到授权给当前用户的账户，再全局查到账户对象并调用 query 多态输出。
 */
bool BankSystem::querySharedAccounts() const {
    if (!Config::ENABLE_SHARED_ACCOUNT) return false;
    if (currentUser == nullptr) return false;

    bool hasShared = false;
    std::string username = currentUser->getUsername();
    // 遍历所有账户授权关系，筛选出授权给当前用户的账户。
    for (const auto& pair : sharedAccountUsers) {
        if (isSharedWithUser(pair.first, username)) {
            Account* acc = findAccountGlobally(pair.first);
            if (acc != nullptr) {
                // 多态输出：共享账户可能是储蓄账户，也可能是信用账户。
                acc->query();
                hasShared = true;
            }
        }
    }

    return hasShared;
}

/*
 * 函数：BankSystem::queryShareUsers
 * 对应命令：QUERY_SHARE_USERS id（当前功能开关关闭）。
 * 作用：查询某账户授权给了哪些用户。
 * 参数：id 账户 ID。
 * 返回值：有授权用户并输出 true，否则 false。
 * 状态修改：不修改系统状态。
 * 失败条件：功能关闭、当前用户为空、账户不属于当前用户、无授权记录。
 */
bool BankSystem::queryShareUsers(int id) const {
    if (!Config::ENABLE_SHARED_ACCOUNT) return false;
    if (currentUser == nullptr) return false;
    // 只有账户所有者能查询自己的授权用户列表。
    if (currentUser->getAccount(id) == nullptr) return false;

    auto it = sharedAccountUsers.find(id);
    if (it == sharedAccountUsers.end() || it->second.empty()) return false;

    // 输出格式固定为 SHARED_USER 用户名，不能随意改变。
    for (size_t i = 0; i < it->second.size(); ++i) {
        std::cout << "SHARED_USER " << it->second[i] << std::endl;
    }
    return true;
}
