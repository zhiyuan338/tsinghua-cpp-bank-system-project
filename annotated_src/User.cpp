/*
 * 文件：User.cpp
 * 功能：实现用户类，包括账户增删查、密码状态管理和投资持仓操作。
 * 系统位置：User 是 BankSystem 保存账户的中间层，BankSystem 先定位用户，再从用户中找账户。
 * 依赖模块：依赖 User.h、Constants.h；使用 iostream/iomanip 输出投资信息。
 * C++知识点：map 查找、vector 遍历、动态内存 delete、引用参数、构造函数、析构函数。
 */
#include "User.h"
#include "Constants.h"
#include <iostream>
#include <iomanip>

/*
 * 函数：calculateInvestmentIncome
 * 作用：计算某笔投资在当前日期赎回或查询时的收益。
 * 参数：holding 持仓记录；amount 计算收益的金额；currentDate 当前日期。
 * 返回值：收益金额。
 * 状态修改：不修改 User 或持仓对象。
 * 当前状态：投资功能默认关闭，但该函数为投资赎回/查询服务。
 * 规则说明：到期按产品自身 annualRate 和 termDays 计算；未到期按储蓄活期利率和实际持有天数计算。
 * 答辩解释：这样和定期存款提前支取的思路类似，提前退出时收益降低。
 */
static double calculateInvestmentIncome(const InvestmentHolding& holding, double amount, const Date& currentDate) {
    // 到期：按产品年化收益率和完整期限计算收益。
    if (!(currentDate < holding.maturityDate)) {
        return amount * holding.annualRate * holding.termDays / static_cast<double>(Constants::DAYS_PER_YEAR);
    }

    // 提前：按储蓄活期利率和实际持有天数计算收益。
    int daysHeld = holding.startDate.getDistance(currentDate);
    return amount * Constants::SAVINGS_ANNUAL_RATE * daysHeld / static_cast<double>(Constants::DAYS_PER_YEAR);
}

/*
 * 函数：User::User
 * 作用：创建一个用户对象。
 * 参数：name 用户名。
 * 返回值：构造函数无返回值。
 * 状态修改：初始化用户名、默认密码、失败次数和锁定状态。
 */
// 1. 构造函数
User::User(const std::string& name) : username(name), password("123456"), failedLoginCount(0), locked(false) {
}

/*
 * 函数：User::~User
 * 作用：销毁用户时释放其名下所有账户对象。
 * 返回值：析构函数无返回值。
 * 状态修改：释放 accounts 中的 Account*，并清空 map。
 * 调用关系：BankSystem 析构、deleteUser 或 ROLLBACK 删除旧系统时会间接调用。
 * 答辩解释：User 拥有账户指针，所以由 User 负责 delete，避免内存泄漏。
 */
// 2. 析构函数 (重要！)
// 因为我们在 BankSystem 中创建账户时会用到 new (动态内存分配)，
// 所以当 User 被销毁时，必须把收纳盒里的账户全部 delete 掉，否则会内存泄漏。
User::~User() {
    for (auto& pair : accounts) {
        delete pair.second; // 释放 Account 对象占用的内存。Account 有虚析构函数，能正确析构派生类。
    }
    accounts.clear(); // 清空 map
}

/*
 * 函数：User::addAccount
 * 作用：把一个新账户加入当前用户账户表。
 * 参数：account 是 Account*，可指向储蓄账户或信用账户。
 * 返回值：void。
 * 状态修改：成功时修改 accounts。
 * 调用关系：BankSystem::openAccount 创建账户后调用。
 */
// 3. 添加账户
void User::addAccount(Account* account) {
    // 空指针检查：避免向 map 中放入无效账户指针。
    if (account != nullptr) {
        // pair.first 是 key(ID)，pair.second 是 value(账户指针)
        accounts[account->getId()] = account;
    }
}

/*
 * 函数：User::removeAccount
 * 作用：删除指定账户。
 * 参数：accountId 账户编号。
 * 返回值：找到并删除成功返回 true，否则 false。
 * 状态修改：成功时 delete 账户对象，并从 accounts 中移除键值对。
 * 调用关系：BankSystem::closeAccount 调用。
 */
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

