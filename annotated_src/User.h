/*
 * 文件：User.h
 * 功能：声明 User 用户类，以及投资理财持仓结构 InvestmentHolding。
 * 系统位置：User 位于 BankSystem 和 Account 之间，一个用户拥有多个账户，BankSystem 拥有多个用户。
 * 依赖模块：依赖 string/map/vector 保存用户名、账户表和投资持仓；依赖 Account.h 使用 Account* 指针。
 * C++知识点：组合关系、map、vector、基类指针、析构函数、封装、getter/setter、动态内存管理。
 */
#ifndef USER_H
#define USER_H

#include <string>
#include <map>
#include <vector>
#include "Account.h"

/*
 * 结构体 InvestmentHolding：
 * 现实对象：某个用户通过某个账户购买的一笔理财持仓。
 * 为什么需要：如果投资理财功能开启，需要记录产品名、金额、收益率、到期日等。
 * 关系：User 通过 vector<InvestmentHolding> 保存多笔持仓；BankSystem 管理产品目录。
 * 知识点：结构体、构造函数初始化列表、Date 对象组合、vector 容器。
 * 当前状态：Config::ENABLE_INVESTMENT 默认为 false，所以相关命令默认不可用，但代码已存在。
 * 数据归属：产品定义放在 BankSystem::investmentProducts，用户买入后的金额和到期日放在这里。
 * 答辩解释：这样可以区分“银行有什么产品”和“某个用户买了多少产品”。
 */
struct InvestmentHolding {
    // int 类型：资金来源账户 ID，表示这笔理财挂在哪个账户下。
    int accountId;
    // string 类型：产品名，文本长度不固定。
    std::string productName;
    // double 类型：购买或剩余持仓金额。赎回时会减少这个值，减到 0 后 isActive 变为 false。
    double amount;
    // double 类型：年化收益率。
    double annualRate;
    // int 类型：理财期限天数。
    int termDays;
    // Date 类型：购买日期。
    Date startDate;
    // Date 类型：到期日期。
    Date maturityDate;
    // bool 类型：是否仍然有效。保留无效记录可以避免删除 vector 元素后影响已有顺序。
    bool isActive;

    /*
     * 构造函数：初始化一笔投资持仓。
     * 参数：账户 ID、产品名、金额、利率、期限、开始日期、到期日期。
     * 状态修改：创建对象时设置成员变量，并将 isActive 设为 true。
     */
    InvestmentHolding(int _accountId, const std::string& _productName, double _amount,
        double _annualRate, int _termDays, const Date& _startDate, const Date& _maturityDate)
        : accountId(_accountId), productName(_productName), amount(_amount), annualRate(_annualRate),
          termDays(_termDays), startDate(_startDate), maturityDate(_maturityDate), isActive(true) {}
};

/*
 * 类 User：
 * 现实对象：银行系统中的一个用户或客户。
 * 为什么需要：多用户系统中，不同用户拥有不同账户，账户操作需要受当前用户限制。
 * 关系：BankSystem 用 map<string, User*> 保存所有用户；User 用 map<int, Account*> 保存自己的账户。
 * 知识点：封装、组合、map 查找、基类指针指向派生类对象、析构函数释放动态内存。
 */
class User {
private:
    // private：用户内部状态不能被外部随便改，必须通过成员函数维护。
    // string 类型：用户名，作为 BankSystem::users 的 key。
    std::string username;
    // string 类型：密码。当前安全系统默认关闭，但代码预留。
    // private 的原因：密码不能被外部任意修改，只能通过 setPassword 或 setSecurityState 等函数维护。
    std::string password;
    // int 类型：登录失败次数。安全功能开启时用于锁定机制。
    // 生命周期跟随 User 对象；SAVE 开启安全功能时会把它保存到 SECURITY_STATE 内部命令里。
    int failedLoginCount;
    // bool 类型：用户是否锁定。密码连续错误达到阈值后置为 true，管理员解锁后置为 false。
    bool locked;
    // 使用 map 存储该用户下的所有账户。
    // Key (int): 账户 ID
    // Value (Account*): 指向具体账户（储蓄或信用）的指针
    // 为什么用指针？因为 Account 是抽象基类，且我们要利用多态特性！
    // 生命周期：账户对象由 BankSystem::openAccount new 出来，最终由 User 析构函数或 removeAccount delete。
    std::map<int, Account*> accounts;

    // 投资理财持仓，按用户统一管理，并记录资金来源账户 ID。
    // vector 适合保存数量不固定的持仓记录。
    // 当前投资功能默认关闭，但如果开启，BUY_INVESTMENT 会向这里 push_back，REDEEM_INVESTMENT 会减少持仓。
    std::vector<InvestmentHolding> investments;

public:
    /*
     * 构造函数：创建用户。
     * 参数：name 用户名。
     * 默认密码、失败次数、锁定状态在 User.cpp 中初始化。
     */
    User(const std::string& name);

    /*
     * 析构函数：释放用户拥有的所有账户对象。
     * 答辩重点：因为 accounts 里保存的是 new 出来的 Account*，所以必须 delete，防止内存泄漏。
     */
    ~User();

    // --- 核心操作接口 ---

    // 添加一个新账户 (对应 OPEN 命令)。参数是基类指针，可指向 SavingsAccount 或 CreditAccount。
    void addAccount(Account* account);

    // 删除一个账户 (对应 CLOSE 命令)。成功时会 delete 账户对象。
    bool removeAccount(int accountId);

    // 根据 ID 查找账户。如果找不到，返回 nullptr (空指针)。调用者必须判断空指针。
    Account* getAccount(int accountId) const;

    // 获取该用户所有的账户 (用于 QUERYALL 和 析构/回滚)。
    // 返回常引用，保护内部 map 不被外部替换或随意修改。
    const std::map<int, Account*>& getAccounts() const;

    // --- 工具接口 ---

    // getter：只读访问用户状态，体现封装。
    std::string getUsername() const { return username; }
    std::string getPassword() const { return password; }
    int getFailedLoginCount() const { return failedLoginCount; }
    bool isLocked() const { return locked; }

    // 安全系统接口：当前 Config::ENABLE_SECURITY 为 false，但这些函数为后续扩展保留。
    // 它们只操作 User 自己的密码、失败次数和锁定状态；是否允许调用由 BankSystem 做权限判断。
    bool checkPassword(const std::string& inputPassword) const;
    void setPassword(const std::string& newPassword);
    void addFailedLogin();
    void resetFailedLogin();
    void lock();
    void unlock();
    void setSecurityState(const std::string& newPassword, int failedCount, bool isLocked);

    // --- 投资理财接口 ---
    // 当前投资功能默认关闭，但这些接口展示了 User 如何管理用户名下的投资持仓。
    // BankSystem 负责查产品和查账户，User 负责保存/赎回/查询持仓，两者分工明确。
    void addInvestment(int accountId, const std::string& productName, double amount,
        double annualRate, int termDays, const Date& startDate, const Date& maturityDate);
    bool redeemInvestment(int accountId, const std::string& productName, double amount,
        const Date& currentDate, double& payout);
    bool queryInvestments(int accountId, const Date& currentDate) const;
    bool hasActiveInvestmentsForAccount(int accountId) const;

    // 判断名下是否还有账户 (对应 DELETE_USER 命令：要求用户名下没有任何账户才能删除) [cite: 128]
    bool hasAccounts() const { return !accounts.empty(); }

    // 获取账户数量。QUERY_USERLIST 输出用户账户数时使用。
    int getAccountCount() const { return static_cast<int>(accounts.size()); }
};

#endif // USER_H
