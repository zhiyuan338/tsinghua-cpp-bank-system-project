/*
 * 文件：BankSystem.h
 * 功能：声明银行系统核心类 BankSystem，以及投资产品结构 InvestmentProduct。
 * 系统位置：BankSystem 是 main.cpp 和所有业务类之间的核心调度层，保存用户表、当前用户、当前日期和扩展功能数据。
 * 依赖模块：依赖 User.h 管理用户和账户；依赖 Date.h 管理系统日期；依赖 map/string/vector 保存系统状态。
 * C++知识点：class、private 封装、组合关系、指针、map、vector、函数声明、权限控制、多态调用入口。
 */
#pragma once
#ifndef BANKSYSTEM_H
#define BANKSYSTEM_H

#include <map>
#include <string>
#include <vector>
#include "User.h" // 引入用户类
#include "Date.h"  // 引入日期类

/*
 * 结构体 InvestmentProduct：
 * 现实对象：银行系统提供的一种理财产品。
 * 为什么需要：投资功能开启时，系统统一维护产品目录，用户只保存购买持仓。
 * 关系：BankSystem 用 map<string, InvestmentProduct> 保存所有产品；User 保存 InvestmentHolding 持仓。
 * 知识点：struct、构造函数、string、基础数据组合。
 * 当前状态：Config::ENABLE_INVESTMENT 默认为 false，所以命令默认不可用，但代码存在。
 * 设计说明：产品目录和用户持仓分开，是为了让“产品定义”只保存一份，而每个用户购买后保存自己的金额和日期。
 * 答辩解释：InvestmentProduct 像银行发布的理财产品说明书，InvestmentHolding 像用户实际购买后的持仓记录。
 */
struct InvestmentProduct {
    // string 类型：产品名，作为 investmentProducts 的 key。
    std::string name;
    // double 类型：产品年化收益率。
    double annualRate;
    // int 类型：产品期限天数。
    int termDays;

    // 默认构造：给 map 等容器需要默认创建值时使用。
    InvestmentProduct() : name(""), annualRate(0.0), termDays(0) {}
    // 带参构造：创建一个具体产品。
    InvestmentProduct(const std::string& _name, double _annualRate, int _termDays)
        : name(_name), annualRate(_annualRate), termDays(_termDays) {}
};

/*
 * 类 BankSystem：
 * 现实对象：整个银行后台系统。
 * 为什么需要：账户属于用户，用户属于银行系统；日期、用户切换、转账、保存恢复都必须由系统统一协调。
 * 关系：BankSystem 拥有多个 User*；User 拥有多个 Account*；Account 的实际对象是 SavingsAccount 或 CreditAccount。
 * 知识点：封装、对象组合、指针生命周期、map 查找、vector、dynamic_cast、多态、文件持久化配合。
 */
class BankSystem {
private:
    // 存储所有用户，Key 为用户名，Value 为用户对象的指针。
    // private：外部不能直接改用户表，必须通过 CREATE_USER/DELETE_USER 等函数。
    std::map<std::string, User*> users;

    // 当前登录的用户指针。普通账户操作默认只操作 currentUser 名下账户。
    User* currentUser;

    // 系统的全局当前日期。ADD_DAY 和 SET_DATE 会修改它，并触发所有账户计息。
    Date currentDate;

    // 安全系统当前登录用户（仅在 Config::ENABLE_SECURITY=true 时使用）。当前开关默认关闭。
    // 注意它和 currentUser 不完全相同：currentUser 表示当前操作哪个用户，securityUser 表示安全系统里真正通过密码登录的人。
    // 这样设计是为了在开启安全功能时区分“正在查看哪个用户”和“谁通过了登录验证”。
    User* securityUser;

    // 日志重放状态，用于 SAVE / RESUME / ROLLBACK 恢复安全状态。
    // replayMode 为 true 时表示命令来自日志重放，不应按普通交互方式处理某些权限和输出。
    bool replayMode;

    // 投资理财产品目录，由系统统一管理，用户只保存持仓。
    // Key 是产品名，Value 是产品的利率和期限。当前功能默认关闭，但如果开启，管理员通过 CREATE_PRODUCT 添加记录。
    // 使用 map 的原因：根据产品名查找产品很直接，也能避免同名产品重复创建。
    std::map<std::string, InvestmentProduct> investmentProducts;

    // 共享账户授权表：Key 为账户 ID，Value 为可访问该账户的用户名列表。
    // 当前共享功能默认关闭；开启后，SHARE_ACCOUNT 会把用户名加入 vector，UNSHARE_ACCOUNT 会从 vector 删除。
    // 这是一个“账户 -> 多个被授权用户”的关系，所以 Value 使用 vector<string>。
    std::map<int, std::vector<std::string>> sharedAccountUsers;