/*
 * 函数：User::getAccount
 * 作用：根据账户 ID 查找当前用户的账户。
 * 参数：accountId 账户编号。
 * 返回值：找到账户返回 Account*，找不到返回 nullptr。
 * 状态修改：不修改对象。
 * 调用关系：BankSystem 中几乎所有账户操作都会调用。
 */
// 5. 查找账户
Account* User::getAccount(int accountId) const {
    auto it = accounts.find(accountId);
    if (it != accounts.end()) {
        return it->second; // 找到了，返回账户指针
    }
    return nullptr; // 没找到，返回空指针
}

/*
 * 函数：User::getAccounts
 * 作用：返回当前用户的所有账户。
 * 返回值：accounts 的常引用。
 * 状态修改：不修改对象。
 * 答辩解释：返回常引用避免复制整个 map，也防止外部直接改容器内容。
 */
// 6. 获取所有账户
const std::map<int, Account*>& User::getAccounts() const {
    return accounts;
}

/*
 * 函数：User::checkPassword
 * 作用：检查输入密码是否正确。
 * 参数：inputPassword 输入密码。
 * 返回值：匹配返回 true，否则 false。
 * 当前状态：安全系统默认关闭，但该函数为 LOGIN 服务。
 * 状态修改：不修改对象，所以是 const。
 * 答辩解释：密码比较放在 User 中，因为密码是 User 自己的数据；登录流程是否允许继续由 BankSystem 控制。
 */
bool User::checkPassword(const std::string& inputPassword) const {
    return password == inputPassword;
}

/*
 * 函数：User::setPassword
 * 作用：修改用户密码。
 * 参数：newPassword 新密码。
 * 状态修改：修改 password。
 * 调用关系：BankSystem::setPassword 在旧密码校验通过后调用；RESUME 的安全状态恢复也可能间接设置密码。
 */
void User::setPassword(const std::string& newPassword) {
    password = newPassword;
}

/*
 * 函数：User::addFailedLogin
 * 作用：登录失败次数加一。
 * 状态修改：修改 failedLoginCount。
 * 调用关系：BankSystem::login 在密码错误时调用。
 * 答辩解释：失败次数保存在 User 中，因为这是用户自己的安全状态。
 */
void User::addFailedLogin() {
    failedLoginCount++;
}

/*
 * 函数：User::resetFailedLogin
 * 作用：清空登录失败次数。
 * 状态修改：修改 failedLoginCount。
 * 调用关系：登录成功、修改密码成功、解锁用户时使用。
 */
void User::resetFailedLogin() {
    failedLoginCount = 0;
}

/*
 * 函数：User::lock
 * 作用：锁定用户。
 * 状态修改：locked 置 true。
 * 调用关系：BankSystem::login 中密码连续错误达到阈值时调用。
 */
void User::lock() {
    locked = true;
}

/*
 * 函数：User::unlock
 * 作用：解锁用户并重置失败次数。
 * 状态修改：修改 locked 和 failedLoginCount。
 * 调用关系：BankSystem::unlockUser 管理员解锁时调用。
 */
void User::unlock() {
    locked = false;
    failedLoginCount = 0;
}

/*
 * 函数：User::setSecurityState
 * 作用：直接恢复用户安全状态。
 * 参数：newPassword 密码；failedCount 失败次数；isLocked 是否锁定。
 * 状态修改：修改密码、失败次数和锁定状态。
 * 调用关系：BankSystem::applySecurityState 在 RESUME 重放安全状态时使用。
 * 这里需要注意：它会直接覆盖安全字段，所以只应在受控的 replayMode 内部恢复流程中调用。
 */
void User::setSecurityState(const std::string& newPassword, int failedCount, bool isLocked) {
    password = newPassword;
    failedLoginCount = failedCount;
    locked = isLocked;
}

/*
 * 函数：User::addInvestment
 * 作用：给用户添加一笔投资持仓。
 * 参数：账户 ID、产品名、金额、年化、期限、开始日、到期日。
 * 状态修改：向 investments 追加记录。
 * 当前状态：投资功能默认关闭。
 * 调用关系：BankSystem::buyInvestment 在账户扣款成功后调用。
 * 答辩解释：投资持仓放在 User 中，因为理财是用户资产，不是单独的新账户类型。
 */
void User::addInvestment(int accountId, const std::string& productName, double amount,
    double annualRate, int termDays, const Date& startDate, const Date& maturityDate) {
    investments.push_back(InvestmentHolding(accountId, productName, amount, annualRate, termDays, startDate, maturityDate));
}

