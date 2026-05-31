#pragma once
#include <string>

namespace Constants {
    // ==========================================
    // 1. 利率相关设置
    // ==========================================

    // 储蓄账户年利率: 1.15%
    const double SAVINGS_ANNUAL_RATE = 0.0115;

    // 信用账户年利率: 2.25%
    const double CREDIT_ANNUAL_RATE = 0.0225;

    // 信用账户还款日利率: 0.05% (当余额为负数时)
    const double CREDIT_DAILY_OVERDRAFT_RATE = 0.0005;

    // 定期存款年利率: 1.80%
    const double FIXED_DEPOSIT_ANNUAL_RATE = 0.0180;

    // ==========================================
    // 2. 浮点精度设置
    // ==========================================

    // 浮点数比较容差 (取款透支判断、销户余额判断、金额四舍五入)
    const double EPS = 1e-9;

    // 余额输出时视为零的阈值 (|balance| < 0.005 时输出 0.00)
    const double OUTPUT_ZERO_THRESHOLD = 0.005;

    // ==========================================
    // 3. 日期相关设置
    // ==========================================

    // 系统启动时的初始日期
    const int INIT_YEAR = 1970;
    const int INIT_MONTH = 1;
    const int INIT_DAY = 1;

    // 平年/闰年天数
    const int DAYS_PER_YEAR = 365;
    const int DAYS_PER_LEAP_YEAR = 366;

    // 信用账户默认还款日 (每月第几天，1-28)
    const int DEFAULT_REPAY_DAY = 5;

    // ==========================================
    // 4. 系统默认用户名
    // ==========================================

    // 系统默认账户名称
    const std::string DEFAULT_USER = "default";
    const std::string ADMIN_USER = "admin";
}