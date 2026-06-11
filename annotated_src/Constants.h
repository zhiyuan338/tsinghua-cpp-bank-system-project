/*
 * 文件：Constants.h
 * 功能：统一保存银行系统中反复使用的常量，例如利率、初始日期、浮点误差阈值和默认用户名。
 * 系统位置：这是基础配置模块，被账户、日期、用户、银行系统等多个模块引用。
 * 依赖模块：只依赖 <string>，因为默认用户名常量使用 std::string。
 * C++知识点：命名空间、const 常量、头文件复用、避免魔法数字。
 */
#pragma once
#include <string>

/*
 * 命名空间 Constants：
 * 现实意义上相当于银行系统的“参数表”。
 * 使用命名空间可以写成 Constants::EPS，既清楚来源，也避免与局部变量重名。
 */
namespace Constants {
    // ==========================================
    // 1. 利率相关设置
    // ==========================================

    // double 类型：适合保存带小数的利率。作用域为 Constants 命名空间，生命周期覆盖整个程序运行。
    // 储蓄账户年利率: 1.15%，SavingsAccount::settleInterest 和提前支取会使用。
    const double SAVINGS_ANNUAL_RATE = 0.0115;

    // 信用账户年利率: 2.25%，用于信用账户正余额时的普通利息结算。
    const double CREDIT_ANNUAL_RATE = 0.0225;

    // 信用账户还款日利率: 0.05% (当余额为负数或负债逾期时使用)。
    const double CREDIT_DAILY_OVERDRAFT_RATE = 0.0005;

    // 定期存款年利率: 1.80%，FixedDeposit 创建时会记录该利率。
    const double FIXED_DEPOSIT_ANNUAL_RATE = 0.0180;

    // ==========================================
    // 2. 浮点精度设置
    // ==========================================

    // EPS 是“误差容忍值”。金额使用 double 时可能出现 0.000000001 这种误差，比较时不能简单用 ==。
    // 例如销户时 abs(balance) <= EPS 就视为余额为 0。
    const double EPS = 1e-9;

    // 输出余额时视为零的阈值。金额绝对值很小但不是精确 0 时，输出 0.00 更符合银行金额展示。
    const double OUTPUT_ZERO_THRESHOLD = 0.005;

    // ==========================================
    // 3. 日期相关设置
    // ==========================================

    // int 类型适合保存年月日这种整数值。系统启动时统一使用 1970-1-1。
    const int INIT_YEAR = 1970;
    const int INIT_MONTH = 1;
    const int INIT_DAY = 1;

    // 平年/闰年天数，Date 和账户按日计息时会使用。
    const int DAYS_PER_YEAR = 365;
    const int DAYS_PER_LEAP_YEAR = 366;

    // 信用账户默认还款日 (每月第几天，1-28)。限制到 28 可以避免 2 月没有 29、30、31 日的问题。
    const int DEFAULT_REPAY_DAY = 5;

    // ==========================================
    // 4. 系统默认用户名
    // ==========================================

    // std::string 用于保存不固定长度的文本。default 是普通默认用户，admin 是管理员用户。
    const std::string DEFAULT_USER = "default";
    const std::string ADMIN_USER = "admin";
}