/*
 * 函数：User::redeemInvestment
 * 作用：赎回指定账户、指定产品的一定金额。
 * 参数：accountId 账户 ID；productName 产品名；amount 赎回金额；currentDate 当前日期；payout 输出到账金额。
 * 返回值：成功 true，失败 false。
 * 状态修改：减少持仓 amount，必要时置 isActive=false。
 * 知识点：payout 是引用参数，函数既能返回 bool 表示成功失败，又能通过 payout 返回金额。
 * 失败条件：赎回金额非正、指定账户和产品的有效持仓总额不足。
 * 答辩解释：先统计总可赎回金额，再真正修改持仓，避免赎回到一半才发现余额不够。
 */
bool User::redeemInvestment(int accountId, const std::string& productName, double amount,
    const Date& currentDate, double& payout) {
    if (amount <= 0) return false;

    // 输入检查后，先统计可赎回总额，避免赎回过程中发现余额不足导致部分修改。
    double available = 0.0;
    for (size_t i = 0; i < investments.size(); ++i) {
        if (investments[i].isActive && investments[i].accountId == accountId && investments[i].productName == productName) {
            available += investments[i].amount;
        }
    }
    if (available + Constants::EPS < amount) return false;

    // 逐笔赎回，直到达到用户要求金额。
    // 这里按 vector 中的顺序处理，逻辑类似“先买的先赎回”。
    double remaining = amount;
    payout = 0.0;
    for (size_t i = 0; i < investments.size(); ++i) {
        InvestmentHolding& holding = investments[i];
        if (!holding.isActive || holding.accountId != accountId || holding.productName != productName) continue;

        double redeemAmount = holding.amount;
        if (redeemAmount > remaining) {
            redeemAmount = remaining;
        }

        // 收益计算：到期和提前赎回的收益规则由 calculateInvestmentIncome 统一处理。
        double income = calculateInvestmentIncome(holding, redeemAmount, currentDate);
        payout += redeemAmount + income;
        holding.amount -= redeemAmount;

        // 如果这笔持仓已经赎回完，就标记为无效。
        if (holding.amount <= Constants::EPS) {
            holding.amount = 0.0;
            holding.isActive = false;
        }

        remaining -= redeemAmount;
        if (remaining <= Constants::EPS) break;
    }

    return true;
}

/*
 * 函数：User::queryInvestments
 * 作用：查询某个账户下的有效投资持仓。
 * 参数：accountId 账户 ID；currentDate 当前日期。
 * 返回值：有有效持仓返回 true，否则 false。
 * 状态修改：不修改对象。
 * 当前状态：投资功能默认关闭，但开启后由 BankSystem::queryInvestments 调用。
 * 输出内容：产品名、当前金额、当前可计算收益、到期日期。
 */
bool User::queryInvestments(int accountId, const Date& currentDate) const {
    bool hasActive = false;
    for (size_t i = 0; i < investments.size(); ++i) {
        const InvestmentHolding& holding = investments[i];
        if (!holding.isActive || holding.accountId != accountId) continue;

        hasActive = true;
        // 查询时不改变持仓，只计算如果按当前日期查看时对应的收益。
        double income = calculateInvestmentIncome(holding, holding.amount, currentDate);
        std::cout << holding.productName << " "
            << std::fixed << std::setprecision(2) << holding.amount << " "
            << std::fixed << std::setprecision(2) << income << " "
            << holding.maturityDate.getYear() << " " << holding.maturityDate.getMonth() << " " << holding.maturityDate.getDay()
            << std::endl;
    }
    return hasActive;
}

/*
 * 函数：User::hasActiveInvestmentsForAccount
 * 作用：判断某账户是否还有有效投资持仓。
 * 参数：accountId 账户 ID。
 * 返回值：有则 true，没有则 false。
 * 状态修改：不修改对象。
 * 调用关系：BankSystem::closeAccount 在投资功能开启时用它防止有持仓销户。
 * 答辩解释：如果账户还有理财持仓，销户后赎回资金就失去回款账户，所以应阻止销户。
 */
bool User::hasActiveInvestmentsForAccount(int accountId) const {
    for (size_t i = 0; i < investments.size(); ++i) {
        if (investments[i].isActive && investments[i].accountId == accountId) {
            return true;
        }
    }
    return false;
}