    // --- 内部辅助函数 ---

    // 检查账户 ID 是否在全局（所有用户中）唯一。OPEN 命令依赖它。
    bool isAccountIdUnique(int accountId) const;

    // 跨用户查找账户指针。TRANSFER 的目标账户需要全局查找。
    Account* findAccountGlobally(int accountId) const;

    // 触发全局利息结算（当日期增加或设置时调用）。这里会通过 Account* 调用多态函数 settleInterest。
    void triggerGlobalInterestSettlement();

    // 判断账户是否共享给某个用户。共享账户功能默认关闭。
    // 如果开启，deposit/withdraw/query/transfer 的源账户查找可以通过它识别共享访问权限。
    bool isSharedWithUser(int accountId, const std::string& username) const;
    // 如果当前用户被授权访问某账户，则返回该账户指针。
    // 这里需要注意：共享账户不改变账户归属，只增加访问入口。
    Account* findSharedAccountForCurrentUser(int accountId) const;

public:
    // 构造与析构：构造时创建 default/admin 用户；析构时释放所有 User*。
    BankSystem();
    ~BankSystem();

    // ==========================================
    // 下面的函数返回值均设计为 bool，
    // 方便外层调用时直接根据 true/false 输出 1 或 0 [cite: 30]
    // ==========================================

    // --- 1. 基础功能：账户管理 ---
    bool openAccount(int id, char type, const std::string& name, double amount);
    bool closeAccount(int id);
    bool modifyName(int id, const std::string& newName);
    bool modifyCredit(int id, double newLimit);
    bool queryAccount(int id) const;
    bool queryAllAccounts() const;

    // --- 2. 基础功能：资金交易 ---
    bool deposit(int id, double amount);
    bool withdraw(int id, double amount);
    bool transfer(int sourceId, int targetId, double amount);

    // --- 3. 基础功能：日期与利息 ---
    void showDate() const;
    bool addDay(int days);
    bool setDate(int year, int month, int day);

    // --- 4. 多用户管理 (普通指令) ---
    bool switchUser(const std::string& username);
    bool whoAmI() const;

    // --- 5. 多用户管理 (管理员专用指令) ---
    bool createUser(const std::string& username);
    bool deleteUser(const std::string& username);
    bool queryUser(const std::string& username) const;
    bool queryUserList() const;

    // --- 6. 定期存款功能 ---
    bool createFixedDeposit(int id, double amount, int termDays);
    bool withdrawFixedDeposit(int id, int fdId, double amount);
    bool queryFixedDeposits(int id) const;

    // --- 7. 信用账户功能 ---
    bool creditConsume(int id, double amount);
    bool creditCash(int id, double amount);
    bool creditRepay(int id, double amount);
    bool creditBill(int id) const;
    bool setRepayDay(int id, int day);

    // --- 8. 安全系统 ---
    // 当前 Config::ENABLE_SECURITY=false，main.cpp 默认不会开放这些命令。
    // 这些接口仍然完整声明，是为了展示“密码、登录、锁定、管理员解锁、SAVE/RESUME 恢复安全状态”的扩展设计。
    void setReplayMode(bool mode);
    bool isSecurityAdmin() const;
    bool login(const std::string& username, const std::string& password);
    bool logout();
    bool whoLogin() const;
    bool setPassword(const std::string& oldPassword, const std::string& newPassword);
    bool unlockUser(const std::string& username);
    bool applySecurityState(const std::string& username, const std::string& password, int failedCount, bool locked);
    void appendSecurityStateCommands(std::vector<std::string>& commands) const;

    // --- 9. 投资理财功能 ---
    // 当前 Config::ENABLE_INVESTMENT=false，命令入口默认关闭。
    // 如果开启，管理员先创建产品，普通用户再用账户余额购买，赎回时本金和收益回到账户余额。
    bool createInvestmentProduct(const std::string& name, double annualRate, int termDays);
    bool deleteInvestmentProduct(const std::string& name);
    bool buyInvestment(int id, const std::string& productName, double amount);
    bool redeemInvestment(int id, const std::string& productName, double amount);
    bool queryInvestments(int id) const;

    // --- 10. 共享账户功能 ---
    // 当前 Config::ENABLE_SHARED_ACCOUNT=false，命令入口默认关闭。
    // 如果开启，账户所有者可以授权其他用户查询/操作共享账户；授权关系保存在 sharedAccountUsers。
    bool shareAccount(int id, const std::string& username);
    bool unshareAccount(int id, const std::string& username);
    bool querySharedAccounts() const;
    bool queryShareUsers(int id) const;
};

#endif // BANKSYSTEM_H
