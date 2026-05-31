#pragma once
#pragma once
#include <string>

namespace Constants {
    // ==========================================
    // 1. 利率相关设置
    // ==========================================

    // 储蓄账户年利率: 1.15% [cite: 92]
    const double SAVINGS_ANNUAL_RATE = 0.0115;

    // 信用账户年利率: 2.25% [cite: 93]
    const double CREDIT_ANNUAL_RATE = 0.0225;

    // 信用账户还款日利率: 0.05% (当余额为负数时) [cite: 93]
    const double CREDIT_DAILY_OVERDRAFT_RATE = 0.0005;

    // ==========================================
    // 2. 系统初始设置
    // ==========================================

    // 系统启动时的初始日期 [cite: 26]
    const int INIT_YEAR = 1970;
    const int INIT_MONTH = 1;
    const int INIT_DAY = 1;

    // 系统默认账户名称 [cite: 26, 126]
    const std::string DEFAULT_USER = "default";
    const std::string ADMIN_USER = "admin";
}